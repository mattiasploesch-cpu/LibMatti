#ifndef MATTICRAFT_NET_MINECRAFT_WORLD_PHYS_HITRESULT_H
#define MATTICRAFT_NET_MINECRAFT_WORLD_PHYS_HITRESULT_H

#include "libmatti/net/minecraft/world/phys/Vec3.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_Entity;

// Java: public static enum HitResult.Type
typedef enum
{
    LIBMATTI_MC_HitResult_MISS,
    LIBMATTI_MC_HitResult_BLOCK,
    LIBMATTI_MC_HitResult_ENTITY
} LIBMATTI_MC_HitResult_Type;

// Java: public abstract class HitResult
// The C port flattens the hierarchy into the struct itself: Java's
// getType() discriminant and the protected final location live here, the
// subclasses (BlockHitResult, EntityHitResult) embed this as their first
// member and the accessors take the base pointer.
typedef struct LIBMATTI_MC_HitResult
{
    // Java: public abstract HitResult.Type getType()
    LIBMATTI_MC_HitResult_Type type;
    // Java: protected final Vec3 location
    LIBMATTI_MC_Vec3 location;
} LIBMATTI_MC_HitResult;

// The subclass constructor tail: super(location) + the type discriminant
void LIBMATTI_MC_HitResult_Init(LIBMATTI_MC_HitResult *hit, LIBMATTI_MC_HitResult_Type type,
                                const LIBMATTI_MC_Vec3 *location);
// Java: public HitResult.Type getType()
LIBMATTI_MC_HitResult_Type LIBMATTI_MC_HitResult_GetType(const LIBMATTI_MC_HitResult *hit);
// Java: public Vec3 getLocation()
LIBMATTI_MC_Vec3 LIBMATTI_MC_HitResult_GetLocation(const LIBMATTI_MC_HitResult *hit);
// Java: public double distanceTo(Entity) - squared, as in Java
double LIBMATTI_MC_HitResult_DistanceTo(const LIBMATTI_MC_HitResult *hit,
                                        const struct LIBMATTI_MC_Entity *entity);

#ifdef __cplusplus
}
#endif

#endif
