





#include "libmatti/net/minecraft/client/player/LocalPlayer.h"

#include "libmatti/net/minecraft/client/renderer/WorldRenderer.h"
#include "libmatti/net/minecraft/core/SectionPos.h"
#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/entity/VanillaEntities.h"
#include "libmatti/net/minecraft/world/level/Level.h"

#include <math.h>
#include <stdlib.h>

// Java: ClientInput public Input keyPresses = Input.EMPTY - the port resets the
// record through the EMPTY constructor
static void input_reset(LIBMATTI_MC_Input *input)
{
    *input = LIBMATTI_MC_Input_Empty();
}

// Java: KeyboardInput private static float calculateImpulse(boolean, boolean)
static float calculate_impulse(bool positive, bool negative)
{
    if (positive == negative)
        return 0.0f;
    return positive ? 1.0f : -1.0f;
}

// Java: public LocalPlayer(Minecraft, Level, ClientPacketListener, StatsCounter,
// ClientRecipeBook) - the session uuid rides the Player base
LIBMATTI_MC_LocalPlayer *LIBMATTI_MC_LocalPlayer_New(struct LIBMATTI_MC_Level *level, const char *name,
                                                     const LIBMATTI_JU_UUID *uuid)
{
    LIBMATTI_MC_LocalPlayer *localPlayer = calloc(1, sizeof(LIBMATTI_MC_LocalPlayer));
    if (localPlayer == NULL)
        return NULL;
// Java: super(client, level, connection, stats, recipeBook) - the Player
    // ctor tail runs over the embedded struct (abilities/food defaults, the
    // base entity init)
    LIBMATTI_MC_Player_Init(&localPlayer->player, level, name);
    if (uuid != NULL)
        LIBMATTI_MC_Entity_SetUUID(&localPlayer->player.base.base, *uuid);
// Java: this.keyPresses = Input.EMPTY (the ClientInput field initializer)
    input_reset(&localPlayer->keyPresses);
    localPlayer->moveVector = LIBMATTI_MC_Vec2_Zero();
    return localPlayer;
}

// Java: the destroy path. The Player base is a value member of this struct, so
// Player_Free (which frees the pointer it is given) must not be used here: it
// would free the interior pointer. Release the same state and then the
// LocalPlayer allocation itself.
void LIBMATTI_MC_LocalPlayer_Free(LIBMATTI_MC_LocalPlayer *localPlayer)
{
    if (localPlayer == NULL)
        return;
    LIBMATTI_MC_Entity_Free(&localPlayer->player.base.base);
    free(localPlayer->player.name);
    localPlayer->player.name = NULL;
    free(localPlayer);
}

// Java: KeyboardInput public void tick() - 1:1
void LIBMATTI_MC_LocalPlayer_TickInput(LIBMATTI_MC_LocalPlayer *localPlayer)
{
    if (localPlayer == NULL)
        return;
// Java: this.keyPresses = new Input(options.keyUp.isDown(), keyDown, keyLeft,
    //       keyRight, keyJump, keyShift, keySprint)
    localPlayer->keyPresses.forward = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Forward());
    localPlayer->keyPresses.backward = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Back());
    localPlayer->keyPresses.left = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Left());
    localPlayer->keyPresses.right = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Right());
    localPlayer->keyPresses.jump = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Jump());
    localPlayer->keyPresses.shift = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Shift());
    localPlayer->keyPresses.sprint = LIBMATTI_MC_KeyMapping_IsDown(LIBMATTI_MC_KeyMapping_Sprint());

// Java: float f = calculateImpulse(keyPresses.forward(), keyPresses.backward())
    float f = calculate_impulse(localPlayer->keyPresses.forward, localPlayer->keyPresses.backward);
// Java: float f1 = calculateImpulse(keyPresses.left(), keyPresses.right())
    float f1 = calculate_impulse(localPlayer->keyPresses.left, localPlayer->keyPresses.right);
// Java: this.moveVector = new Vec2(f1, f).normalized()
    localPlayer->moveVector = LIBMATTI_MC_Vec2_Normalized(LIBMATTI_MC_Vec2_Of(f1, f));
}

// Java: ClientInput public Vec2 getMoveVector()
LIBMATTI_MC_Vec2 LIBMATTI_MC_LocalPlayer_GetMoveVector(const LIBMATTI_MC_LocalPlayer *localPlayer)
{
    return localPlayer != NULL ? localPlayer->moveVector : LIBMATTI_MC_Vec2_Zero();
}

// Java: ClientInput public Input keyPresses (the field read)
const LIBMATTI_MC_Input *LIBMATTI_MC_LocalPlayer_GetKeyPresses(const LIBMATTI_MC_LocalPlayer *localPlayer)
{
    return localPlayer != NULL ? &localPlayer->keyPresses : NULL;
}

// Java: ClientInput public boolean hasForwardImpulse() - moveVector.y > 1.0E-5F
bool LIBMATTI_MC_LocalPlayer_HasForwardImpulse(const LIBMATTI_MC_LocalPlayer *localPlayer)
{
    return localPlayer != NULL && localPlayer->moveVector.y > 1.0e-5f;
}

// Java: LocalPlayer.tick() - the movement-agnostic tail the skeleton drives:
// the entity base tick (the rotation anchors ride it)
void LIBMATTI_MC_LocalPlayer_Tick(LIBMATTI_MC_LocalPlayer *localPlayer)
{
    if (localPlayer == NULL)
        return;
    LIBMATTI_MC_Entity_Tick(&localPlayer->player.base.base);
}

// Java: LocalPlayer.aiStep -> LivingEntity.travel - the walk/jump/gravity tick.
// Java: Player.getSpeed() = 0.1, sprinting 0.13, sneaking 0.03 (the sneak
// multiplier wins, sprinting while sneaking is not a thing).
void LIBMATTI_MC_LocalPlayer_Travel(LIBMATTI_MC_LocalPlayer *localPlayer,
                                    const LIBMATTI_MC_Input *presses, float blockFriction,
                                    struct LIBMATTI_MC_WorldRenderer *worldRenderer)
{
    if (localPlayer == NULL || presses == NULL)
        return;
    LIBMATTI_MC_Entity *entity = &localPlayer->player.base.base;
    LIBMATTI_MC_Vec2 move = localPlayer->moveVector;

    float yawRad = entity->yRot * ((float) M_PI / 180.0f);
    // forward = (-sin yaw, cos yaw) like the camera basis; the strafe rides the
    // LEFT vector (Java: getInputVector rotates xxa = +1 into the left)
    float fwdX = -(float) sin(yawRad), fwdZ = (float) cos(yawRad);
    float rightX = -(float) cos(yawRad), rightZ = -(float) sin(yawRad);
    float speed = 0.1f * (float) LIBMATTI_MC_Mth_Length(move.x, move.y);
    if (presses->shift)
        speed *= 0.3f;
    else if (presses->sprint)
        speed *= 1.3f;

    int onGround = LIBMATTI_MC_Entity_OnGround(entity);
    // Java: LivingEntity.travel - the friction is the block under the feet
    // (0.6 default, 0.98 ice) * the entity inertia 0.91. The acceleration
    // factor is 0.16277136/friction^3 on the ground and 0.02 in the air.
    if (blockFriction <= 0.0f)
        blockFriction = 0.6f;
    float friction = onGround ? blockFriction * 0.91f : 0.91f;
    float speedFactor = onGround ? 0.16277136f / (friction * friction * friction) : 0.02f;
    float accelX = (fwdX * move.y - rightX * move.x) * speed * speedFactor;
    float accelZ = (fwdZ * move.y - rightZ * move.x) * speed * speedFactor;

    float nextX = entity->dx * friction + accelX;
    float nextZ = entity->dz * friction + accelZ;

    // Java: the jump impulse replaces the vertical delta before the move, so the
    // first tick covers the full 0.42; the drag applies afterwards.
    float motionY = entity->dy;
    if (presses->jump && onGround)
        motionY = 0.42f;

    // Do not step into a chunk that is not resident yet: unloaded chunks read as
    // air, and that used to let the player fall through the streaming edge.
    if (worldRenderer != NULL && entity->level != NULL)
    {
        int nextChunkX =
            LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->x + (double) nextX));
        int nextChunkZ =
            LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->z + (double) nextZ));
        if (!LIBMATTI_MC_Level_HasChunk(entity->level, nextChunkX, nextChunkZ))
        {
            LIBMATTI_MC_WorldRenderer_EnsureChunk(worldRenderer, nextChunkX, nextChunkZ);
            if (!LIBMATTI_MC_Level_HasChunk(entity->level, nextChunkX, nextChunkZ))
            {
                nextX = 0.0f;
                nextZ = 0.0f;
            }
        }
    }

    LIBMATTI_MC_Vec3 next = {nextX, motionY, nextZ};
    LIBMATTI_MC_Entity_SetDeltaMovement(entity, &next);

    // Java: this.move(MoverType.SELF, this.getDeltaMovement()) - the collide
    // path clips the motion against the level's block shapes.
    double walkStartY = entity->y;
    LIBMATTI_MC_Entity_Move(entity, LIBMATTI_MC_MoverType_SELF, &next);

    // Java: LivingEntity.travel tail - gravity applies every tick, also while
    // on the ground. The clipped move leaves the feet on the surface and the
    // delta at (0.42 - 0.08) * 0.98 after a jump, -0.0784 while resting.
    entity->dy = (motionY - 0.08f) * 0.98f;

    // Java: Entity.checkFallDamage bookkeeping
    if (LIBMATTI_MC_Entity_OnGround(entity))
        entity->fallDistance = 0.0f;
    else if (entity->y < walkStartY)
        entity->fallDistance += (float) (walkStartY - entity->y);
}
