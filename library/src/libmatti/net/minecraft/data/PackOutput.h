// Port of net.minecraft.data.PackOutput.
//
// Java:
//   public class PackOutput {
//       private final Path outputFolder;
//       public Path getOutputFolder();
//       public Path getOutputFolder(Target target);
//       public PathProvider createPathProvider(Target target, String prefix);
//       public enum Target { DATA_PACK("data"), RESOURCE_PACK("assets") }
//       public static class PathProvider {
//           public Path file(Target target, ResourceLocation id, String extension);
//           public Path json(Target target, ResourceLocation id);
//           public Path json(ResourceKey<?> key);
//       }
//   }
//
// The generated paths follow the Java layout exactly:
//   <root>/<data|assets>/<prefix>/<namespace>/<path>.<extension>

#ifndef MATTICRAFT_MC_DATA_PACKOUTPUT_H
#define MATTICRAFT_MC_DATA_PACKOUTPUT_H

#include "libmatti/net/minecraft/resources/Identifier.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public enum PackOutput.Target
typedef enum
{
    LIBMATTI_MC_PackOutput_Target_DATA_PACK = 0,
    LIBMATTI_MC_PackOutput_Target_RESOURCE_PACK = 1
} LIBMATTI_MC_PackOutput_Target;

typedef struct LIBMATTI_MC_PackOutput LIBMATTI_MC_PackOutput;
typedef struct LIBMATTI_MC_PackOutput_PathProvider LIBMATTI_MC_PackOutput_PathProvider;

// Java: public class PackOutput
struct LIBMATTI_MC_PackOutput
{
// Java: private final Path outputFolder
    char *outputFolder;
};

// Java: public static class PackOutput.PathProvider
struct LIBMATTI_MC_PackOutput_PathProvider
{
    LIBMATTI_MC_PackOutput *output;
    LIBMATTI_MC_PackOutput_Target target;
    char *prefix;
// <root>/<target>/<prefix>
    char *root;
};

// Java: public PackOutput(Path outputFolder)
LIBMATTI_MC_PackOutput *LIBMATTI_MC_PackOutput_New(const char *outputFolder);
void LIBMATTI_MC_PackOutput_Free(LIBMATTI_MC_PackOutput *output);

// Java: public Path getOutputFolder()
const char *LIBMATTI_MC_PackOutput_GetOutputFolder(const LIBMATTI_MC_PackOutput *output);
// Java: public Path getOutputFolder(Target target) - caller frees
char *LIBMATTI_MC_PackOutput_GetOutputFolderTarget(const LIBMATTI_MC_PackOutput *output,
                                                   LIBMATTI_MC_PackOutput_Target target);

// Java: public PathProvider createPathProvider(Target target, String prefix)
LIBMATTI_MC_PackOutput_PathProvider *LIBMATTI_MC_PackOutput_CreatePathProvider(
        const LIBMATTI_MC_PackOutput *output, LIBMATTI_MC_PackOutput_Target target,
        const char *prefix);
void LIBMATTI_MC_PackOutput_PathProvider_Free(LIBMATTI_MC_PackOutput_PathProvider *provider);

// Java: public PathProvider.file(Target target, ResourceLocation id, String extension)
// The C port takes the namespace and path separately so callers do not have to
// allocate an Identifier for every generated file. Caller frees the result.
char *LIBMATTI_MC_PackOutput_PathProvider_File(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                                               LIBMATTI_MC_PackOutput_Target target,
                                               const char *namespace_, const char *path,
                                               const char *extension);
// Java: public PathProvider.file(Target target, ResourceLocation id, String extension)
char *LIBMATTI_MC_PackOutput_PathProvider_FileId(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                                                 LIBMATTI_MC_PackOutput_Target target,
                                                 const LIBMATTI_MC_Identifier *id,
                                                 const char *extension);

// Java: public PathProvider.json(Target target, ResourceLocation id)
char *LIBMATTI_MC_PackOutput_PathProvider_Json(const LIBMATTI_MC_PackOutput_PathProvider *provider,
                                               LIBMATTI_MC_PackOutput_Target target,
                                               const char *id);

// Java: public Path getOutputFolder() on PathProvider
const char *LIBMATTI_MC_PackOutput_PathProvider_GetOutputFolder(
        const LIBMATTI_MC_PackOutput_PathProvider *provider);

#ifdef __cplusplus
}
#endif

#endif
