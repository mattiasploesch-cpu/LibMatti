#include "libmatti/net/minecraft/world/level/levelgen/NoiseSettings.h"

#include <stddef.h>

void LIBMATTI_MC_NoiseSettings_InitOverworld(LIBMATTI_MC_NoiseSettings *settings)
{
    if (settings == NULL)
        return;
    // Java: NoiseSettings.OVERWORLD = new NoiseSettings(-64, 384, 1, 2)
    settings->minY = -64;
    settings->height = 384;
    settings->sizeHorizontal = 1;
    settings->sizeVertical = 2;
}
