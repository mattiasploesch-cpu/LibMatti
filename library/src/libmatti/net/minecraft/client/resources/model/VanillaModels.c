#include "libmatti/net/minecraft/client/resources/model/VanillaModels.h"

#include <string.h>

// Java: assets/minecraft/models/block/cube_all.json
const char *const LIBMATTI_MC_VanillaModels_CUBE_ALL =
    "{\n"
    "    \"parent\": \"block/block\",\n"
    "    \"render_type\": \"minecraft:solid\",\n"
    "    \"textures\": {\n"
    "        \"all\": \"#missing\",\n"
    "        \"particle\": \"#all\"\n"
    "    },\n"
    "    \"elements\": [\n"
    "        {   \"from\": [ 0, 0, 0 ],\n"
    "            \"to\": [ 16, 16, 16 ],\n"
    "            \"faces\": {\n"
    "                \"down\":  { \"texture\": \"#all\", \"cullface\": \"down\" },\n"
    "                \"up\":    { \"texture\": \"#all\", \"cullface\": \"up\" },\n"
    "                \"north\": { \"texture\": \"#all\", \"cullface\": \"north\" },\n"
    "                \"south\": { \"texture\": \"#all\", \"cullface\": \"south\" },\n"
    "                \"west\":  { \"texture\": \"#all\", \"cullface\": \"west\" },\n"
    "                \"east\":  { \"texture\": \"#all\", \"cullface\": \"east\" }\n"
    "            }\n"
    "        }\n"
    "    ]\n"
    "}\n";

// Java: assets/minecraft/models/block/cube.json
const char *const LIBMATTI_MC_VanillaModels_CUBE =
    "{\n"
    "    \"parent\": \"block/block\",\n"
    "    \"render_type\": \"minecraft:solid\",\n"
    "    \"textures\": {\n"
    "        \"particle\": \"#north\",\n"
    "        \"north\": \"#north\",\n"
    "        \"south\": \"#south\",\n"
    "        \"east\": \"#east\",\n"
    "        \"west\": \"#west\",\n"
    "        \"up\": \"#up\",\n"
    "        \"down\": \"#down\"\n"
    "    },\n"
    "    \"elements\": [\n"
    "        {   \"from\": [ 0, 0, 0 ],\n"
    "            \"to\": [ 16, 16, 16 ],\n"
    "            \"faces\": {\n"
    "                \"down\":  { \"texture\": \"#down\", \"cullface\": \"down\" },\n"
    "                \"up\":    { \"texture\": \"#up\", \"cullface\": \"up\" },\n"
    "                \"north\": { \"texture\": \"#north\", \"cullface\": \"north\" },\n"
    "                \"south\": { \"texture\": \"#south\", \"cullface\": \"south\" },\n"
    "                \"west\":  { \"texture\": \"#west\", \"cullface\": \"west\" },\n"
    "                \"east\":  { \"texture\": \"#east\", \"cullface\": \"east\" }\n"
    "            }\n"
    "        }\n"
    "    ]\n"
    "}\n";

// Java: assets/minecraft/models/block/cube_bottom_top.json - the top/bottom
// and side slots the grass block uses.
const char *const LIBMATTI_MC_VanillaModels_CUBE_BOTTOM_TOP =
    "{\n"
    "    \"parent\": \"block/block\",\n"
    "    \"textures\": {\n"
    "        \"particle\": \"#side\",\n"
    "        \"bottom\": \"#bottom\",\n"
    "        \"top\": \"#top\",\n"
    "        \"side\": \"#side\"\n"
    "    },\n"
    "    \"elements\": [\n"
    "        {   \"from\": [ 0, 0, 0 ],\n"
    "            \"to\": [ 16, 16, 16 ],\n"
    "            \"faces\": {\n"
    "                \"down\":  { \"texture\": \"#bottom\", \"cullface\": \"down\" },\n"
    "                \"up\":    { \"texture\": \"#top\", \"cullface\": \"up\" },\n"
    "                \"north\": { \"texture\": \"#side\", \"cullface\": \"north\" },\n"
    "                \"south\": { \"texture\": \"#side\", \"cullface\": \"south\" },\n"
    "                \"west\":  { \"texture\": \"#side\", \"cullface\": \"west\" },\n"
    "                \"east\":  { \"texture\": \"#side\", \"cullface\": \"east\" }\n"
    "            }\n"
    "        }\n"
    "    ]\n"
    "}\n";

// Java: assets/minecraft/models/block/cube_column.json - logs and pillars.
const char *const LIBMATTI_MC_VanillaModels_CUBE_COLUMN =
    "{\n"
    "    \"parent\": \"block/block\",\n"
    "    \"textures\": {\n"
    "        \"particle\": \"#side\",\n"
    "        \"end\": \"#end\",\n"
    "        \"side\": \"#side\"\n"
    "    },\n"
    "    \"elements\": [\n"
    "        {   \"from\": [ 0, 0, 0 ],\n"
    "            \"to\": [ 16, 16, 16 ],\n"
    "            \"faces\": {\n"
    "                \"down\":  { \"texture\": \"#end\", \"cullface\": \"down\" },\n"
    "                \"up\":    { \"texture\": \"#end\", \"cullface\": \"up\" },\n"
    "                \"north\": { \"texture\": \"#side\", \"cullface\": \"north\" },\n"
    "                \"south\": { \"texture\": \"#side\", \"cullface\": \"south\" },\n"
    "                \"west\":  { \"texture\": \"#side\", \"cullface\": \"west\" },\n"
    "                \"east\":  { \"texture\": \"#side\", \"cullface\": \"east\" }\n"
    "            }\n"
    "        }\n"
    "    ]\n"
    "}\n";

#define CUBE_ALL_MODEL(asset)                                                                          \
    "{\n"                                                                                              \
    "    \"parent\": \"block/cube_all\",\n"                                                            \
    "    \"textures\": {\n"                                                                            \
    "        \"all\": \"block/" asset "\"\n"                                                           \
    "    }\n"                                                                                          \
    "}\n"

const char *const LIBMATTI_MC_VanillaModels_STONE = CUBE_ALL_MODEL("stone");
const char *const LIBMATTI_MC_VanillaModels_DIRT = CUBE_ALL_MODEL("dirt");
const char *const LIBMATTI_MC_VanillaModels_GRASS_BLOCK =
    "{\n"
    "    \"parent\": \"block/cube_bottom_top\",\n"
    "    \"textures\": {\n"
    "        \"top\": \"block/grass_block_top\",\n"
    "        \"bottom\": \"block/dirt\",\n"
    "        \"side\": \"block/grass_block_side\"\n"
    "    }\n"
    "}\n";
const char *const LIBMATTI_MC_VanillaModels_SAND = CUBE_ALL_MODEL("sand");
const char *const LIBMATTI_MC_VanillaModels_WATER = CUBE_ALL_MODEL("water");
const char *const LIBMATTI_MC_VanillaModels_OAK_LOG =
    "{\n"
    "    \"parent\": \"block/cube_column\",\n"
    "    \"textures\": {\n"
    "        \"end\": \"block/oak_log_top\",\n"
    "        \"side\": \"block/oak_log\"\n"
    "    }\n"
    "}\n";
const char *const LIBMATTI_MC_VanillaModels_OAK_LEAVES = CUBE_ALL_MODEL("oak_leaves");
const char *const LIBMATTI_MC_VanillaModels_BEDROCK = CUBE_ALL_MODEL("bedrock");

const char *const LIBMATTI_MC_VanillaModels_STONE_ID = "minecraft:block/stone";
const char *const LIBMATTI_MC_VanillaModels_DIRT_ID = "minecraft:block/dirt";
const char *const LIBMATTI_MC_VanillaModels_GRASS_BLOCK_ID = "minecraft:block/grass_block";
const char *const LIBMATTI_MC_VanillaModels_SAND_ID = "minecraft:block/sand";
const char *const LIBMATTI_MC_VanillaModels_WATER_ID = "minecraft:block/water";
const char *const LIBMATTI_MC_VanillaModels_OAK_LOG_ID = "minecraft:block/oak_log";
const char *const LIBMATTI_MC_VanillaModels_OAK_LEAVES_ID = "minecraft:block/oak_leaves";
const char *const LIBMATTI_MC_VanillaModels_BEDROCK_ID = "minecraft:block/bedrock";

static int model_id_is(const char *modelId, const char *path)
{
    if (modelId == NULL)
        return 0;
    if (strncmp(modelId, "minecraft:", 10) == 0)
        modelId += 10;
    if (strncmp(modelId, "block/", 6) == 0)
        modelId += 6;
    return strcmp(modelId, path) == 0;
}

const char *LIBMATTI_MC_VanillaModels_ModelById(const char *modelId)
{
    if (modelId == NULL)
        return NULL;
    if (strcmp(modelId, "minecraft:block/cube_all") == 0 || strcmp(modelId, "block/cube_all") == 0)
        return LIBMATTI_MC_VanillaModels_CUBE_ALL;
    if (strcmp(modelId, "minecraft:block/cube") == 0 || strcmp(modelId, "block/cube") == 0)
        return LIBMATTI_MC_VanillaModels_CUBE;
    if (strcmp(modelId, "minecraft:block/cube_bottom_top") == 0 || strcmp(modelId, "block/cube_bottom_top") == 0)
        return LIBMATTI_MC_VanillaModels_CUBE_BOTTOM_TOP;
    if (strcmp(modelId, "minecraft:block/cube_column") == 0 || strcmp(modelId, "block/cube_column") == 0)
        return LIBMATTI_MC_VanillaModels_CUBE_COLUMN;
    if (model_id_is(modelId, "stone")) return LIBMATTI_MC_VanillaModels_STONE;
    if (model_id_is(modelId, "dirt")) return LIBMATTI_MC_VanillaModels_DIRT;
    if (model_id_is(modelId, "grass_block")) return LIBMATTI_MC_VanillaModels_GRASS_BLOCK;
    if (model_id_is(modelId, "sand")) return LIBMATTI_MC_VanillaModels_SAND;
    if (model_id_is(modelId, "water")) return LIBMATTI_MC_VanillaModels_WATER;
    if (model_id_is(modelId, "oak_log")) return LIBMATTI_MC_VanillaModels_OAK_LOG;
    if (model_id_is(modelId, "oak_leaves")) return LIBMATTI_MC_VanillaModels_OAK_LEAVES;
    if (model_id_is(modelId, "bedrock")) return LIBMATTI_MC_VanillaModels_BEDROCK;
    return NULL;
}
