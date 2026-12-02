







#ifndef MATTICRAFT_NET_MINECRAFT_CLIENT_PLAYER_LOCALPLAYER_H
#define MATTICRAFT_NET_MINECRAFT_CLIENT_PLAYER_LOCALPLAYER_H

#include "libmatti/net/minecraft/client/KeyMapping.h"
#include "libmatti/net/minecraft/world/entity/VanillaEntities.h"
#include "libmatti/net/minecraft/world/entity/player/Input.h"
#include "libmatti/net/minecraft/world/phys/Vec2.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public class LocalPlayer extends AbstractClientPlayer -> Player
typedef struct LIBMATTI_MC_LocalPlayer
{


    LIBMATTI_MC_Player player;

// Java: ClientInput public Input keyPresses = Input.EMPTY
    LIBMATTI_MC_Input keyPresses;
// Java: ClientInput protected Vec2 moveVector = Vec2.ZERO
    LIBMATTI_MC_Vec2 moveVector;
} LIBMATTI_MC_LocalPlayer;

// Java: public LocalPlayer(Minecraft, Level, ClientPacketListener, StatsCounter,
// ClientRecipeBook) - the port takes the level + the session name/uuid
LIBMATTI_MC_LocalPlayer *LIBMATTI_MC_LocalPlayer_New(struct LIBMATTI_MC_Level *level, const char *name,
                                                     const LIBMATTI_JU_UUID *uuid);


void LIBMATTI_MC_LocalPlayer_Free(LIBMATTI_MC_LocalPlayer *localPlayer);

// Java: ClientInput.tick() -> KeyboardInput.tick() - the KeyMapping reads into
// keyPresses, the moveVector normalises (left/right, forward/back impulses)
void LIBMATTI_MC_LocalPlayer_TickInput(LIBMATTI_MC_LocalPlayer *localPlayer);

// Java: public Vec2 getMoveVector() / public Input keyPresses
LIBMATTI_MC_Vec2 LIBMATTI_MC_LocalPlayer_GetMoveVector(const LIBMATTI_MC_LocalPlayer *localPlayer);
const LIBMATTI_MC_Input *LIBMATTI_MC_LocalPlayer_GetKeyPresses(const LIBMATTI_MC_LocalPlayer *localPlayer);
// Java: public boolean hasForwardImpulse()
bool LIBMATTI_MC_LocalPlayer_HasForwardImpulse(const LIBMATTI_MC_LocalPlayer *localPlayer);

// Java: LocalPlayer.tick() - the client-side per-tick tail over the entity base
// (the position/rotation anchors; the physics lands with P5.3)
void LIBMATTI_MC_LocalPlayer_Tick(LIBMATTI_MC_LocalPlayer *localPlayer);

struct LIBMATTI_MC_WorldRenderer;

// Java: LocalPlayer.aiStep -> LivingEntity.travel - one movement tick: the input
// acceleration in the yaw plane, the jump impulse, gravity, the collide move
// against the block shapes and the fall-distance bookkeeping.
//
// Java applies gravity every tick, including while standing on the ground (the
// delta stays around -0.0784); zeroing it on the ground made onGround sticky,
// so the player kept "standing" after walking off a ledge. Moving the walk into
// this function keeps it callable from a harness instead of only from the
// client loop.
// `blockFriction` is the friction of the block below (0.6 default, 0.98 ice);
// `worldRenderer` may be NULL - when set, the destination chunk is generated
// before the step so the player never steps into an unloaded (air) chunk.
void LIBMATTI_MC_LocalPlayer_Travel(LIBMATTI_MC_LocalPlayer *localPlayer,
                                    const LIBMATTI_MC_Input *presses, float blockFriction,
                                    struct LIBMATTI_MC_WorldRenderer *worldRenderer);

#ifdef __cplusplus
}
#endif

#endif
