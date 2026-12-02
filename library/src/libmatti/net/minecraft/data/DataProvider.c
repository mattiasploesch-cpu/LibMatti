#include "libmatti/net/minecraft/data/DataProvider.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

static int INDENT_WIDTH = 2;

void LIBMATTI_MC_DataProvider_Init(LIBMATTI_MC_DataProvider *provider,
                                   const LIBMATTI_MC_DataProvider_VTable *vtable, void *self)
{
    if (provider == NULL) return;
    provider->vtable = vtable;
    provider->self = self != NULL ? self : provider;
}

int LIBMATTI_MC_DataProvider_Run(LIBMATTI_MC_DataProvider *provider,
                                 LIBMATTI_MC_PackOutput *output)
{
    if (provider == NULL || provider->vtable == NULL || provider->vtable->run == NULL)
        return 1;
    return provider->vtable->run(provider->self, output);
}

const char *LIBMATTI_MC_DataProvider_GetName(const LIBMATTI_MC_DataProvider *provider)
{
    if (provider == NULL || provider->vtable == NULL || provider->vtable->getName == NULL)
        return NULL;
    return provider->vtable->getName(provider->self);
}

void LIBMATTI_MC_DataProvider_Free(LIBMATTI_MC_DataProvider *provider)
{
    if (provider == NULL) return;
    if (provider->vtable != NULL && provider->vtable->free != NULL)
        provider->vtable->free(provider->self);
}

// Java: DataProvider.INDENT_WIDTH = new AtomicInteger(2)
int LIBMATTI_MC_DataProvider_GetIndentWidth(void)
{
    return INDENT_WIDTH;
}

void LIBMATTI_MC_DataProvider_SetIndentWidth(int width)
{
    INDENT_WIDTH = width < 0 ? 0 : width;
}

typedef struct
{
    char *text;
    size_t length;
    size_t capacity;
} Buffer;

static int buffer_reserve(Buffer *buffer, size_t extra)
{
    size_t needed = buffer->length + extra + 1;
    if (needed <= buffer->capacity) return 1;

    size_t capacity = buffer->capacity == 0 ? 128 : buffer->capacity;
    while (capacity < needed) capacity *= 2;

    char *text = realloc(buffer->text, capacity);
    if (text == NULL) return 0;
    buffer->text = text;
    buffer->capacity = capacity;
    return 1;
}

static int buffer_append_n(Buffer *buffer, const char *text, size_t length)
{
    if (!buffer_reserve(buffer, length)) return 0;
    memcpy(buffer->text + buffer->length, text, length);
    buffer->length += length;
    buffer->text[buffer->length] = '\0';
    return 1;
}

static int buffer_append(Buffer *buffer, const char *text)
{
    return buffer_append_n(buffer, text, strlen(text));
}

static int buffer_indent(Buffer *buffer, int depth, int width)
{
    for (int i = 0; i < depth * width; i++)
        if (!buffer_append(buffer, " ")) return 0;
    return 1;
}

static int buffer_append_string(Buffer *buffer, const char *text)
{
    if (!buffer_append(buffer, "\"")) return 0;
    if (text != NULL)
    {
        for (const unsigned char *cursor = (const unsigned char *) text; *cursor != '\0'; cursor++)
        {
            char escaped[8];
            switch (*cursor)
            {
                case '"': if (!buffer_append(buffer, "\\\"")) return 0; break;
                case '\\': if (!buffer_append(buffer, "\\\\")) return 0; break;
                case '\b': if (!buffer_append(buffer, "\\b")) return 0; break;
                case '\f': if (!buffer_append(buffer, "\\f")) return 0; break;
                case '\n': if (!buffer_append(buffer, "\\n")) return 0; break;
                case '\r': if (!buffer_append(buffer, "\\r")) return 0; break;
                case '\t': if (!buffer_append(buffer, "\\t")) return 0; break;
                default:
                    if (*cursor < 0x20)
                    {
                        snprintf(escaped, sizeof(escaped), "\\u%04x", *cursor);
                        if (!buffer_append(buffer, escaped)) return 0;
                    }
                    else
                    {
                        char character = (char) *cursor;
                        if (!buffer_append_n(buffer, &character, 1)) return 0;
                    }
                    break;
            }
        }
    }
    return buffer_append(buffer, "\"");
}

typedef struct
{
    const char *name;
    const LIBMATTI_GSON_JsonElement *value;
} Member;

static int compare_members(const void *left, const void *right)
{
    const Member *a = left;
    const Member *b = right;
    return strcmp(a->name, b->name);
}

static int write_value(Buffer *buffer, const LIBMATTI_GSON_JsonElement *value,
                       int depth, int width);

static int write_object(Buffer *buffer, const LIBMATTI_GSON_JsonElement *value,
                        int depth, int width)
{
    size_t count = LIBMATTI_GSON_JsonElement_MemberCount(value);
    if (count == 0) return buffer_append(buffer, "{}");

    Member *members = malloc(sizeof(*members) * count);
    if (members == NULL) return 0;
    for (size_t i = 0; i < count; i++)
    {
        members[i].name = LIBMATTI_GSON_JsonElement_MemberNameAt(value, i);
        members[i].value = LIBMATTI_GSON_JsonElement_MemberValueAt(value, i);
    }
    qsort(members, count, sizeof(*members), compare_members);

    if (!buffer_append(buffer, "{\n")) { free(members); return 0; }
    for (size_t i = 0; i < count; i++)
    {
        if (!buffer_indent(buffer, depth + 1, width) ||
            !buffer_append_string(buffer, members[i].name) ||
            !buffer_append(buffer, ": ") ||
            !write_value(buffer, members[i].value, depth + 1, width))
        {
            free(members);
            return 0;
        }

        if (i + 1 < count && !buffer_append(buffer, ",")) { free(members); return 0; }
        if (!buffer_append(buffer, "\n")) { free(members); return 0; }
    }
    free(members);

    return buffer_indent(buffer, depth, width) && buffer_append(buffer, "}");
}

static int write_array(Buffer *buffer, const LIBMATTI_GSON_JsonElement *value,
                       int depth, int width)
{
    size_t count = LIBMATTI_GSON_JsonElement_ElementCount(value);
    if (count == 0) return buffer_append(buffer, "[]");

    if (!buffer_append(buffer, "[\n")) return 0;
    for (size_t i = 0; i < count; i++)
    {
        if (!buffer_indent(buffer, depth + 1, width) ||
            !write_value(buffer, LIBMATTI_GSON_JsonElement_ElementAt(value, i), depth + 1, width))
            return 0;

        if (i + 1 < count && !buffer_append(buffer, ",")) return 0;
        if (!buffer_append(buffer, "\n")) return 0;
    }
    return buffer_indent(buffer, depth, width) && buffer_append(buffer, "]");
}

static int write_value(Buffer *buffer, const LIBMATTI_GSON_JsonElement *value,
                       int depth, int width)
{
    if (value == NULL) return buffer_append(buffer, "null");

    switch (value->type)
    {
        case LIBMATTI_GSON_JSON_NULL:
            return buffer_append(buffer, "null");
        case LIBMATTI_GSON_JSON_PRIMITIVE:
            if (value->isBoolean)
                return buffer_append(buffer, value->booleanValue ? "true" : "false");
            if (value->isString)
                return buffer_append_string(buffer, value->value);
            return buffer_append(buffer, value->value != NULL ? value->value : "null");
        case LIBMATTI_GSON_JSON_ARRAY:
            return write_array(buffer, value, depth, width);
        case LIBMATTI_GSON_JSON_OBJECT:
            return write_object(buffer, value, depth, width);
    }
    return 0;
}

// Java: GsonHelper.writeValue(jsonwriter, value, KEY_COMPARATOR)
char *LIBMATTI_MC_DataProvider_ToStableJson(const LIBMATTI_GSON_JsonElement *value,
                                            int indentWidth)
{
    Buffer buffer = {0};
    if (!write_value(&buffer, value, 0, indentWidth < 0 ? 0 : indentWidth))
    {
        free(buffer.text);
        return NULL;
    }
    if (buffer.text == NULL) return strdup("");
    return buffer.text;
}

static int make_directory(const char *path)
{
    if (path == NULL || *path == '\0') return 1;
    if (mkdir(path, 0777) == 0 || errno == EEXIST) return 1;
    return 0;
}

static int mkdir_p(const char *path)
{
    if (path == NULL || *path == '\0') return 1;

    char *copy = strdup(path);
    if (copy == NULL) return 0;

    size_t length = strlen(copy);
    while (length > 1 && copy[length - 1] == '/') copy[--length] = '\0';

    for (char *cursor = copy + 1; *cursor != '\0'; cursor++)
    {
        if (*cursor != '/') continue;
        *cursor = '\0';
        if (!make_directory(copy))
        {
            free(copy);
            return 0;
        }
        *cursor = '/';
    }

    int result = make_directory(copy);
    free(copy);
    return result;
}

int LIBMATTI_MC_DataProvider_SaveStableIndent(const LIBMATTI_GSON_JsonElement *value,
                                              const char *path, int indentWidth)
{
    if (path == NULL) return 0;

    char *directory = strdup(path);
    if (directory == NULL) return 0;
    char *slash = strrchr(directory, '/');
    if (slash != NULL)
    {
        *slash = '\0';
        if (!mkdir_p(directory))
        {
            free(directory);
            return 0;
        }
    }
    free(directory);

    char *json = LIBMATTI_MC_DataProvider_ToStableJson(value, indentWidth);
    if (json == NULL) return 0;

    FILE *file = fopen(path, "wb");
    if (file == NULL)
    {
        free(json);
        return 0;
    }

    size_t length = strlen(json);
    int success = fwrite(json, 1, length, file) == length && fputc('\n', file) != EOF;
    if (fclose(file) != 0) success = 0;
    free(json);
    return success;
}

int LIBMATTI_MC_DataProvider_SaveStable(const LIBMATTI_GSON_JsonElement *value,
                                        const char *path)
{
    return LIBMATTI_MC_DataProvider_SaveStableIndent(value, path, INDENT_WIDTH);
}

int LIBMATTI_MC_DataProvider_SaveAll(LIBMATTI_GSON_JsonElement **values,
                                     const char **paths, size_t count)
{
    for (size_t i = 0; i < count; i++)
        if (!LIBMATTI_MC_DataProvider_SaveStable(values != NULL ? values[i] : NULL,
                                                 paths != NULL ? paths[i] : NULL))
            return 0;
    return 1;
}
