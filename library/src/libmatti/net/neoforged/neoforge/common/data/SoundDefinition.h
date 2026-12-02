// Port of net.neoforged.neoforge.common.data.SoundDefinition.
//
// Java:
//   public final class SoundDefinition {
//       public static SoundDefinition definition();
//       public SoundDefinition replace(boolean);
//       public SoundDefinition subtitle(String);
//       public SoundDefinition with(Sound);
//       JsonObject serialize();
//       public static final class Sound {
//           public static Sound sound(Identifier, SoundType);
//           public Sound volume(float); public Sound pitch(float); ...
//           JsonElement serialize();
//       }
//       public enum SoundType { SOUND("sound"), EVENT("event") }
//   }

#ifndef MATTICRAFT_NEOFORGE_COMMON_DATA_SOUNDDEFINITION_H
#define MATTICRAFT_NEOFORGE_COMMON_DATA_SOUNDDEFINITION_H

#include "libmatti/com/google/gson/JsonElement.h"
#include "libmatti/net/minecraft/resources/Identifier.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_SOUND = 0,
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_EVENT = 1
} LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType;

typedef struct LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound;
typedef struct LIBMATTI_NEOFORGE_Common_Data_SoundDefinition
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition;

struct LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound
{
    LIBMATTI_MC_Identifier *name;
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType type;
    float volume;
    float pitch;
    int weight;
    int stream;
    int attenuationDistance;
    int preload;
};

struct LIBMATTI_NEOFORGE_Common_Data_SoundDefinition
{
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound **sounds;
    size_t soundCount;
    size_t soundCapacity;
    int replace;
    char *subtitle;
};

// Java: Sound.sound(Identifier, SoundType)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Sound(
        const LIBMATTI_MC_Identifier *name,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType type);
// Java: Sound.volume(float)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Volume(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, float volume);
// Java: Sound.pitch(float)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Pitch(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, float pitch);
// Java: Sound.weight(int)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Weight(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int weight);
// Java: Sound.stream() / stream(boolean)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Stream(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_StreamFlag(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int stream);
// Java: Sound.attenuationDistance(int)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_AttenuationDistance(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int distance);
// Java: Sound.preload() / preload(boolean)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Preload(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_PreloadFlag(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int preload);

// Java: name() / type()
const LIBMATTI_MC_Identifier *LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Name(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Type(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);
// Java: Sound.serialize() - caller frees
LIBMATTI_GSON_JsonElement *LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Serialize(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);
void LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Free(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);

// Java: SoundDefinition.definition()
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Definition(void);
// Java: replace(boolean) / subtitle(String) / with(Sound)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Replace(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition, int replace);
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Subtitle(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition, const char *subtitle);
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_With(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound);

// Java: soundList()
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound **
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundList(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition, size_t *count);
// Java: serialize() - caller frees
LIBMATTI_GSON_JsonElement *LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Serialize(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition);
void LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Free(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition);

#ifdef __cplusplus
}
#endif

#endif
