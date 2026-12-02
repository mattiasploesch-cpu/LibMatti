#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_RANDOMSTATE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_RANDOMSTATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public class RandomState - holds random source for noise generation
typedef struct LIBMATTI_MC_RandomState {
    // Java: LIBMATTI_JU_Random random;
    // We use a 64-bit xorshift* generator.
    uint64_t seed;
    uint64_t state;
} LIBMATTI_MC_RandomState;

// Java: RandomState(Random source) - constructor
// C: create with seed derived from source or provided seed
LIBMATTI_MC_RandomState *LIBMATTI_MC_RandomState_create(uint64_t seed);

// Java: void free()
void LIBMATTI_MC_RandomState_free(LIBMATTI_MC_RandomState *rs);

// Java: long nextLong()
uint64_t LIBMATTI_MC_RandomState_nextLong(LIBMATTI_MC_RandomState *rs);

// Java: double nextDouble()
double LIBMATTI_MC_RandomState_nextDouble(LIBMATTI_MC_RandomState *rs);

// Java: int nextInt()
int LIBMATTI_MC_RandomState_nextInt(LIBMATTI_MC_RandomState *rs);

// Java: int nextInt(int bound)
int LIBMATTI_MC_RandomState_nextIntBound(LIBMATTI_MC_RandomState *rs, int bound);

// Java: float nextFloat()
float LIBMATTI_MC_RandomState_nextFloat(LIBMATTI_MC_RandomState *rs);

// Java: Fork() - creates a new RandomState with same seed state
LIBMATTI_MC_RandomState *LIBMATTI_MC_RandomState_Fork(LIBMATTI_MC_RandomState *rs);

// Java: GetSeed()
uint64_t LIBMATTI_MC_RandomState_GetSeed(LIBMATTI_MC_RandomState *rs);

// Java: SetSeed(long seed)
void LIBMATTI_MC_RandomState_SetSeed(LIBMATTI_MC_RandomState *rs, uint64_t seed);

#ifdef __cplusplus
}
#endif

#endif // MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_RANDOMSTATE_H
