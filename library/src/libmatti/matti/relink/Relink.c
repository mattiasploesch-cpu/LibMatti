#define _POSIX_C_SOURCE 200809L

#include "libmatti/matti/relink/Relink.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <zlib.h>

#ifndef MATTI_MDK_REPOSITORY
#define MATTI_MDK_REPOSITORY "https://github.com/mattiasploesch-cpu/matti-mdk.git"
#endif

#define ACC_STATIC 0x0008u
#define ACC_SYNTHETIC 0x1000u

static char g_error[1024];

static int fail(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(g_error, sizeof(g_error), fmt, args);
    va_end(args);
    return -1;
}

const char *LIBMATTI_Relink_LastError(void)
{
    return g_error[0] != '\0' ? g_error : "no error";
}

static void *xmalloc(size_t size)
{
    void *pointer = malloc(size != 0 ? size : 1);
    if (pointer == NULL)
    {
        fprintf(stderr, "relink: out of memory\n");
        exit(1);
    }
    return pointer;
}

static void *xrealloc(void *pointer, size_t size)
{
    void *result = realloc(pointer, size != 0 ? size : 1);
    if (result == NULL)
    {
        fprintf(stderr, "relink: out of memory\n");
        exit(1);
    }
    return result;
}

static char *xstrdup(const char *text)
{
    if (text == NULL)
        return NULL;
    size_t length = strlen(text);
    char *copy = xmalloc(length + 1);
    memcpy(copy, text, length + 1);
    return copy;
}

static char *xstrndup(const char *text, size_t length)
{
    char *copy = xmalloc(length + 1);
    memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

static char *str_concat3(const char *a, const char *b, const char *c)
{
    size_t alen = a ? strlen(a) : 0;
    size_t blen = b ? strlen(b) : 0;
    size_t clen = c ? strlen(c) : 0;
    char *result = xmalloc(alen + blen + clen + 1);
    if (alen)
        memcpy(result, a, alen);
    if (blen)
        memcpy(result + alen, b, blen);
    if (clen)
        memcpy(result + alen + blen, c, clen);
    result[alen + blen + clen] = '\0';
    return result;
}

static char *path_join(const char *left, const char *right)
{
    size_t length = strlen(left);
    while (length > 1 && left[length - 1] == '/')
        length--;
    char *result = xmalloc(length + strlen(right) + 2);
    memcpy(result, left, length);
    result[length] = '/';
    strcpy(result + length + 1, right);
    return result;
}

static int ensure_dir(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return 0;
    size_t length = strlen(path);
    if (length >= 4096)
        return fail("path is too long: %s", path);

    char buffer[4096];
    memcpy(buffer, path, length + 1);
    for (char *cursor = buffer + 1; *cursor != '\0'; cursor++)
    {
        if (*cursor != '/')
            continue;
        *cursor = '\0';
        if (mkdir(buffer, 0777) != 0 && errno != EEXIST)
            return fail("cannot create %s: %s", buffer, strerror(errno));
        *cursor = '/';
    }
    if (mkdir(buffer, 0777) != 0 && errno != EEXIST)
        return fail("cannot create %s: %s", buffer, strerror(errno));
    return 0;
}

static int write_file(const char *path, const void *data, size_t size)
{
    char *parent = xstrdup(path);
    char *slash = strrchr(parent, '/');
    if (slash != NULL)
    {
        *slash = '\0';
        if (ensure_dir(parent) != 0)
        {
            free(parent);
            return -1;
        }
    }
    free(parent);

    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    if (size != 0 && fwrite(data, 1, size, file) != size)
    {
        fclose(file);
        return fail("cannot write %s: %s", path, strerror(errno));
    }
    if (fclose(file) != 0)
        return fail("cannot close %s: %s", path, strerror(errno));
    return 0;
}

static int write_text(const char *path, const char *text)
{
    return write_file(path, text, strlen(text));
}

static int read_file(const char *path, unsigned char **data, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return fail("cannot open %s: %s", path, strerror(errno));
    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return fail("cannot seek %s: %s", path, strerror(errno));
    }
    long length = ftell(file);
    if (length < 0)
    {
        fclose(file);
        return fail("cannot size %s: %s", path, strerror(errno));
    }
    if (fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return fail("cannot seek %s: %s", path, strerror(errno));
    }
    unsigned char *buffer = xmalloc((size_t) length + 1);
    size_t got = fread(buffer, 1, (size_t) length, file);
    fclose(file);
    if (got != (size_t) length)
        return fail("short read from %s", path);
    buffer[got] = '\0';
    *data = buffer;
    *size = got;
    return 0;
}

static int remove_tree(const char *path)
{
    struct stat info;
    if (lstat(path, &info) != 0)
        return errno == ENOENT ? 0 : -1;
    if (!S_ISDIR(info.st_mode))
        return unlink(path) == 0 ? 0 : -1;

    DIR *directory = opendir(path);
    if (directory == NULL)
        return -1;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        char *child = path_join(path, entry->d_name);
        remove_tree(child);
        free(child);
    }
    closedir(directory);
    return rmdir(path);
}

static int copy_tree(const char *source, const char *target)
{
    if (ensure_dir(target) != 0)
        return -1;
    DIR *directory = opendir(source);
    if (directory == NULL)
        return fail("cannot open MDK directory %s: %s", source, strerror(errno));
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        if (strcmp(entry->d_name, ".git") == 0 || strcmp(entry->d_name, "build") == 0)
            continue;
        char *from = path_join(source, entry->d_name);
        char *to = path_join(target, entry->d_name);
        struct stat info;
        int status = 0;
        if (lstat(from, &info) == 0 && S_ISDIR(info.st_mode))
            status = copy_tree(from, to);
        else
        {
            unsigned char *data = NULL;
            size_t size = 0;
            if (read_file(from, &data, &size) == 0)
            {
                status = write_file(to, data, size);
                free(data);
            }
            else
                status = -1;
        }
        free(from);
        free(to);
        if (status != 0)
        {
            closedir(directory);
            return -1;
        }
    }
    closedir(directory);
    return 0;
}

static int directory_nonempty(const char *path)
{
    DIR *directory = opendir(path);
    if (directory == NULL)
        return 0;
    int found = 0;
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL)
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
        {
            found = 1;
            break;
        }
    }
    closedir(directory);
    return found;
}

static int run_process(char *const argv[])
{
    pid_t child = fork();
    if (child < 0)
        return fail("cannot fork: %s", strerror(errno));
    if (child == 0)
    {
        execvp(argv[0], argv);
        _exit(127);
    }
    int status = 0;
    if (waitpid(child, &status, 0) < 0)
        return fail("cannot wait for %s: %s", argv[0], strerror(errno));
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return fail("%s failed with exit status %d", argv[0],
                    WIFEXITED(status) ? WEXITSTATUS(status) : -1);
    return 0;
}

static int seed_mdk(const char *output_dir)
{
    if (directory_nonempty(output_dir))
        return fail("output directory is not empty: %s", output_dir);
    if (ensure_dir(output_dir) != 0)
        return -1;

    const char *local = getenv("MATTI_MDK_DIR");
    if (local != NULL && local[0] != '\0')
    {
        if (copy_tree(local, output_dir) != 0)
            return fail("cannot copy MDK from %s", local);
    }
    else
    {
        const char *url = getenv("MATTI_MDK_URL");
        if (url == NULL || url[0] == '\0')
            url = MATTI_MDK_REPOSITORY;
        char *argv[] = {"git", "clone", "--depth", "1", (char *) url,
                        (char *) output_dir, NULL};
        if (run_process(argv) != 0)
            return fail("git clone failed (set MATTI_MDK_DIR to use a local checkout)");
    }

    char *helper = path_join(output_dir, "cmake/MattiMod.cmake");
    int ok = access(helper, R_OK) == 0;
    free(helper);
    if (!ok)
        return fail("MDK checkout has no cmake/MattiMod.cmake");
    return 0;
}

typedef struct ZipEntry
{
    char *name;
    unsigned char *data;
    size_t size;
} ZipEntry;

typedef struct Jar
{
    ZipEntry *classes;
    size_t class_count;
    size_t class_capacity;
    ZipEntry *resources;
    size_t resource_count;
    size_t resource_capacity;
    char *metadata;
    char *manifest;
} Jar;

static void free_entries(ZipEntry *entries, size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
        free(entries[i].name);
        free(entries[i].data);
    }
    free(entries);
}

static void free_jar(Jar *jar)
{
    free_entries(jar->classes, jar->class_count);
    free_entries(jar->resources, jar->resource_count);
    free(jar->metadata);
    free(jar->manifest);
    memset(jar, 0, sizeof(*jar));
}

static void entry_add(ZipEntry **entries, size_t *count, size_t *capacity,
                      char *name, unsigned char *data, size_t size)
{
    if (*count == *capacity)
    {
        *capacity = *capacity == 0 ? 8 : *capacity * 2;
        *entries = xrealloc(*entries, *capacity * sizeof(**entries));
    }
    (*entries)[*count].name = name;
    (*entries)[*count].data = data;
    (*entries)[*count].size = size;
    (*count)++;
}

static uint16_t rd16(const unsigned char *data, size_t offset)
{
    return (uint16_t) (data[offset] | ((uint16_t) data[offset + 1] << 8));
}

static uint32_t rd32(const unsigned char *data, size_t offset)
{
    return (uint32_t) data[offset] | ((uint32_t) data[offset + 1] << 8) |
           ((uint32_t) data[offset + 2] << 16) | ((uint32_t) data[offset + 3] << 24);
}

static size_t find_eocd(const unsigned char *data, size_t size)
{
    if (size < 22)
        return SIZE_MAX;
    for (size_t i = size - 22 + 1; i-- > 0;)
    {
        if (rd32(data, i) == 0x06054b50u)
            return i;
    }
    return SIZE_MAX;
}

static unsigned char *inflate_entry(const unsigned char *source, size_t compressed,
                                    size_t uncompressed, uint16_t method,
                                    size_t *output_size)
{
    if (method == 0)
    {
        unsigned char *copy = xmalloc(uncompressed + 1);
        if (compressed != 0)
            memcpy(copy, source, compressed < uncompressed ? compressed : uncompressed);
        copy[uncompressed] = '\0';
        *output_size = uncompressed;
        return copy;
    }
    if (method != 8)
    {
        fail("unsupported ZIP compression method %u", (unsigned) method);
        return NULL;
    }

    unsigned char *output = xmalloc(uncompressed + 1);
    z_stream stream;
    memset(&stream, 0, sizeof(stream));
    if (inflateInit2(&stream, -MAX_WBITS) != Z_OK)
    {
        free(output);
        fail("zlib: inflateInit2 failed");
        return NULL;
    }
    stream.next_in = (Bytef *) source;
    stream.avail_in = (uInt) compressed;
    stream.next_out = output;
    stream.avail_out = (uInt) (uncompressed + 1);

    int result = Z_OK;
    while (result == Z_OK && stream.avail_out != 0)
        result = inflate(&stream, Z_FINISH);
    size_t produced = stream.total_out;
    inflateEnd(&stream);
    if (result != Z_STREAM_END && result != Z_OK)
    {
        free(output);
        fail("zlib: inflate failed (%d)", result);
        return NULL;
    }
    if (produced != uncompressed)
    {
        free(output);
        fail("ZIP entry size mismatch: expected %zu, got %zu", uncompressed, produced);
        return NULL;
    }
    output[produced] = '\0';
    *output_size = produced;
    return output;
}

static int has_suffix(const char *text, const char *suffix)
{
    size_t text_length = strlen(text);
    size_t suffix_length = strlen(suffix);
    return text_length >= suffix_length &&
           strcmp(text + text_length - suffix_length, suffix) == 0;
}

static int safe_entry_name(const char *name)
{
    if (name[0] == '/' || name[0] == '\\')
        return 0;
    const char *start = name;
    while (*start != '\0')
    {
        const char *end = strchr(start, '/');
        size_t length = end ? (size_t) (end - start) : strlen(start);
        if (length == 2 && start[0] == '.' && start[1] == '.')
            return 0;
        if (length == 0 && end != NULL)
            return 0;
        if (end == NULL)
            break;
        start = end + 1;
    }
    return 1;
}

static int scan_zip(const char *path, Jar *jar)
{
    unsigned char *zip = NULL;
    size_t zip_size = 0;
    memset(jar, 0, sizeof(*jar));
    if (read_file(path, &zip, &zip_size) != 0)
        return -1;

    size_t eocd = find_eocd(zip, zip_size);
    if (eocd == SIZE_MAX)
    {
        free(zip);
        return fail("not a ZIP/JAR file: %s", path);
    }
    uint16_t entries = rd16(zip, eocd + 10);
    uint32_t central_offset = rd32(zip, eocd + 16);
    if (entries == 0xffffu || central_offset == 0xffffffffu)
    {
        free(zip);
        return fail("ZIP64 jars are not supported: %s", path);
    }

    size_t cursor = central_offset;
    for (uint16_t i = 0; i < entries; i++)
    {
        if (cursor + 46 > zip_size || rd32(zip, cursor) != 0x02014b50u)
        {
            free(zip);
            return fail("malformed ZIP central directory in %s", path);
        }
        uint16_t flags = rd16(zip, cursor + 8);
        uint16_t method = rd16(zip, cursor + 10);
        uint32_t compressed = rd32(zip, cursor + 20);
        uint32_t uncompressed = rd32(zip, cursor + 24);
        uint16_t name_length = rd16(zip, cursor + 28);
        uint16_t extra_length = rd16(zip, cursor + 30);
        uint16_t comment_length = rd16(zip, cursor + 32);
        uint32_t local_offset = rd32(zip, cursor + 42);
        if ((flags & 1u) != 0 || compressed == 0xffffffffu || uncompressed == 0xffffffffu)
        {
            free(zip);
            return fail("encrypted or ZIP64 entry is not supported in %s", path);
        }
        size_t name_offset = cursor + 46;
        if (name_offset + name_length > zip_size || local_offset + 30 > zip_size)
        {
            free(zip);
            return fail("malformed ZIP entry name in %s", path);
        }
        char *name = xstrndup((const char *) zip + name_offset, name_length);
        uint16_t local_name = rd16(zip, local_offset + 26);
        uint16_t local_extra = rd16(zip, local_offset + 28);
        size_t data_offset = (size_t) local_offset + 30 + local_name + local_extra;
        if (rd32(zip, local_offset) != 0x04034b50u || data_offset + compressed > zip_size)
        {
            free(name);
            free(zip);
            return fail("malformed ZIP local header in %s", path);
        }

        if (name_length != 0 && name[name_length - 1] == '/')
        {
            free(name);
        }
        else
        {
            size_t data_size = 0;
            unsigned char *data = inflate_entry(zip + data_offset, compressed,
                                               uncompressed, method, &data_size);
            if (data == NULL)
            {
                free(name);
                free(zip);
                return -1;
            }
            if (has_suffix(name, ".class"))
                entry_add(&jar->classes, &jar->class_count, &jar->class_capacity,
                          name, data, data_size);
            else if (safe_entry_name(name))
                entry_add(&jar->resources, &jar->resource_count,
                          &jar->resource_capacity, name, data, data_size);
            else
            {
                free(name);
                free(data);
            }
        }
        cursor += 46u + name_length + extra_length + comment_length;
    }

    for (size_t i = 0; i < jar->resource_count; i++)
    {
        const char *name = jar->resources[i].name;
        if (jar->metadata == NULL &&
            (strcmp(name, "META-INF/neoforge.mods.toml") == 0 ||
             strcmp(name, "META-INF/mattiforge.mods.toml") == 0))
            jar->metadata = xstrndup((const char *) jar->resources[i].data,
                                      jar->resources[i].size);
        if (jar->manifest == NULL && strcmp(name, "META-INF/MANIFEST.MF") == 0)
            jar->manifest = xstrndup((const char *) jar->resources[i].data,
                                     jar->resources[i].size);
    }
    free(zip);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Class file parser                                                          */
/* ------------------------------------------------------------------------- */

typedef struct Reader
{
    const unsigned char *data;
    size_t size;
    size_t offset;
    int error;
} Reader;

typedef struct Constant
{
    uint8_t tag;
    uint16_t a;
    uint16_t b;
    char *utf8;
} Constant;

typedef struct Param
{
    char *type;
    char *name;
} Param;

typedef struct Method
{
    char *name;
    char *descriptor;
    char *c_name;
    char *return_type;
    Param *params;
    size_t param_count;
    unsigned access;
    int constructor;
    int subscribe_event;
    char **log_strings;
    size_t log_string_count;
} Method;

typedef struct Class
{
    char *internal;
    char *prefix;
    Method *methods;
    size_t method_count;
    size_t method_capacity;
} Class;

typedef struct Program
{
    Class *classes;
    size_t class_count;
    size_t class_capacity;
    char **types;
    size_t type_count;
    size_t type_capacity;
    char *symbol;
} Program;

static uint8_t ru1(Reader *reader)
{
    if (reader->offset + 1 > reader->size)
    {
        reader->error = 1;
        return 0;
    }
    return reader->data[reader->offset++];
}

static uint16_t ru2(Reader *reader)
{
    if (reader->offset + 2 > reader->size)
    {
        reader->error = 1;
        return 0;
    }
    /* Class files are big-endian; the ZIP directory helpers above are LE. */
    uint16_t value = (uint16_t) (((uint16_t) reader->data[reader->offset] << 8) |
                                 reader->data[reader->offset + 1]);
    reader->offset += 2;
    return value;
}

static uint32_t ru4(Reader *reader)
{
    if (reader->offset + 4 > reader->size)
    {
        reader->error = 1;
        return 0;
    }
    uint32_t value = ((uint32_t) reader->data[reader->offset] << 24) |
                     ((uint32_t) reader->data[reader->offset + 1] << 16) |
                     ((uint32_t) reader->data[reader->offset + 2] << 8) |
                     reader->data[reader->offset + 3];
    reader->offset += 4;
    return value;
}

static const unsigned char *take(Reader *reader, size_t length)
{
    if (reader->offset + length > reader->size)
    {
        reader->error = 1;
        return NULL;
    }
    const unsigned char *result = reader->data + reader->offset;
    reader->offset += length;
    return result;
}

static void skip_attributes(Reader *reader, uint16_t count)
{
    for (uint16_t i = 0; i < count && !reader->error; i++)
    {
        ru2(reader);
        uint32_t length = ru4(reader);
        take(reader, length);
    }
}

static char *cp_utf8(Constant *constants, uint16_t count, uint16_t index)
{
    if (index == 0 || index >= count || constants[index].tag != 1)
        return NULL;
    return constants[index].utf8;
}

static char *sanitize_component(const char *text, size_t length)
{
    char *result = xmalloc(length * 2 + 1);
    size_t out = 0;
    for (size_t i = 0; i < length; i++)
    {
        unsigned char ch = (unsigned char) text[i];
        if (isalnum(ch) || ch == '_')
            result[out++] = (char) ch;
        else if (ch == '/' || ch == '$' || ch == '.')
            result[out++] = '_';
        else
            result[out++] = '_';
    }
    result[out] = '\0';
    return result;
}

static char *simple_name(const char *internal)
{
    const char *slash = strrchr(internal, '/');
    return sanitize_component(slash ? slash + 1 : internal,
                              strlen(slash ? slash + 1 : internal));
}

static char *capitalized(const char *text, size_t length)
{
    char *result = xmalloc(length + 1);
    for (size_t i = 0; i < length; i++)
    {
        unsigned char ch = (unsigned char) text[i];
        if (i == 0)
            result[i] = (char) toupper(ch);
        else if (ch == '$')
            result[i] = '_';
        else
            result[i] = (char) ch;
    }
    result[length] = '\0';
    return result;
}

static char *prefixed_path(const char *prefix, const char *rest)
{
    const char *last = strrchr(rest, '/');
    char *result = xstrdup(prefix);
    const char *cursor = rest;
    while (last != NULL && cursor < last)
    {
        const char *slash = strchr(cursor, '/');
        size_t length = (size_t) (slash - cursor);
        char *part = capitalized(cursor, length);
        char *next = str_concat3(result, part, "_");
        free(result);
        free(part);
        result = next;
        cursor = slash + 1;
    }
    char *leaf = sanitize_component(last ? last + 1 : rest,
                                    strlen(last ? last + 1 : rest));
    char *next = str_concat3(result, leaf, NULL);
    free(result);
    free(leaf);
    return next;
}

static char *prefix_for_internal(const Program *program, const char *internal)
{
    if (strncmp(internal, "net/minecraft/", 14) == 0)
        return str_concat3("LIBMATTI_MC_", simple_name(internal), NULL);
    if (strncmp(internal, "net/neoforged/neoforge/", 23) == 0)
        return prefixed_path("LIBMATTI_NEOFORGE_", internal + 23);
    if (strncmp(internal, "net/neoforged/fml/event/", 24) == 0)
        return prefixed_path("LIBMATTI_FML_", internal + 18);
    if (strncmp(internal, "net/neoforged/fml/", 18) == 0)
        return str_concat3("LIBMATTI_FML_", simple_name(internal), NULL);
    if (strncmp(internal, "net/neoforged/bus/", 18) == 0)
        return str_concat3("LIBMATTI_BUS_", simple_name(internal), NULL);
    if (strncmp(internal, "net/neoforged/", 14) == 0)
    {
        char *rest = sanitize_component(internal + 14, strlen(internal + 14));
        char *result = str_concat3("LIBMATTI_NEOFORGE_", rest, NULL);
        free(rest);
        return result;
    }
    char *simple = simple_name(internal);
    char *result = str_concat3(program->symbol, "_", simple);
    free(simple);
    return result;
}

static void program_add_type(Program *program, const char *type)
{
    for (size_t i = 0; i < program->type_count; i++)
    {
        if (strcmp(program->types[i], type) == 0)
            return;
    }
    if (program->type_count == program->type_capacity)
    {
        program->type_capacity = program->type_capacity == 0 ? 16 : program->type_capacity * 2;
        program->types = xrealloc(program->types,
                                  program->type_capacity * sizeof(*program->types));
    }
    program->types[program->type_count++] = xstrdup(type);
}

static char *ctype_for_internal(Program *program, const char *internal)
{
    if (strcmp(internal, "java/lang/String") == 0 ||
        strcmp(internal, "java/lang/CharSequence") == 0)
        return xstrdup("const char *");
    if (strncmp(internal, "java/", 5) == 0)
        return xstrdup("void *");

    for (size_t i = 0; i < program->class_count; i++)
    {
        if (strcmp(program->classes[i].internal, internal) == 0 &&
            program->classes[i].prefix != NULL)
        {
            char *result = str_concat3(program->classes[i].prefix, " *", NULL);
            program_add_type(program, program->classes[i].prefix);
            return result;
        }
    }

    char *prefix = prefix_for_internal(program, internal);
    program_add_type(program, prefix);
    char *result = str_concat3(prefix, " *", NULL);
    free(prefix);
    return result;
}

static char *descriptor_type(Program *program, const char **cursor)
{
    char tag = *(*cursor)++;
    switch (tag)
    {
    case 'V':
        return xstrdup("void");
    case 'Z':
    case 'B':
    case 'C':
    case 'S':
    case 'I':
        return xstrdup("int");
    case 'J':
        return xstrdup("long long");
    case 'F':
        return xstrdup("float");
    case 'D':
        return xstrdup("double");
    case '[':
    {
        char *element = descriptor_type(program, cursor);
        free(element);
        return xstrdup("void *");
    }
    case 'L':
    {
        const char *end = strchr(*cursor, ';');
        if (end == NULL)
        {
            fail("malformed object descriptor");
            return NULL;
        }
        char *internal = xstrndup(*cursor, (size_t) (end - *cursor));
        *cursor = end + 1;
        char *result = ctype_for_internal(program, internal);
        free(internal);
        return result;
    }
    default:
        fail("unsupported descriptor tag '%c'", tag);
        return NULL;
    }
}

static int parse_method_descriptor(Program *program, Method *method, const char *descriptor)
{
    const char *cursor = descriptor;
    if (*cursor++ != '(')
        return fail("malformed method descriptor: %s", descriptor);
    while (*cursor != '\0' && *cursor != ')')
    {
        char *type = descriptor_type(program, &cursor);
        if (type == NULL)
            return -1;
        method->params = xrealloc(method->params,
                                  (method->param_count + 1) * sizeof(*method->params));
        char name[32];
        snprintf(name, sizeof(name), "arg%zu", method->param_count);
        method->params[method->param_count].type = type;
        method->params[method->param_count].name = xstrdup(name);
        method->param_count++;
    }
    if (*cursor++ != ')')
        return fail("malformed method descriptor: %s", descriptor);
    method->return_type = descriptor_type(program, &cursor);
    return method->return_type != NULL ? 0 : -1;
}

static uint16_t code_u2(const unsigned char *code, size_t size, size_t offset)
{
    if (offset + 2 > size)
        return 0;
    return (uint16_t) (((uint16_t) code[offset] << 8) | code[offset + 1]);
}

static uint32_t code_u4(const unsigned char *code, size_t size, size_t offset)
{
    if (offset + 4 > size)
        return 0;
    return ((uint32_t) code[offset] << 24) | ((uint32_t) code[offset + 1] << 16) |
           ((uint32_t) code[offset + 2] << 8) | code[offset + 3];
}

static size_t jvm_instruction_length(const unsigned char *code, size_t size, size_t pc)
{
    if (pc >= size)
        return 0;
    unsigned op = code[pc];
    switch (op)
    {
    case 0x10:
        return 2; /* bipush */
    case 0x11:
        return 3; /* sipush */
    case 0x12:
        return 2; /* ldc */
    case 0x13:
    case 0x14:
        return 3; /* ldc_w / ldc2_w */
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3a:
        return 2; /* load/store with an index byte */
    case 0x84:
        return 3; /* iinc */
    case 0xa9:
        return 2; /* ret */
    case 0xaa:
    {
        size_t base = (pc + 4) & ~(size_t) 3;
        if (base + 12 > size)
            return size - pc;
        int32_t low = (int32_t) code_u4(code, size, base + 4);
        int32_t high = (int32_t) code_u4(code, size, base + 8);
        if (high < low)
            return base + 12 - pc;
        size_t count = (size_t) ((int64_t) high - (int64_t) low + 1);
        if (count > (size - base - 12) / 4)
            return size - pc;
        return base + 12 + count * 4 - pc;
    }
    case 0xab:
    {
        size_t base = (pc + 4) & ~(size_t) 3;
        if (base + 8 > size)
            return size - pc;
        int32_t pairs = (int32_t) code_u4(code, size, base + 4);
        if (pairs < 0 || (size_t) pairs > (size - base - 8) / 8)
            return size - pc;
        return base + 8 + (size_t) pairs * 8 - pc;
    }
    case 0xb2:
    case 0xb3:
    case 0xb4:
    case 0xb5:
    case 0xb6:
    case 0xb7:
    case 0xb8:
        return 3; /* get/put field, invoke virtual/special/static */
    case 0xb9:
    case 0xba:
        return 5; /* invokeinterface / invokedynamic */
    case 0xbb:
        return 3; /* new */
    case 0xbc:
        return 2; /* newarray */
    case 0xbd:
        return 3; /* anewarray */
    case 0xc0:
    case 0xc1:
        return 3; /* checkcast / instanceof */
    case 0xc4:
        if (pc + 1 >= size)
            return 1;
        return code[pc + 1] == 0x84 ? 6 : 4; /* wide iinc / wide */
    case 0xc5:
        return 4; /* multianewarray */
    case 0xc6:
    case 0xc7:
        return 3; /* ifnull / ifnonnull */
    case 0xc8:
    case 0xc9:
        return 5; /* goto_w / jsr_w */
    default:
        if ((op >= 0x99 && op <= 0xa8))
            return 3;
        return 1;
    }
}

static char *cp_class_name(Constant *constants, uint16_t count, uint16_t index)
{
    if (index == 0 || index >= count || constants[index].tag != 7)
        return NULL;
    return cp_utf8(constants, count, constants[index].a);
}

static char *cp_ref_owner(Constant *constants, uint16_t count, uint16_t index)
{
    if (index == 0 || index >= count ||
        (constants[index].tag != 10 && constants[index].tag != 11))
        return NULL;
    return cp_class_name(constants, count, constants[index].a);
}

static char *cp_ref_name(Constant *constants, uint16_t count, uint16_t index)
{
    if (index == 0 || index >= count ||
        (constants[index].tag != 10 && constants[index].tag != 11))
        return NULL;
    uint16_t name_and_type = constants[index].b;
    if (name_and_type == 0 || name_and_type >= count ||
        constants[name_and_type].tag != 12)
        return NULL;
    return cp_utf8(constants, count, constants[name_and_type].a);
}

static void method_add_log(Method *method, const char *text)
{
    if (text == NULL)
        return;
    method->log_strings = xrealloc(method->log_strings,
                                   (method->log_string_count + 1) * sizeof(*method->log_strings));
    method->log_strings[method->log_string_count++] = xstrdup(text);
}

static void extract_method_logs(Method *method, const unsigned char *code, size_t size,
                                Constant *constants, uint16_t constant_count)
{
    const char *last_string = NULL;
    for (size_t pc = 0; pc < size;)
    {
        unsigned op = code[pc];
        if (op == 0x12 && pc + 1 < size)
        {
            uint16_t index = code[pc + 1];
            if (index != 0 && index < constant_count && constants[index].tag == 8)
                last_string = cp_utf8(constants, constant_count, constants[index].a);
        }
        else if (op == 0x13 && pc + 2 < size)
        {
            uint16_t index = code_u2(code, size, pc + 1);
            if (index != 0 && index < constant_count && constants[index].tag == 8)
                last_string = cp_utf8(constants, constant_count, constants[index].a);
        }
        else if ((op == 0xb6 || op == 0xb8 || op == 0xb9) && pc + 2 < size)
        {
            uint16_t index = code_u2(code, size, pc + 1);
            const char *owner = cp_ref_owner(constants, constant_count, index);
            const char *name = cp_ref_name(constants, constant_count, index);
            if (owner != NULL && strcmp(owner, "org/slf4j/Logger") == 0 && name != NULL &&
                (strcmp(name, "info") == 0 || strcmp(name, "warn") == 0 ||
                 strcmp(name, "error") == 0 || strcmp(name, "debug") == 0 ||
                 strcmp(name, "trace") == 0))
                method_add_log(method, last_string);
        }
        size_t length = jvm_instruction_length(code, size, pc);
        if (length == 0)
            break;
        pc += length;
    }
}

static void skip_annotation(Reader *reader);

static void skip_element_value(Reader *reader)
{
    uint8_t tag = ru1(reader);
    switch (tag)
    {
    case 'B':
    case 'C':
    case 'D':
    case 'F':
    case 'I':
    case 'J':
    case 'S':
    case 'Z':
    case 's':
        ru2(reader);
        break;
    case 'e':
        ru2(reader);
        ru2(reader);
        break;
    case 'c':
        ru2(reader);
        break;
    case '@':
        skip_annotation(reader);
        break;
    case '[':
    {
        uint16_t count = ru2(reader);
        for (uint16_t i = 0; i < count && !reader->error; i++)
            skip_element_value(reader);
        break;
    }
    default:
        reader->error = 1;
        break;
    }
}

static void skip_annotation(Reader *reader)
{
    ru2(reader);
    uint16_t pairs = ru2(reader);
    for (uint16_t i = 0; i < pairs && !reader->error; i++)
    {
        ru2(reader);
        skip_element_value(reader);
    }
}

static void parse_annotation_table(Reader *reader, Constant *constants,
                                   uint16_t constant_count, int *subscribe_event)
{
    uint16_t count = ru2(reader);
    for (uint16_t i = 0; i < count && !reader->error; i++)
    {
        uint16_t type_index = ru2(reader);
        const char *type = cp_utf8(constants, constant_count, type_index);
        if (type != NULL && strcmp(type, "Lnet/neoforged/bus/api/SubscribeEvent;") == 0)
            *subscribe_event = 1;
        uint16_t pairs = ru2(reader);
        for (uint16_t p = 0; p < pairs && !reader->error; p++)
        {
            ru2(reader);
            skip_element_value(reader);
        }
    }
}

static void parse_code_attribute(const unsigned char *data, size_t length,
                                 Constant *constants, uint16_t constant_count, Method *method)
{
    Reader reader = {data, length, 0, 0};
    ru2(&reader); /* max_stack */
    ru2(&reader); /* max_locals */
    uint32_t code_length = ru4(&reader);
    const unsigned char *code = take(&reader, code_length);
    uint16_t exception_count = ru2(&reader);
    take(&reader, (size_t) exception_count * 8);
    uint16_t attribute_count = ru2(&reader);
    skip_attributes(&reader, attribute_count);
    if (method != NULL && code != NULL && code_length != 0)
        extract_method_logs(method, code, code_length, constants, constant_count);
}

static void parse_method_attributes(Reader *reader, uint16_t count,
                                    Constant *constants, uint16_t constant_count, Method *method)
{
    if (method == NULL)
    {
        skip_attributes(reader, count);
        return;
    }
    for (uint16_t i = 0; i < count && !reader->error; i++)
    {
        uint16_t name_index = ru2(reader);
        uint32_t length = ru4(reader);
        const unsigned char *data = take(reader, length);
        if (reader->error || data == NULL)
            break;
        const char *name = cp_utf8(constants, constant_count, name_index);
        if (name == NULL)
            continue;
        if (strcmp(name, "Code") == 0)
            parse_code_attribute(data, length, constants, constant_count, method);
        else if (strcmp(name, "RuntimeVisibleAnnotations") == 0 ||
                 strcmp(name, "RuntimeInvisibleAnnotations") == 0)
        {
            Reader annotations = {data, length, 0, 0};
            parse_annotation_table(&annotations, constants, constant_count,
                                   &method->subscribe_event);
        }
    }
}

static void free_method(Method *method)
{
    if (method == NULL)
        return;
    free(method->name);
    free(method->descriptor);
    free(method->c_name);
    free(method->return_type);
    for (size_t i = 0; i < method->param_count; i++)
    {
        free(method->params[i].type);
        free(method->params[i].name);
    }
    free(method->params);
    for (size_t i = 0; i < method->log_string_count; i++)
        free(method->log_strings[i]);
    free(method->log_strings);
    memset(method, 0, sizeof(*method));
}

static Class *program_add_class(Program *program, const char *internal)
{
    for (size_t i = 0; i < program->class_count; i++)
    {
        if (strcmp(program->classes[i].internal, internal) == 0)
            return NULL;
    }
    if (program->class_count == program->class_capacity)
    {
        program->class_capacity = program->class_capacity == 0 ? 8 : program->class_capacity * 2;
        program->classes = xrealloc(program->classes,
                                    program->class_capacity * sizeof(*program->classes));
    }
    Class *klass = &program->classes[program->class_count++];
    memset(klass, 0, sizeof(*klass));
    klass->internal = xstrdup(internal);
    char *simple = simple_name(internal);
    klass->prefix = str_concat3(program->symbol, "_", simple);
    free(simple);
    return klass;
}

static int parse_class(Program *program, const unsigned char *data, size_t size)
{
    Reader reader = {data, size, 0, 0};
    if (ru4(&reader) != 0xcafebabeu)
        return 0;
    ru2(&reader);
    ru2(&reader);
    uint16_t constant_count = ru2(&reader);
    if (constant_count == 0 || reader.error)
        return 0;
    Constant *constants = calloc(constant_count, sizeof(*constants));
    if (constants == NULL)
        return fail("out of memory while parsing class");

    for (uint16_t i = 1; i < constant_count && !reader.error; i++)
    {
        constants[i].tag = ru1(&reader);
        switch (constants[i].tag)
        {
        case 1:
        {
            uint16_t length = ru2(&reader);
            const unsigned char *text = take(&reader, length);
            if (text != NULL)
                constants[i].utf8 = xstrndup((const char *) text, length);
            break;
        }
        case 3:
        case 4:
            take(&reader, 4);
            break;
        case 5:
        case 6:
            take(&reader, 8);
            i++;
            break;
        case 7:
        case 8:
        case 16:
        case 19:
        case 20:
            constants[i].a = ru2(&reader);
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 17:
        case 18:
            constants[i].a = ru2(&reader);
            constants[i].b = ru2(&reader);
            break;
        case 15:
            ru1(&reader);
            constants[i].a = ru2(&reader);
            break;
        default:
            free(constants);
            return 0;
        }
    }

    ru2(&reader); /* access flags */
    uint16_t this_class = ru2(&reader);
    ru2(&reader);
    uint16_t interfaces = ru2(&reader);
    take(&reader, (size_t) interfaces * 2);

    const unsigned char *class_name_address = NULL;
    if (this_class != 0 && this_class < constant_count &&
        constants[this_class].tag == 7)
        class_name_address = (const unsigned char *) cp_utf8(constants, constant_count,
                                                             constants[this_class].a);
    if (class_name_address == NULL)
    {
        free(constants);
        return 0;
    }
    const char *internal = (const char *) class_name_address;
    if (strcmp(internal, "module-info") == 0 || strcmp(internal, "package-info") == 0)
    {
        free(constants);
        return 0;
    }

    Class *klass = program_add_class(program, internal);
    uint16_t fields = ru2(&reader);
    for (uint16_t i = 0; i < fields && !reader.error; i++)
    {
        ru2(&reader);
        ru2(&reader);
        ru2(&reader);
        uint16_t attributes = ru2(&reader);
        skip_attributes(&reader, attributes);
    }

    uint16_t method_count = ru2(&reader);
    for (uint16_t i = 0; i < method_count && !reader.error; i++)
    {
        unsigned access = ru2(&reader);
        uint16_t name_index = ru2(&reader);
        uint16_t descriptor_index = ru2(&reader);
        uint16_t attributes = ru2(&reader);
        char *name = cp_utf8(constants, constant_count, name_index);
        char *descriptor = cp_utf8(constants, constant_count, descriptor_index);
        Method method;
        memset(&method, 0, sizeof(method));
        method.name = xstrdup(name);
        method.descriptor = xstrdup(descriptor);
        method.access = access;
        method.constructor = name != NULL && strcmp(name, "<init>") == 0;

        int keep = klass != NULL && name != NULL && descriptor != NULL &&
                   (access & ACC_SYNTHETIC) == 0 && strcmp(name, "<clinit>") != 0;
        if (!keep)
        {
            parse_method_attributes(&reader, attributes, constants, constant_count, NULL);
            free_method(&method);
            continue;
        }

        if (parse_method_descriptor(program, &method, descriptor) != 0)
        {
            parse_method_attributes(&reader, attributes, constants, constant_count, NULL);
            free_method(&method);
            continue;
        }

        if (method.constructor)
        {
            free(method.return_type);
            method.return_type = str_concat3(klass->prefix, " *", NULL);
        }
        parse_method_attributes(&reader, attributes, constants, constant_count, &method);

        if (klass->method_count == klass->method_capacity)
        {
            klass->method_capacity = klass->method_capacity == 0
                                             ? 8
                                             : klass->method_capacity * 2;
            klass->methods = xrealloc(klass->methods,
                                      klass->method_capacity * sizeof(*klass->methods));
        }
        klass->methods[klass->method_count++] = method;
    }
    skip_attributes(&reader, ru2(&reader));

    for (uint16_t i = 1; i < constant_count; i++)
        free(constants[i].utf8);
    free(constants);
    return 0;
}

static int method_compare(const void *left, const void *right)
{
    const Method *a = left;
    const Method *b = right;
    int by_name = strcmp(a->name, b->name);
    if (by_name != 0)
        return by_name;
    return strcmp(a->descriptor, b->descriptor);
}

static int class_compare(const void *left, const void *right)
{
    const Class *a = left;
    const Class *b = right;
    return strcmp(a->internal, b->internal);
}

static char *camel_method(const char *name)
{
    if (strcmp(name, "<init>") == 0)
        return xstrdup("New");
    char *result = sanitize_component(name, strlen(name));
    if (result[0] != '\0')
        result[0] = (char) toupper((unsigned char) result[0]);
    return result;
}

static int name_used(char **names, size_t count, const char *name)
{
    for (size_t i = 0; i < count; i++)
    {
        if (strcmp(names[i], name) == 0)
            return 1;
    }
    return 0;
}

static void assign_class_prefixes(Program *program)
{
    char **used = NULL;
    size_t used_count = 0;
    for (size_t i = 0; i < program->class_count; i++)
    {
        Class *klass = &program->classes[i];
        char *simple = simple_name(klass->internal);
        char *base = str_concat3(program->symbol, "_", simple);
        free(simple);
        char *candidate = xstrdup(base);
        unsigned suffix = 2;
        while (name_used(used, used_count, candidate))
        {
            free(candidate);
            char number[32];
            snprintf(number, sizeof(number), "_%u", suffix++);
            candidate = str_concat3(base, number, NULL);
        }
        free(base);
        free(klass->prefix);
        klass->prefix = candidate;
        program_add_type(program, klass->prefix);
        used = xrealloc(used, (used_count + 1) * sizeof(*used));
        used[used_count++] = xstrdup(candidate);

        for (size_t j = 0; j < klass->method_count; j++)
        {
            Method *method = &klass->methods[j];
            if (method->constructor)
            {
                free(method->return_type);
                method->return_type = str_concat3(klass->prefix, " *", NULL);
            }
        }
    }
    for (size_t i = 0; i < used_count; i++)
        free(used[i]);
    free(used);
}

static void assign_names(Class *klass)
{
    qsort(klass->methods, klass->method_count, sizeof(*klass->methods), method_compare);
    char **used = NULL;
    size_t used_count = 0;
    for (size_t i = 0; i < klass->method_count; i++)
    {
        char *method = camel_method(klass->methods[i].name);
        char *base = str_concat3(klass->prefix, "_", method);
        free(method);
        char *candidate = xstrdup(base);
        unsigned suffix = 2;
        while (name_used(used, used_count, candidate))
        {
            free(candidate);
            char number[32];
            snprintf(number, sizeof(number), "_%u", suffix++);
            candidate = str_concat3(base, number, NULL);
        }
        klass->methods[i].c_name = candidate;
        used = xrealloc(used, (used_count + 1) * sizeof(*used));
        used[used_count++] = xstrdup(candidate);
        free(base);
    }
    for (size_t i = 0; i < used_count; i++)
        free(used[i]);
    free(used);
}

static size_t program_method_count(const Program *program)
{
    size_t total = 0;
    for (size_t i = 0; i < program->class_count; i++)
        total += program->classes[i].method_count;
    return total;
}

/* ------------------------------------------------------------------------- */
/* Metadata                                                                   */
/* ------------------------------------------------------------------------- */

static char *trim_copy(const char *text, size_t length)
{
    while (length > 0 && isspace((unsigned char) *text))
    {
        text++;
        length--;
    }
    while (length > 0 && isspace((unsigned char) text[length - 1]))
        length--;
    return xstrndup(text, length);
}

static char *parse_toml_value(const char *cursor)
{
    while (*cursor == ' ' || *cursor == '\t')
        cursor++;
    if (cursor[0] == '\'' && cursor[1] == '\'' && cursor[2] == '\'')
    {
        const char *end = strstr(cursor + 3, "'''");
        if (end == NULL)
            return NULL;
        return trim_copy(cursor + 3, (size_t) (end - cursor - 3));
    }
    if (cursor[0] == '"' && cursor[1] == '"' && cursor[2] == '"')
    {
        const char *end = strstr(cursor + 3, "\"\"\"");
        if (end == NULL)
            return NULL;
        return trim_copy(cursor + 3, (size_t) (end - cursor - 3));
    }
    if (*cursor == '"')
    {
        cursor++;
        size_t capacity = strlen(cursor) + 1;
        char *result = xmalloc(capacity);
        size_t out = 0;
        while (*cursor != '\0' && *cursor != '"')
        {
            if (*cursor == '\\' && cursor[1] != '\0')
            {
                cursor++;
                switch (*cursor)
                {
                case 'n':
                    result[out++] = '\n';
                    break;
                case 't':
                    result[out++] = '\t';
                    break;
                case 'r':
                    result[out++] = '\r';
                    break;
                default:
                    result[out++] = *cursor;
                    break;
                }
            }
            else
                result[out++] = *cursor;
            cursor++;
        }
        result[out] = '\0';
        return result;
    }
    if (*cursor == '\'')
    {
        cursor++;
        const char *end = strchr(cursor, '\'');
        if (end == NULL)
            return NULL;
        return xstrndup(cursor, (size_t) (end - cursor));
    }
    const char *end = cursor;
    while (*end != '\0' && *end != '\n' && *end != '#')
        end++;
    return trim_copy(cursor, (size_t) (end - cursor));
}

static char *toml_value(const char *text, const char *key)
{
    if (text == NULL)
        return NULL;
    size_t key_length = strlen(key);
    const char *cursor = text;
    while (*cursor != '\0')
    {
        const char *line_end = strchr(cursor, '\n');
        const char *line = cursor;
        while (*line == ' ' || *line == '\t')
            line++;
        if (*line != '#' && strncmp(line, key, key_length) == 0)
        {
            const char *after = line + key_length;
            while (*after == ' ' || *after == '\t')
                after++;
            if (*after == '=')
            {
                char *value = parse_toml_value(after + 1);
                if (value != NULL && value[0] != '\0' && strstr(value, "${") == NULL)
                    return value;
                free(value);
            }
        }
        if (line_end == NULL)
            break;
        cursor = line_end + 1;
    }
    return NULL;
}

static char *manifest_value(const char *text, const char *key)
{
    if (text == NULL)
        return NULL;
    size_t key_length = strlen(key);
    const char *cursor = text;
    while (*cursor != '\0')
    {
        if (strncmp(cursor, key, key_length) == 0 && cursor[key_length] == ':')
        {
            const char *value = cursor + key_length + 1;
            while (*value == ' ')
                value++;
            const char *end = value;
            while (*end != '\0' && *end != '\r' && *end != '\n')
                end++;
            return xstrndup(value, (size_t) (end - value));
        }
        const char *end = strchr(cursor, '\n');
        if (end == NULL)
            break;
        cursor = end + 1;
    }
    return NULL;
}

static char *sanitize_mod_id(const char *raw)
{
    size_t length = strlen(raw);
    char *result = xmalloc(80);
    size_t out = 0;
    for (size_t i = 0; i < length && out < 64; i++)
    {
        unsigned char ch = (unsigned char) raw[i];
        if (isalnum(ch) || ch == '_')
            result[out++] = (char) tolower(ch);
        else
            result[out++] = '_';
    }
    result[out] = '\0';
    if (out == 0)
        strcpy(result, "relinked");
    if (!isalpha((unsigned char) result[0]))
    {
        char temporary[70];
        snprintf(temporary, sizeof(temporary), "mod_%s", result);
        strcpy(result, temporary);
    }
    return result;
}

static char *c_symbol(const char *mod_id)
{
    char *result = sanitize_component(mod_id, strlen(mod_id));
    if (!isalpha((unsigned char) result[0]))
    {
        char *prefixed = str_concat3("mod_", result, NULL);
        free(result);
        result = prefixed;
    }
    return result;
}

static char *jar_stem(const char *path)
{
    const char *slash = strrchr(path, '/');
    const char *name = slash ? slash + 1 : path;
    char *result = xstrdup(name);
    char *dot = strrchr(result, '.');
    if (dot != NULL && strcmp(dot, ".jar") == 0)
        *dot = '\0';
    if (result[0] == '\0')
    {
        free(result);
        result = xstrdup("relinked");
    }
    return result;
}

static void json_escape(FILE *file, const char *text)
{
    for (const unsigned char *cursor = (const unsigned char *) text; *cursor; cursor++)
    {
        switch (*cursor)
        {
        case '"':
            fputs("\\\"", file);
            break;
        case '\\':
            fputs("\\\\", file);
            break;
        case '\n':
            fputs("\\n", file);
            break;
        case '\r':
            fputs("\\r", file);
            break;
        case '\t':
            fputs("\\t", file);
            break;
        default:
            if (*cursor < 0x20)
                fprintf(file, "\\u%04x", *cursor);
            else
                fputc(*cursor, file);
            break;
        }
    }
}

static void toml_escape(FILE *file, const char *text)
{
    for (const unsigned char *cursor = (const unsigned char *) text; *cursor; cursor++)
    {
        if (*cursor == '"' || *cursor == '\\')
            fputc('\\', file);
        if (*cursor == '\n' || *cursor == '\r')
            fputc(' ', file);
        else
            fputc(*cursor, file);
    }
}

/* ------------------------------------------------------------------------- */
/* Writers                                                                    */
/* ------------------------------------------------------------------------- */

static int write_header(const char *path, const Program *program, const char *symbol)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "/* Generated by relink - DO NOT EDIT. */\n");
    fprintf(file, "#ifndef LIBMATTI_RELINK_%s_H\n", symbol);
    fprintf(file, "#define LIBMATTI_RELINK_%s_H\n\n", symbol);
    fprintf(file, "#include <stddef.h>\n#include <stdint.h>\n");
    fprintf(file, "#include \"libmatti/mod.h\"\n\n");
    fprintf(file, "#ifndef LIBMATTI_API\n#define LIBMATTI_API\n#endif\n\n");
    fprintf(file, "#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n");
    fprintf(file, "/* Java object types referenced by the relinked signatures. */\n");
    for (size_t i = 0; i < program->type_count; i++)
    {
        /* Library types (MC/NeoForge/FML/BUS) are already declared by mod.h
         * and its generated Java surface. Only relinked mod classes need a
         * forward declaration here. */
        size_t symbol_length = strlen(program->symbol);
        if (strncmp(program->types[i], program->symbol, symbol_length) != 0 ||
            program->types[i][symbol_length] != '_')
            continue;
        fprintf(file, "typedef struct %s %s;\n", program->types[i], program->types[i]);
    }
    fputc('\n', file);

    for (size_t i = 0; i < program->class_count; i++)
    {
        const Class *klass = &program->classes[i];
        fprintf(file, "/* Java: %s */\n", klass->internal);
        for (size_t j = 0; j < klass->method_count; j++)
        {
            const Method *method = &klass->methods[j];
            fprintf(file, "LIBMATTI_API %s %s(", method->return_type, method->c_name);
            int first = 1;
            if (!method->constructor && (method->access & ACC_STATIC) == 0)
            {
                fprintf(file, "%s *self", klass->prefix);
                first = 0;
            }
            for (size_t p = 0; p < method->param_count; p++)
            {
                if (!first)
                    fputs(", ", file);
                fprintf(file, "%s %s", method->params[p].type, method->params[p].name);
                first = 0;
            }
            fprintf(file, "%s);\n", first ? "void" : "");
        }
        fputc('\n', file);
    }
    fprintf(file, "#ifdef __cplusplus\n}\n#endif\n\n#endif\n");
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static void write_c_string(FILE *file, const char *text)
{
    fputc('"', file);
    for (const unsigned char *cursor = (const unsigned char *) text; cursor != NULL && *cursor; cursor++)
    {
        switch (*cursor)
        {
        case '"':
            fputs("\\\"", file);
            break;
        case '\\':
            fputs("\\\\", file);
            break;
        case '\n':
            fputs("\\n", file);
            break;
        case '\r':
            fputs("\\r", file);
            break;
        case '\t':
            fputs("\\t", file);
            break;
        default:
            if (*cursor < 0x20 || *cursor >= 0x7f)
                fprintf(file, "\\%03o", *cursor);
            else
                fputc(*cursor, file);
            break;
        }
    }
    fputc('"', file);
}

static void write_default_return(FILE *file, const char *return_type)
{
    if (return_type == NULL || strcmp(return_type, "void") == 0)
        return;
    if (return_type[strlen(return_type) - 1] == '*')
        fprintf(file, "    return NULL;\n");
    else if (strcmp(return_type, "float") == 0)
        fprintf(file, "    return 0.0f;\n");
    else if (strcmp(return_type, "double") == 0)
        fprintf(file, "    return 0.0;\n");
    else
        fprintf(file, "    return 0;\n");
}

static void write_method_signature(FILE *file, const Class *klass, const Method *method)
{
    fprintf(file, "%s %s(", method->return_type, method->c_name);
    int first = 1;
    if (!method->constructor && (method->access & ACC_STATIC) == 0)
    {
        fprintf(file, "%s *self", klass->prefix);
        first = 0;
    }
    for (size_t p = 0; p < method->param_count; p++)
    {
        if (!first)
            fputs(", ", file);
        fprintf(file, "%s %s", method->params[p].type, method->params[p].name);
        first = 0;
    }
    fprintf(file, "%s)", first ? "void" : "");
}

static int write_source(const char *path, const Program *program, const char *symbol,
                        const char *mod_id, size_t method_count)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "/* Generated by relink - DO NOT EDIT. */\n");
    fprintf(file, "#include \"mod.h\"\n");
    fprintf(file, "#include \"libmatti/cpw/modlauncher/LogManager.h\"\n");
    fprintf(file, "#include \"libmatti/net/neoforged/fml/javafmlmod/FMLModContainer.h\"\n");
    fprintf(file, "#include \"libmatti/matti/NotImplementedException.h\"\n");
    fprintf(file, "#include <stddef.h>\n\n");

    for (size_t i = 0; i < program->class_count; i++)
    {
        const Class *klass = &program->classes[i];
        fprintf(file, "/* Java: %s */\n", klass->internal);
        for (size_t j = 0; j < klass->method_count; j++)
        {
            const Method *method = &klass->methods[j];
            write_method_signature(file, klass, method);
            fprintf(file, "\n{\n");

            if (method->log_string_count > 0)
            {
                fprintf(file, "    /* Java logger calls extracted from the class file. */\n");
                for (size_t l = 0; l < method->log_string_count; l++)
                {
                    fprintf(file, "    LIBMATTI_ML_Logger_Info(LIBMATTI_ML_LogManager_GetLogger(), NULL, ");
                    write_c_string(file, method->log_strings[l]);
                    fprintf(file, ");\n");
                }
                if (!method->constructor && (method->access & ACC_STATIC) == 0)
                    fprintf(file, "    (void) self;\n");
                for (size_t p = 0; p < method->param_count; p++)
                    fprintf(file, "    (void) %s;\n", method->params[p].name);
                write_default_return(file, method->return_type);
            }
            else
            {
                fprintf(file, "    LIBMATTI_NotImplementedException(\"");
                for (const char *cursor = klass->internal; *cursor; cursor++)
                {
                    if (*cursor == '\\' || *cursor == '"')
                        fputc('\\', file);
                    fputc(*cursor, file);
                }
                fprintf(file, "#");
                for (const char *cursor = method->name; *cursor; cursor++)
                {
                    if (*cursor == '\\' || *cursor == '"')
                        fputc('\\', file);
                    fputc(*cursor, file);
                }
                fprintf(file, "%s\");\n", method->descriptor);
                if (!method->constructor && (method->access & ACC_STATIC) == 0)
                    fprintf(file, "    (void) self;\n");
                for (size_t p = 0; p < method->param_count; p++)
                    fprintf(file, "    (void) %s;\n", method->params[p].name);
                write_default_return(file, method->return_type);
            }
            fprintf(file, "}\n\n");
        }
    }

    fprintf(file, "/* MattiForge entry point. */\n");
    fprintf(file, "void %s_init(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args)\n{\n", symbol);
    fprintf(file, "    (void) args;\n");
    fprintf(file, "    LIBMATTI_ML_Logger_Info(LIBMATTI_ML_LogManager_GetLogger(), NULL,\n");
    fprintf(file, "                            \"relinked %s: %zu classes / %zu methods\");\n",
            mod_id, program->class_count, method_count);
    fprintf(file, "\n    /* The event bridge is not ported yet: run the translated @SubscribeEvent\n");
    fprintf(file, "     * logger bodies at mod startup so their Java strings are not lost. */\n");
    for (size_t i = 0; i < program->class_count; i++)
    {
        const Class *klass = &program->classes[i];
        for (size_t j = 0; j < klass->method_count; j++)
        {
            const Method *method = &klass->methods[j];
            if (!method->subscribe_event || method->log_string_count == 0 ||
                method->constructor || method->param_count != 1)
                continue;
            if ((method->access & ACC_STATIC) != 0)
                fprintf(file, "    %s(NULL);\n", method->c_name);
            else
                fprintf(file, "    %s(NULL, NULL);\n", method->c_name);
        }
    }
    fprintf(file, "}\n");
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_entry(const char *path, const char *symbol, const char *mod_id,
                       size_t classes, size_t methods)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "/* Generated by relink: MattiForge entry point. */\n");
    fprintf(file, "#include \"libmatti/cpw/modlauncher/LogManager.h\"\n");
    fprintf(file, "#include \"libmatti/net/neoforged/fml/javafmlmod/FMLModContainer.h\"\n\n");
    fprintf(file, "void %s_init(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args)\n{\n", symbol);
    fprintf(file, "    (void) args;\n");
    fprintf(file, "    LIBMATTI_ML_Logger_Info(LIBMATTI_ML_LogManager_GetLogger(), NULL,\n");
    fprintf(file, "                            \"relinked %s: %zu classes / %zu methods\");\n",
            mod_id, classes, methods);
    fprintf(file, "}\n");
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_cmake(const char *path, const char *symbol, const char *mod_id,
                       const char *version)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "# Generated by relink for mod id \"%s\".\n", mod_id);
    fprintf(file, "matti_add_mod(%s\n", symbol);
    fprintf(file, "        MOD_ID %s\n", mod_id);
    fprintf(file, "        MOD_VERSION \"%s\"\n", version);
    fprintf(file, "        SOURCES src/mod.c\n");
    fprintf(file, "        RESOURCES resources\n");
    fprintf(file, ")\n\n");
    fprintf(file, "matti_pack_mod(%s\n", symbol);
    fprintf(file, "        SOURCES .\n");
    fprintf(file, "        CMAKE CMakeLists.txt\n");
    fprintf(file, ")\n");
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_metadata(const char *path, const char *mod_id, const char *name,
                          const char *version, const char *author,
                          const char *description, const char *license,
                          const char *symbol)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "{\n  \"schema\": 1,\n  \"id\": \"");
    json_escape(file, mod_id);
    fprintf(file, "\",\n  \"name\": \"");
    json_escape(file, name);
    fprintf(file, "\",\n  \"version\": \"");
    json_escape(file, version);
    fprintf(file, "\",\n  \"author\": \"");
    json_escape(file, author);
    fprintf(file, "\",\n  \"description\": \"");
    json_escape(file, description);
    fprintf(file, "\",\n  \"license\": \"");
    json_escape(file, license);
    fprintf(file, "\",\n  \"entry\": \"%s_init\",\n", symbol);
    fprintf(file, "  \"game_versions\": [\"1.21.11\"],\n");
    fprintf(file, "  \"tags\": [\"relinked\"],\n  \"required\": false\n}\n");
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_mod_toml(const char *path, const char *mod_id, const char *name,
                          const char *version, const char *author,
                          const char *description, const char *license)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "modLoader=\"javafml\"\nloaderVersion=\"[1,)\"\nlicense=\"");
    toml_escape(file, license);
    fprintf(file, "\"\n\n[[mods]]\nmodId=\"");
    toml_escape(file, mod_id);
    fprintf(file, "\"\nversion=\"");
    toml_escape(file, version);
    fprintf(file, "\"\ndisplayName=\"");
    toml_escape(file, name);
    fprintf(file, "\"\ndescription=\"");
    toml_escape(file, description);
    fprintf(file, "\"\n");
    if (author != NULL && author[0] != '\0')
    {
        fprintf(file, "authors=\"");
        toml_escape(file, author);
        fprintf(file, "\"\n");
    }
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_readme(const char *path, const char *jar, const char *mod_id,
                        const char *name, const char *version,
                        size_t classes, size_t methods)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "# %s (relinked)\n\n", name);
    fprintf(file, "Generated from `%s` by `relink`.\n\n", jar);
    fprintf(file, "- mod id: `%s`\n- version: `%s`\n", mod_id, version);
    fprintf(file, "- Java classes: %zu\n- Java methods exported: %zu\n\n", classes, methods);
    fprintf(file, "## Build\n\n");
    fprintf(file, "```bash\ncmake -S . -B build -DMATTICRAFT_DIR=/path/to/LibMatti\n");
    fprintf(file, "cmake --build build\n```\n\n");
    fprintf(file, "The MDK `cmake/MattiMod.cmake` and `cmake/MattiPack.cmake` are part\n");
    fprintf(file, "of this folder. The packaged `.matti` file lands in `build/`.\n\n");
    fprintf(file, "## What was translated\n\n");
    fprintf(file, "All classes in the JAR are emitted into one `src/mod.c` with a\n");
    fprintf(file, "readable `<modid>_<Class>_<Method>` symbol; `relink.map.tsv` keeps\n");
    fprintf(file, "the original Java class, method and descriptor. Constructors become `_New`.\n");
    fprintf(file, "Methods whose class file contains logger calls keep those calls as real C\n");
    fprintf(file, "code. Every other method is a proportional stub that logs its Java symbol\n");
    fprintf(file, "through `LIBMATTI_NotImplementedException` and aborts unless a handler is\n");
    fprintf(file, "installed. Resources (assets, lang files, metadata) were copied unchanged.\n");
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_map(const char *path, const Program *program)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
        return fail("cannot write %s: %s", path, strerror(errno));
    fprintf(file, "# java_class\tjava_method\tdescriptor\tc_function\n");
    for (size_t i = 0; i < program->class_count; i++)
    {
        const Class *klass = &program->classes[i];
        for (size_t j = 0; j < klass->method_count; j++)
        {
            const Method *method = &klass->methods[j];
            fprintf(file, "%s\t%s\t%s\t%s\n", klass->internal, method->name,
                    method->descriptor, method->c_name);
        }
    }
    if (ferror(file) || fclose(file) != 0)
        return fail("cannot write %s", path);
    return 0;
}

static int write_resources(const char *directory, const Jar *jar)
{
    for (size_t i = 0; i < jar->resource_count; i++)
    {
        if (!safe_entry_name(jar->resources[i].name))
            continue;
        char *path = path_join(directory, jar->resources[i].name);
        int status = write_file(path, jar->resources[i].data, jar->resources[i].size);
        free(path);
        if (status != 0)
            return -1;
    }
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Entry point                                                                */
/* ------------------------------------------------------------------------- */

int LIBMATTI_Relink_Jar(const char *jar_path, const char *output_dir,
                        LIBMATTI_RelinkStats *stats)
{
    g_error[0] = '\0';
    if (stats != NULL)
        memset(stats, 0, sizeof(*stats));
    if (jar_path == NULL || output_dir == NULL)
        return fail("jar and output folder are required");
    if (access(jar_path, R_OK) != 0)
        return fail("cannot read %s: %s", jar_path, strerror(errno));

    Jar jar;
    if (scan_zip(jar_path, &jar) != 0)
        return -1;

    char *stem = jar_stem(jar_path);
    char *mod_id_raw = toml_value(jar.metadata, "modId");
    char *display_raw = toml_value(jar.metadata, "displayName");
    char *version_raw = toml_value(jar.metadata, "version");
    char *license_raw = toml_value(jar.metadata, "license");
    char *author_raw = toml_value(jar.metadata, "authors");
    char *description_raw = toml_value(jar.metadata, "description");
    if (mod_id_raw == NULL)
        mod_id_raw = manifest_value(jar.manifest, "Automatic-Module-Name");
    if (version_raw == NULL)
        version_raw = manifest_value(jar.manifest, "Implementation-Version");
    if (display_raw == NULL)
        display_raw = manifest_value(jar.manifest, "Implementation-Title");

    char *mod_id = sanitize_mod_id(mod_id_raw != NULL ? mod_id_raw : stem);
    char *symbol = c_symbol(mod_id);
    char *mod_name = xstrdup(display_raw != NULL && display_raw[0] != '\0' ? display_raw : stem);
    char *version = xstrdup(version_raw != NULL && version_raw[0] != '\0' ? version_raw : "1.0.0");
    char *license = xstrdup(license_raw != NULL && license_raw[0] != '\0' ? license_raw : "MIT");
    char *author = xstrdup(author_raw != NULL && author_raw[0] != '\0' ? author_raw : "Relinked");
    char *description = xstrdup(description_raw != NULL && description_raw[0] != '\0'
                                    ? description_raw
                                    : "Relinked from a Java mod by relink.");

    Program program;
    memset(&program, 0, sizeof(program));
    program.symbol = xstrdup(symbol);
    for (size_t i = 0; i < jar.class_count; i++)
    {
        if (parse_class(&program, jar.classes[i].data, jar.classes[i].size) != 0)
        {
            free_jar(&jar);
            return -1;
        }
    }
    qsort(program.classes, program.class_count, sizeof(*program.classes), class_compare);
    assign_class_prefixes(&program);
    for (size_t i = 0; i < program.class_count; i++)
        assign_names(&program.classes[i]);
    size_t method_count = program_method_count(&program);

    if (seed_mdk(output_dir) != 0)
    {
        free_jar(&jar);
        return -1;
    }
    char *template_dir = path_join(output_dir, "template-mod");
    remove_tree(template_dir);
    free(template_dir);

    char *mod_dir = path_join(output_dir, mod_id);
    char *src_dir = path_join(mod_dir, "src");
    char *resources_dir = path_join(mod_dir, "resources");
    if (ensure_dir(src_dir) != 0 || ensure_dir(resources_dir) != 0)
    {
        free(mod_dir);
        free(src_dir);
        free(resources_dir);
        free_jar(&jar);
        return -1;
    }

    int status = 0;
    if (write_resources(resources_dir, &jar) != 0)
        status = -1;

    char *header = path_join(src_dir, "mod.h");
    char *source = path_join(src_dir, "mod.c");
    char *cmake = path_join(mod_dir, "CMakeLists.txt");
    char *metadata = path_join(mod_dir, "metadata.matti");
    char *readme = path_join(mod_dir, "README.md");
    char *map = path_join(mod_dir, "relink.map.tsv");
    char *resource_meta_dir = path_join(resources_dir, "META-INF");
    char *mod_toml = path_join(resource_meta_dir, "mattiforge.mods.toml");

    if (status == 0)
        status = write_header(header, &program, symbol);
    if (status == 0)
        status = write_source(source, &program, symbol, mod_id, method_count);
    if (status == 0)
        status = write_cmake(cmake, symbol, mod_id, version);
    if (status == 0)
        status = write_metadata(metadata, mod_id, mod_name, version, author, description,
                                license, symbol);
    if (status == 0)
        status = write_readme(readme, jar_path, mod_id, mod_name, version,
                              program.class_count, method_count);
    if (status == 0)
        status = write_map(map, &program);
    if (status == 0)
        status = ensure_dir(resource_meta_dir);
    if (status == 0)
        status = write_mod_toml(mod_toml, mod_id, mod_name, version, author,
                                description, license);

    if (status == 0 && stats != NULL)
    {
        stats->classes = program.class_count;
        stats->methods = method_count;
        stats->resources = jar.resource_count;
        snprintf(stats->mod_id, sizeof(stats->mod_id), "%s", mod_id);
        snprintf(stats->mod_name, sizeof(stats->mod_name), "%s", mod_name);
        snprintf(stats->mod_version, sizeof(stats->mod_version), "%s", version);
    }

    free(header);
    free(source);
    free(cmake);
    free(metadata);
    free(readme);
    free(map);
    free(resource_meta_dir);
    free(mod_toml);
    free(mod_dir);
    free(src_dir);
    free(resources_dir);
    free(stem);
    free(mod_id_raw);
    free(display_raw);
    free(version_raw);
    free(license_raw);
    free(author_raw);
    free(description_raw);
    free(mod_id);
    free(symbol);
    free(mod_name);
    free(version);
    free(license);
    free(author);
    free(description);
    free_jar(&jar);
    return status;
}
