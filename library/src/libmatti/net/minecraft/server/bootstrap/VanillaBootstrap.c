





#include "libmatti/net/minecraft/server/bootstrap/VanillaBootstrap.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBootstrap.h"

#include "libmatti/net/minecraft/world/entity/VanillaEntities.h"
#include "libmatti/net/minecraft/world/item/Items.h"
#include "libmatti/net/minecraft/world/level/block/Blocks.h"

// Java: the Blocks/Items/EntityType class initialisations (registerAll) the loaders run
void LIBMATTI_MC_VanillaBootstrap_RegisterVanillaContent(void)
{
    LIBMATTI_MC_Blocks_RegisterAll();
    LIBMATTI_MC_Items_RegisterAll();
    LIBMATTI_MC_VanillaEntities_RegisterAll();
}
