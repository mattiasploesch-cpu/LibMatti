#include "libmatti/net/minecraft/data/PackOutput.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *join_path(const char *left, const char *right)
{
    if (left == NULL || *left == '\0') return strdup(right != NULL ? right : "");
    if (right == NULL || *right == '\0') return strdup(left);

    size_t leftLength = strlen(left);
    int slash = left[leftLength - 1] != '/';
    size_t size = leftLength + (size_t) slash + strlen(right) + 1;
    char *result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result, size, "%s%s%s", left, slash ? "/" : "", right);
    return result;
}

static const char *target_directory(LIBMATTI_MC_PackOutput_Target target)
{
    // Java: DATA_PACK("data"), RESOURCE_PACK("assets")
    return target == LIBMATTI_MC_PackOutput_Target_RESOURCE_PACK ? "assets" : "data";
}

// Java: public PackOutput(Path outputFolder)
LIBMATTI_MC_PackOutput *LIBMATTI_MC_PackOutput_New(const char *outputFolder)
{
    LIBMATTI_MC_PackOutput *output = calloc(1, sizeof(*output));
    if (output == NULL) return NULL;

    output->outputFolder = strdup(outputFolder != NULL ? outputFolder : ".");
    return output;
}

void LIBMATTI_MC_PackOutput_Free(LIBMATTI_MC_PackOutput *output)
{
    if (output == NULL) return;
    free(output->outputFolder);
    free(output);
}

// Java: public Path getOutputFolder()
const char *LIBMATTI_MC_PackOutput_GetOutputFolder(const LIBMATTI_MC_PackOutput *output)
{
    return output != NULL ? output->outputFolder : NULL;
}

// Java: public Path getOutputFolder(Target target)
char *LIBMATTI_MC_PackOutput_GetOutputFolderTarget(const LIBMATTI_MC_PackOutput *output,
                                                   LIBMATTI_MC_PackOutput_Target target)
{
    if (output == NULL) return NULL;
    return join_path(output->outputFolder, target_directory(target));
}

// Java: public PathProvider createPathProvider(Target target, String prefix)
LIBMATTI_MC_PackOutput_PathProvider *LIBMATTI_MC_PackOutput_CreatePathProvider(
        const LIBMATTI_MC_PackOutput *output, LIBMATTI_MC_PackOutput_Target target,
        const char *prefix)
{
    if (output == NULL) return NULL;

    LIBMATTI_MC_PackOutput_PathProvider *provider = calloc(1, sizeof(*provider));
    if (provider == NULL) return NULL;

    provider->output = (LIBMATTI_MC_PackOutput *) output;
    provider->target = target;
    provider->prefix = prefix != NULL ? strdup(prefix) : strdup("");

    char *targetFolder = LIBMATTI_MC_PackOutput_GetOutputFolderTarget(output, target);
    provider->root = join_path(targetFolder, provider->prefix);
    free(targetFolder);

    return provider;
}

void LIBMATTI_MC_PackOutput_PathProvider_Free(LIBMATTI_MC_PackOutput_PathProvider *provider)
{
    if (provider == NULL) return;
    free(provider->prefix);
    free(provider->root);
    free(provider);
}

const char *LIBMATTI_MC_PackOutput_PathProvider_GetOutputFolder(
        const LIBMATTI_MC_PackOutput_PathProvider *provider)
{
    return provider != NULL ? provider->root : NULL;
}

static char *make_file_path(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                            const char *namespace_, const char *path, const char *extension)
{
    if (provider == NULL || path == NULL) return NULL;

    const char *namespace = namespace_ != NULL && *namespace_ != '\0' ? namespace_ : "minecraft";
    const char *extensionText = extension != NULL ? extension : "";
    int needsDot = extensionText[0] != '\0' && extensionText[0] != '.';

    char *namespaceFolder = join_path(provider->root, namespace);
    size_t size = strlen(namespaceFolder) + 1 + strlen(path) + (size_t) needsDot +
                  strlen(extensionText) + 1;
    char *result = malloc(size);
    if (result == NULL)
    {
        free(namespaceFolder);
        return NULL;
    }

    snprintf(result, size, "%s/%s%s%s", namespaceFolder, path,
             needsDot ? "." : "", extensionText);
    free(namespaceFolder);
    return result;
}

// Java: public Path file(Target target, ResourceLocation id, String extension)
char *LIBMATTI_MC_PackOutput_PathProvider_File(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                                               LIBMATTI_MC_PackOutput_Target target,
                                               const char *namespace_, const char *path,
                                               const char *extension)
{
    if (provider == NULL || provider->target != target) return NULL;
    return make_file_path(provider, namespace_, path, extension);
}

// Java: public Path file(Target target, ResourceLocation id, String extension)
char *LIBMATTI_MC_PackOutput_PathProvider_FileId(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                                                 LIBMATTI_MC_PackOutput_Target target,
                                                 const LIBMATTI_MC_Identifier *id,
                                                 const char *extension)
{
    if (id == NULL) return NULL;
    return LIBMATTI_MC_PackOutput_PathProvider_File(
            provider, target, LIBMATTI_MC_Identifier_GetNamespace(id),
            LIBMATTI_MC_Identifier_GetPath(id), extension);
}

// Java: public Path json(Target target, ResourceLocation id)
char *LIBMATTI_MC_PackOutput_PathProvider_Json(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                                               LIBMATTI_MC_PackOutput_Target target,
                                               const char *id)
{
    if (id == NULL) return NULL;

    const char *colon = strchr(id, ':');
    const char *namespace_ = colon != NULL ? id : "minecraft";
    const char *path = colon != NULL ? colon + 1 : id;
    size_t namespaceLength = colon != NULL ? (size_t) (colon - id) : strlen("minecraft");

    char *namespaceCopy = malloc(namespaceLength + 1);
    if (namespaceCopy == NULL) return NULL;
    memcpy(namespaceCopy, namespace_, namespaceLength);
    namespaceCopy[namespaceLength] = '\0';

    char *result = make_file_path(provider, namespaceCopy, path, ".json");
    free(namespaceCopy);
    return result;
}
