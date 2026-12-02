#include "libmatti/matti/relink/Relink.h"

#include <stdio.h>
#include <string.h>

static void usage(const char *argv0)
{
    fprintf(stderr,
            "usage: %s <mod.jar> <output-folder/>\n"
            "\n"
            "Clones matti-mdk into the output folder and writes the Java mod\n"
            "as a MattiForge C project with the same mod id, display name,\n"
            "version, resources and public/protected methods.\n"
            "\n"
            "Set MATTI_MDK_DIR to use a local MDK checkout instead of cloning.\n",
            argv0);
}

int main(int argc, char **argv)
{
    if (argc != 3 || strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)
    {
        usage(argv[0]);
        return argc == 3 ? 0 : 2;
    }

    LIBMATTI_RelinkStats stats;
    memset(&stats, 0, sizeof(stats));

    printf("relink: %s -> %s\n", argv[1], argv[2]);
    fflush(stdout);

    if (LIBMATTI_Relink_Jar(argv[1], argv[2], &stats) != 0)
    {
        fprintf(stderr, "relink: %s\n", LIBMATTI_Relink_LastError());
        return 1;
    }

    printf("relink: mod id      %s\n", stats.mod_id);
    printf("relink: mod name    %s\n", stats.mod_name);
    printf("relink: version     %s\n", stats.mod_version);
    printf("relink: classes     %zu\n", stats.classes);
    printf("relink: methods     %zu\n", stats.methods);
    printf("relink: resources   %zu\n", stats.resources);
    printf("relink: done        %s\n", argv[2]);
    return 0;
}
