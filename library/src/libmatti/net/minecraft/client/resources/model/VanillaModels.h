#ifndef MATTICRAFT_MC_CLIENT_RESOURCES_MODEL_VANILLAMODELS_H
#define MATTICRAFT_MC_CLIENT_RESOURCES_MODEL_VANILLAMODELS_H

#ifdef __cplusplus
extern "C" {
#endif

// Java: assets/minecraft/models/block/cube_all.json - the "all"-textured cube.
extern const char *const LIBMATTI_MC_VanillaModels_CUBE_ALL;
// Java: assets/minecraft/models/block/cube.json - the per-face cube.
extern const char *const LIBMATTI_MC_VanillaModels_CUBE;
// Java: the top/bottom + side templates for grass and columns/logs.
extern const char *const LIBMATTI_MC_VanillaModels_CUBE_BOTTOM_TOP;
extern const char *const LIBMATTI_MC_VanillaModels_CUBE_COLUMN;

// Java: the terrain block models (parent: cube_all)
extern const char *const LIBMATTI_MC_VanillaModels_STONE;
extern const char *const LIBMATTI_MC_VanillaModels_DIRT;
extern const char *const LIBMATTI_MC_VanillaModels_GRASS_BLOCK;
extern const char *const LIBMATTI_MC_VanillaModels_SAND;
extern const char *const LIBMATTI_MC_VanillaModels_WATER;
extern const char *const LIBMATTI_MC_VanillaModels_OAK_LOG;
extern const char *const LIBMATTI_MC_VanillaModels_OAK_LEAVES;
extern const char *const LIBMATTI_MC_VanillaModels_BEDROCK;

// Java: ModelBakery's model resource ids ("minecraft:block/stone").
extern const char *const LIBMATTI_MC_VanillaModels_STONE_ID;
extern const char *const LIBMATTI_MC_VanillaModels_DIRT_ID;
extern const char *const LIBMATTI_MC_VanillaModels_GRASS_BLOCK_ID;
extern const char *const LIBMATTI_MC_VanillaModels_SAND_ID;
extern const char *const LIBMATTI_MC_VanillaModels_WATER_ID;
extern const char *const LIBMATTI_MC_VanillaModels_OAK_LOG_ID;
extern const char *const LIBMATTI_MC_VanillaModels_OAK_LEAVES_ID;
extern const char *const LIBMATTI_MC_VanillaModels_BEDROCK_ID;

// Java: ModelDiscovery's parent resolution - the embedded parent models by id
// ("minecraft:block/cube_all" etc.), NULL when unknown.
const char *LIBMATTI_MC_VanillaModels_ModelById(const char *modelId);

#ifdef __cplusplus
}
#endif

#endif
