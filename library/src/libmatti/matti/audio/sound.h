#ifndef MATTICRAFT_MATTI_AUDIO_SOUND_H
#define MATTICRAFT_MATTI_AUDIO_SOUND_H

#ifdef __cplusplus
extern "C" {
#endif

// The game's small set of interaction sounds. The implementation uses the
// SDL3 audio stream when available and synthesizes short, vanilla-shaped
// material impacts; it never blocks the game loop.
typedef enum LIBMATTI_SoundEvent
{
    LIBMATTI_SOUND_STEP = 0,
    LIBMATTI_SOUND_BREAK,
    LIBMATTI_SOUND_PLACE,
    LIBMATTI_SOUND_ATTACK,
    LIBMATTI_SOUND_LAND
} LIBMATTI_SoundEvent;

void LIBMATTI_Sound_Init(void);
void LIBMATTI_Sound_Shutdown(void);
void LIBMATTI_Sound_Play(LIBMATTI_SoundEvent event);

#ifdef __cplusplus
}
#endif

#endif
