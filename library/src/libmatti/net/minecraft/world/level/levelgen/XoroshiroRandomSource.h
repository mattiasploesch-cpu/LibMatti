// Port of net.minecraft.world.level.levelgen.XoroshiroRandomSource,
// Xoroshiro128PlusPlus and PositionalRandomFactory.
//
// Java: XoroshiroRandomSource is the worldgen RandomSource (Xoroshiro128++),
// and XoroshiroPositionalRandomFactory derives per-position streams from
// Mth.getSeed(x, y, z) and MD5 hashes of registry identifiers.  The port also
// exposes RandomSupport.upgradeSeedTo128bit / seedFromHashOf, which the
// NoiseRouter and Aquifer need for seed-exact streams.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_XOROSHIRO_RANDOM_SOURCE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_XOROSHIRO_RANDOM_SOURCE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: RandomSupport.Seed128bit
typedef struct LIBMATTI_MC_Seed128bit {
    uint64_t seedLo;
    uint64_t seedHi;
} LIBMATTI_MC_Seed128bit;

// Java: RandomSupport.mixStafford13(long)
uint64_t LIBMATTI_MC_RandomSupport_MixStafford13(uint64_t value);

// Java: RandomSupport.upgradeSeedTo128bit(long)
LIBMATTI_MC_Seed128bit LIBMATTI_MC_RandomSupport_UpgradeSeedTo128bit(uint64_t seed);

// Java: RandomSupport.seedFromHashOf(String) - MD5 of the UTF-8 bytes, the two
// halves read as big-endian longs.
LIBMATTI_MC_Seed128bit LIBMATTI_MC_RandomSupport_SeedFromHashOf(const char *value);

// Java: Xoroshiro128PlusPlus
typedef struct LIBMATTI_MC_Xoroshiro128PlusPlus {
    uint64_t seedLo;
    uint64_t seedHi;
} LIBMATTI_MC_Xoroshiro128PlusPlus;

void LIBMATTI_MC_Xoroshiro128PlusPlus_Init(LIBMATTI_MC_Xoroshiro128PlusPlus *self,
                                           uint64_t seedLo, uint64_t seedHi);
uint64_t LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
    LIBMATTI_MC_Xoroshiro128PlusPlus *self);

// Java: XoroshiroRandomSource implements RandomSource
typedef struct LIBMATTI_MC_XoroshiroRandomSource {
    LIBMATTI_MC_Xoroshiro128PlusPlus randomNumberGenerator;
} LIBMATTI_MC_XoroshiroRandomSource;

LIBMATTI_MC_XoroshiroRandomSource *LIBMATTI_MC_XoroshiroRandomSource_Create(
    uint64_t seed);
LIBMATTI_MC_XoroshiroRandomSource *LIBMATTI_MC_XoroshiroRandomSource_CreateLoHi(
    uint64_t seedLo, uint64_t seedHi);
void LIBMATTI_MC_XoroshiroRandomSource_Free(
    LIBMATTI_MC_XoroshiroRandomSource *self);

int LIBMATTI_MC_XoroshiroRandomSource_NextInt(
    LIBMATTI_MC_XoroshiroRandomSource *self);
// Java: nextInt(int bound) - the unsigned multiply/rejection loop.
int LIBMATTI_MC_XoroshiroRandomSource_NextIntBound(
    LIBMATTI_MC_XoroshiroRandomSource *self, int bound);
uint64_t LIBMATTI_MC_XoroshiroRandomSource_NextLong(
    LIBMATTI_MC_XoroshiroRandomSource *self);
float LIBMATTI_MC_XoroshiroRandomSource_NextFloat(
    LIBMATTI_MC_XoroshiroRandomSource *self);
double LIBMATTI_MC_XoroshiroRandomSource_NextDouble(
    LIBMATTI_MC_XoroshiroRandomSource *self);
void LIBMATTI_MC_XoroshiroRandomSource_ConsumeCount(
    LIBMATTI_MC_XoroshiroRandomSource *self, int count);

// Java: XoroshiroPositionalRandomFactory
typedef struct LIBMATTI_MC_XoroshiroPositionalRandomFactory {
    uint64_t seedLo;
    uint64_t seedHi;
} LIBMATTI_MC_XoroshiroPositionalRandomFactory;

// Java: forkPositional() - consumes two longs from the source.
LIBMATTI_MC_XoroshiroPositionalRandomFactory
LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(
    LIBMATTI_MC_XoroshiroRandomSource *self);

// Java: PositionalRandomFactory.at(int, int, int)
LIBMATTI_MC_XoroshiroRandomSource *
LIBMATTI_MC_XoroshiroPositionalRandomFactory_At(
    const LIBMATTI_MC_XoroshiroPositionalRandomFactory *self, int x, int y,
    int z);
// Java: PositionalRandomFactory.fromHashOf(String)
LIBMATTI_MC_XoroshiroRandomSource *
LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(
    const LIBMATTI_MC_XoroshiroPositionalRandomFactory *self, const char *value);
// Java: PositionalRandomFactory.fromSeed(long)
LIBMATTI_MC_XoroshiroRandomSource *
LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromSeed(
    const LIBMATTI_MC_XoroshiroPositionalRandomFactory *self, uint64_t seed);

#ifdef __cplusplus
}
#endif

#endif
