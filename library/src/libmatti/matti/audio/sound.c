#include "libmatti/matti/audio/sound.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(MATTI_HAVE_SDL3)
#include <SDL3/SDL.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SOUND_SAMPLE_RATE 44100
#define SOUND_MAX_SAMPLES 16384

#if defined(MATTI_HAVE_SDL3)
static SDL_AudioStream *sound_stream = NULL;
static int sound_available = 0;
#endif

static uint32_t sound_random_state = 0x9E3779B9u;

static float sound_noise(void)
{
    sound_random_state = sound_random_state * 1664525u + 1013904223u;
    return ((float) ((sound_random_state >> 8) & 0xFFFFFFu) / 8388608.0f) - 1.0f;
}

void LIBMATTI_Sound_Init(void)
{
#if defined(MATTI_HAVE_SDL3)
    if (sound_available)
        return;
    if (getenv("MATTI_NO_SOUND") != NULL)
        return;
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_Init(SDL_INIT_AUDIO))
    {
        fprintf(stderr, "[SOUND] SDL audio init failed: %s\n", SDL_GetError());
        return;
    }
    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = SOUND_SAMPLE_RATE;
    sound_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (sound_stream == NULL)
    {
        fprintf(stderr, "[SOUND] no audio device: %s\n", SDL_GetError());
        return;
    }
    SDL_ResumeAudioStreamDevice(sound_stream);
    sound_available = 1;
    fprintf(stderr, "[SOUND] SDL3 audio stream ready (%d Hz mono)\n", SOUND_SAMPLE_RATE);
#endif
}

void LIBMATTI_Sound_Shutdown(void)
{
#if defined(MATTI_HAVE_SDL3)
    if (sound_stream != NULL)
        SDL_DestroyAudioStream(sound_stream);
    sound_stream = NULL;
    sound_available = 0;
#endif
}

static void play_pcm(const float *samples, int count)
{
#if defined(MATTI_HAVE_SDL3)
    if (!sound_available || sound_stream == NULL || samples == NULL || count <= 0)
        return;
    SDL_PutAudioStreamData(sound_stream, samples, count * (int) sizeof(float));
#else
    (void) samples;
    (void) count;
#endif
}

void LIBMATTI_Sound_Play(LIBMATTI_SoundEvent event)
{
    float duration = 0.08f;
    float frequency = 180.0f;
    float noise_mix = 0.35f;
    float volume = 0.18f;

    switch (event)
    {
    case LIBMATTI_SOUND_STEP:
        duration = 0.065f;
        frequency = 105.0f;
        noise_mix = 0.55f;
        volume = 0.12f;
        break;
    case LIBMATTI_SOUND_BREAK:
        duration = 0.15f;
        frequency = 145.0f;
        noise_mix = 0.65f;
        volume = 0.24f;
        break;
    case LIBMATTI_SOUND_PLACE:
        duration = 0.09f;
        frequency = 190.0f;
        noise_mix = 0.45f;
        volume = 0.20f;
        break;
    case LIBMATTI_SOUND_ATTACK:
        duration = 0.055f;
        frequency = 340.0f;
        noise_mix = 0.30f;
        volume = 0.12f;
        break;
    case LIBMATTI_SOUND_LAND:
        duration = 0.12f;
        frequency = 90.0f;
        noise_mix = 0.50f;
        volume = 0.18f;
        break;
    default:
        break;
    }

    int count = (int) (duration * (float) SOUND_SAMPLE_RATE);
    if (count < 16)
        count = 16;
    if (count > SOUND_MAX_SAMPLES)
        count = SOUND_MAX_SAMPLES;

    float *samples = malloc((size_t) count * sizeof(float));
    if (samples == NULL)
        return;

    uint32_t saved_random = sound_random_state;
    for (int i = 0; i < count; i++)
    {
        float t = (float) i / (float) SOUND_SAMPLE_RATE;
        float phase = (float) i / (float) count;
        // Fast attack, exponential decay: the shape of a short material hit.
        float envelope = expf(-phase * 5.0f) * (1.0f - expf(-phase * 30.0f));
        float tone = sinf(2.0f * (float) M_PI * frequency * t);
        float grit = sound_noise();
        samples[i] = (tone * (1.0f - noise_mix) + grit * noise_mix) * envelope * volume;
    }
    sound_random_state = saved_random + 0x9E3779B9u;
    play_pcm(samples, count);
    free(samples);
}
