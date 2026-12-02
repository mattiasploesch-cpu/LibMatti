#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"

#include "libmatti/net/minecraft/util/Mth.h"

#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------
// RandomSupport
// ---------------------------------------------------------------------------

uint64_t LIBMATTI_MC_RandomSupport_MixStafford13(uint64_t value)
{
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

LIBMATTI_MC_Seed128bit LIBMATTI_MC_RandomSupport_UpgradeSeedTo128bit(uint64_t seed)
{
    LIBMATTI_MC_Seed128bit out;
    uint64_t unmixed = seed ^ 0x6A09E667F3BCC909ULL; // 7640891576956012809L
    out.seedLo = LIBMATTI_MC_RandomSupport_MixStafford13(unmixed);
    out.seedHi = LIBMATTI_MC_RandomSupport_MixStafford13(
        unmixed + 0x9E3779B97F4A7C15ULL); // -7046029254386353131L
    return out;
}

// --- MD5 (the JDK/Guava hash RandomSupport.seedFromHashOf uses) ------------
typedef struct {
    uint32_t state[4];
    uint64_t count; // bytes
    uint8_t buffer[64];
} Md5;

static uint32_t md5_rotl(uint32_t value, int shift)
{
    return (value << shift) | (value >> (32 - shift));
}

static void md5_transform(uint32_t state[4], const uint8_t block[64])
{
    static const uint32_t K[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf,
        0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af,
        0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e,
        0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
        0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6,
        0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8,
        0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122,
        0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039,
        0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97,
        0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d,
        0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
        0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
    static const uint8_t S[64] = {
        7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
        5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
        4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
        6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};

    uint32_t M[16];
    for (int i = 0; i < 16; i++)
        M[i] = (uint32_t) block[i * 4] | ((uint32_t) block[i * 4 + 1] << 8)
               | ((uint32_t) block[i * 4 + 2] << 16)
               | ((uint32_t) block[i * 4 + 3] << 24);

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    for (int i = 0; i < 64; i++) {
        uint32_t f;
        int g;
        if (i < 16) {
            f = (b & c) | (~b & d);
            g = i;
        } else if (i < 32) {
            f = (d & b) | (~d & c);
            g = (5 * i + 1) & 15;
        } else if (i < 48) {
            f = b ^ c ^ d;
            g = (3 * i + 5) & 15;
        } else {
            f = c ^ (b | ~d);
            g = (7 * i) & 15;
        }
        uint32_t tmp = d;
        d = c;
        c = b;
        b = b + md5_rotl(a + f + K[i] + M[g], S[i]);
        a = tmp;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

static void md5_update(Md5 *ctx, const uint8_t *data, size_t length)
{
    size_t used = (size_t) (ctx->count & 63);
    ctx->count += length;
    if (used) {
        size_t freeBytes = 64 - used;
        if (length < freeBytes) {
            memcpy(ctx->buffer + used, data, length);
            return;
        }
        memcpy(ctx->buffer + used, data, freeBytes);
        md5_transform(ctx->state, ctx->buffer);
        data += freeBytes;
        length -= freeBytes;
    }
    while (length >= 64) {
        md5_transform(ctx->state, data);
        data += 64;
        length -= 64;
    }
    if (length)
        memcpy(ctx->buffer, data, length);
}

static void md5_final(Md5 *ctx, uint8_t digest[16])
{
    uint64_t bitCount = ctx->count * 8;
    uint8_t padding[72];
    size_t used = (size_t) (ctx->count & 63);
    size_t padLength = used < 56 ? 56 - used : 120 - used;
    memset(padding, 0, sizeof(padding));
    padding[0] = 0x80;
    for (int i = 0; i < 8; i++)
        padding[padLength + (size_t) i] = (uint8_t) (bitCount >> (8 * i));
    md5_update(ctx, padding, padLength + 8);
    for (int i = 0; i < 4; i++) {
        digest[i * 4] = (uint8_t) (ctx->state[i]);
        digest[i * 4 + 1] = (uint8_t) (ctx->state[i] >> 8);
        digest[i * 4 + 2] = (uint8_t) (ctx->state[i] >> 16);
        digest[i * 4 + 3] = (uint8_t) (ctx->state[i] >> 24);
    }
}

static uint64_t read_be_long(const uint8_t *bytes)
{
    uint64_t value = 0;
    for (int i = 0; i < 8; i++)
        value = (value << 8) | bytes[i];
    return value;
}

LIBMATTI_MC_Seed128bit LIBMATTI_MC_RandomSupport_SeedFromHashOf(const char *value)
{
    Md5 ctx;
    ctx.state[0] = 0x67452301;
    ctx.state[1] = 0xefcdab89;
    ctx.state[2] = 0x98badcfe;
    ctx.state[3] = 0x10325476;
    ctx.count = 0;
    memset(ctx.buffer, 0, sizeof(ctx.buffer));
    md5_update(&ctx, (const uint8_t *) value, value ? strlen(value) : 0);
    uint8_t digest[16];
    md5_final(&ctx, digest);
    LIBMATTI_MC_Seed128bit out;
    out.seedLo = read_be_long(digest);
    out.seedHi = read_be_long(digest + 8);
    return out;
}

// ---------------------------------------------------------------------------
// Xoroshiro128PlusPlus
// ---------------------------------------------------------------------------

static uint64_t rotl64(uint64_t value, int shift)
{
    return (value << shift) | (value >> (64 - shift));
}

void LIBMATTI_MC_Xoroshiro128PlusPlus_Init(LIBMATTI_MC_Xoroshiro128PlusPlus *self,
                                           uint64_t seedLo, uint64_t seedHi)
{
    self->seedLo = seedLo;
    self->seedHi = seedHi;
    if ((seedLo | seedHi) == 0) {
        self->seedLo = 0x9E3779B97F4A7C15ULL;
        self->seedHi = 0x6A09E667F3BCC909ULL;
    }
}

uint64_t LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
    LIBMATTI_MC_Xoroshiro128PlusPlus *self)
{
    uint64_t lo = self->seedLo;
    uint64_t hi = self->seedHi;
    uint64_t result = rotl64(lo + hi, 17) + lo;
    hi ^= lo;
    self->seedLo = rotl64(lo, 49) ^ hi ^ (hi << 21);
    self->seedHi = rotl64(hi, 28);
    return result;
}

LIBMATTI_MC_XoroshiroRandomSource *LIBMATTI_MC_XoroshiroRandomSource_Create(
    uint64_t seed)
{
    LIBMATTI_MC_Seed128bit seed128 = LIBMATTI_MC_RandomSupport_UpgradeSeedTo128bit(seed);
    return LIBMATTI_MC_XoroshiroRandomSource_CreateLoHi(seed128.seedLo,
                                                        seed128.seedHi);
}

LIBMATTI_MC_XoroshiroRandomSource *LIBMATTI_MC_XoroshiroRandomSource_CreateLoHi(
    uint64_t seedLo, uint64_t seedHi)
{
    LIBMATTI_MC_XoroshiroRandomSource *self = calloc(1, sizeof(*self));
    if (self == NULL)
        return NULL;
    LIBMATTI_MC_Xoroshiro128PlusPlus_Init(&self->randomNumberGenerator, seedLo,
                                          seedHi);
    return self;
}

void LIBMATTI_MC_XoroshiroRandomSource_Free(
    LIBMATTI_MC_XoroshiroRandomSource *self)
{
    free(self);
}

int LIBMATTI_MC_XoroshiroRandomSource_NextInt(
    LIBMATTI_MC_XoroshiroRandomSource *self)
{
    return (int) LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
        &self->randomNumberGenerator);
}

int LIBMATTI_MC_XoroshiroRandomSource_NextIntBound(
    LIBMATTI_MC_XoroshiroRandomSource *self, int bound)
{
    if (bound <= 0)
        return 0;
    uint64_t i = (uint32_t) LIBMATTI_MC_XoroshiroRandomSource_NextInt(self);
    uint64_t j = i * (uint64_t) (uint32_t) bound;
    uint64_t k = j & 0xFFFFFFFFULL;
    if (k < (uint64_t) bound) {
        uint32_t threshold = (uint32_t) (-(uint32_t) bound) % (uint32_t) bound;
        while (k < threshold) {
            i = (uint32_t) LIBMATTI_MC_XoroshiroRandomSource_NextInt(self);
            j = i * (uint64_t) (uint32_t) bound;
            k = j & 0xFFFFFFFFULL;
        }
    }
    return (int) (j >> 32);
}

uint64_t LIBMATTI_MC_XoroshiroRandomSource_NextLong(
    LIBMATTI_MC_XoroshiroRandomSource *self)
{
    return LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
        &self->randomNumberGenerator);
}

static uint64_t next_bits(LIBMATTI_MC_XoroshiroRandomSource *self, int bits)
{
    return LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
               &self->randomNumberGenerator)
           >> (64 - bits);
}

float LIBMATTI_MC_XoroshiroRandomSource_NextFloat(
    LIBMATTI_MC_XoroshiroRandomSource *self)
{
    return (float) next_bits(self, 24) * 5.9604645E-8F;
}

double LIBMATTI_MC_XoroshiroRandomSource_NextDouble(
    LIBMATTI_MC_XoroshiroRandomSource *self)
{
    return (double) next_bits(self, 53) * 1.110223E-16F;
}

void LIBMATTI_MC_XoroshiroRandomSource_ConsumeCount(
    LIBMATTI_MC_XoroshiroRandomSource *self, int count)
{
    for (int i = 0; i < count; i++)
        LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(&self->randomNumberGenerator);
}

// ---------------------------------------------------------------------------
// Positional factory
// ---------------------------------------------------------------------------

LIBMATTI_MC_XoroshiroPositionalRandomFactory
LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(
    LIBMATTI_MC_XoroshiroRandomSource *self)
{
    LIBMATTI_MC_XoroshiroPositionalRandomFactory factory;
    factory.seedLo = LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
        &self->randomNumberGenerator);
    factory.seedHi = LIBMATTI_MC_Xoroshiro128PlusPlus_NextLong(
        &self->randomNumberGenerator);
    return factory;
}

LIBMATTI_MC_XoroshiroRandomSource *
LIBMATTI_MC_XoroshiroPositionalRandomFactory_At(
    const LIBMATTI_MC_XoroshiroPositionalRandomFactory *self, int x, int y,
    int z)
{
    int64_t seed = LIBMATTI_MC_Mth_GetSeed(x, y, z);
    return LIBMATTI_MC_XoroshiroRandomSource_CreateLoHi(
        (uint64_t) seed ^ self->seedLo, self->seedHi);
}

LIBMATTI_MC_XoroshiroRandomSource *
LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(
    const LIBMATTI_MC_XoroshiroPositionalRandomFactory *self, const char *value)
{
    LIBMATTI_MC_Seed128bit hashed = LIBMATTI_MC_RandomSupport_SeedFromHashOf(value);
    return LIBMATTI_MC_XoroshiroRandomSource_CreateLoHi(
        hashed.seedLo ^ self->seedLo, hashed.seedHi ^ self->seedHi);
}

LIBMATTI_MC_XoroshiroRandomSource *
LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromSeed(
    const LIBMATTI_MC_XoroshiroPositionalRandomFactory *self, uint64_t seed)
{
    return LIBMATTI_MC_XoroshiroRandomSource_CreateLoHi(seed ^ self->seedLo,
                                                        seed ^ self->seedHi);
}
