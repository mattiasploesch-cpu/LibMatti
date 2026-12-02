#ifndef MATTICRAFT_MC_SERVER_BOOTSTRAP_VANILLAREGISTRIES_H
#define MATTICRAFT_MC_SERVER_BOOTSTRAP_VANILLAREGISTRIES_H

#ifdef __cplusplus
extern "C" {
#endif

// Java: the static register() calls of the vanilla registry content classes
// (BlockEntityType, DataComponents, CreativeModeTabs and the id-only registries).
// Runs after Blocks/Items/EntityTypes and before BuiltInRegistries.freeze().
void LIBMATTI_MC_VanillaRegistries_RegisterAll(void);

#ifdef __cplusplus
}
#endif

#endif
