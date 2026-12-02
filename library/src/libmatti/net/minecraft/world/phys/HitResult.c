#include "libmatti/net/minecraft/world/phys/HitResult.h"

#include "libmatti/net/minecraft/world/entity/Entity.h"

void LIBMATTI_MC_HitResult_Init(LIBMATTI_MC_HitResult *hit, LIBMATTI_MC_HitResult_Type type,
                                const LIBMATTI_MC_Vec3 *location)
{
    if (hit == NULL)
        return;
    hit->type = type;
    if (location != NULL)
        hit->location = *location;
    else
        hit->location = (LIBMATTI_MC_Vec3) {0.0, 0.0, 0.0};
}

LIBMATTI_MC_HitResult_Type LIBMATTI_MC_HitResult_GetType(const LIBMATTI_MC_HitResult *hit)
{
    return hit != NULL ? hit->type : LIBMATTI_MC_HitResult_MISS;
}

LIBMATTI_MC_Vec3 LIBMATTI_MC_HitResult_GetLocation(const LIBMATTI_MC_HitResult *hit)
{
    return hit != NULL ? hit->location : (LIBMATTI_MC_Vec3) {0.0, 0.0, 0.0};
}

// Java: public double distanceTo(Entity) - the Java method returns the squared
// distance, the name is kept so call sites read the same
double LIBMATTI_MC_HitResult_DistanceTo(const LIBMATTI_MC_HitResult *hit,
                                        const struct LIBMATTI_MC_Entity *entity)
{
    if (hit == NULL || entity == NULL)
        return 0.0;
    double dx = hit->location.x - entity->x;
    double dy = hit->location.y - entity->y;
    double dz = hit->location.z - entity->z;
    return dx * dx + dy * dy + dz * dz;
}
