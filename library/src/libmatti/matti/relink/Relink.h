#ifndef LIBMATTI_RELINK_RELINK_H
#define LIBMATTI_RELINK_RELINK_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_RelinkStats
{
    size_t classes;
    size_t methods;
    size_t resources;
    char mod_id[128];
    char mod_name[256];
    char mod_version[64];
} LIBMATTI_RelinkStats;

/* Convert <jar_path> into a Matti MDK project in <output_dir>. The output
 * directory must be absent or empty; the MDK is cloned into it.  All JAR
 * classes are emitted into <modid>/src/mod.c; unimplemented methods throw
 * LIBMATTI_NotImplementedException there. */
int LIBMATTI_Relink_Jar(const char *jar_path, const char *output_dir,
                        LIBMATTI_RelinkStats *stats);

/* Last human-readable error from LIBMATTI_Relink_Jar. */
const char *LIBMATTI_Relink_LastError(void);

#ifdef __cplusplus
}
#endif

#endif
