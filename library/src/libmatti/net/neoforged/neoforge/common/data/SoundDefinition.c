#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinition.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static LIBMATTI_GSON_JsonElement *number_float(float value)
{
    char text[64];
    snprintf(text, sizeof(text), "%g", value);
    return LIBMATTI_GSON_JsonElement_NewPrimitiveNumber(text);
}

static LIBMATTI_GSON_JsonElement *number_int(int value)
{
    char text[32];
    snprintf(text, sizeof(text), "%d", value);
    return LIBMATTI_GSON_JsonElement_NewPrimitiveNumber(text);
}

static char *strip_mc_prefix(const LIBMATTI_MC_Identifier *name)
{
    if (name == NULL) return strdup("");
    if (strcmp(LIBMATTI_MC_Identifier_GetNamespace(name), "minecraft") == 0)
        return strdup(LIBMATTI_MC_Identifier_GetPath(name));
    return LIBMATTI_MC_Identifier_ToString(name);
}

static int can_be_short(const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    return sound->type == LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_SOUND &&
           sound->volume == 1.0f && sound->pitch == 1.0f && sound->weight == 1 &&
           !sound->stream && sound->attenuationDistance == 16 && !sound->preload;
}

// Java: Sound.sound(Identifier, SoundType)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Sound(
        const LIBMATTI_MC_Identifier *name,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType type)
{
    if (name == NULL) return NULL;

    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound = calloc(1, sizeof(*sound));
    if (sound == NULL) return NULL;

    sound->name = LIBMATTI_MC_Identifier_New(LIBMATTI_MC_Identifier_GetNamespace(name),
                                             LIBMATTI_MC_Identifier_GetPath(name));
    sound->type = type;
    sound->volume = 1.0f;
    sound->pitch = 1.0f;
    sound->weight = 1;
    sound->stream = 0;
    sound->attenuationDistance = 16;
    sound->preload = 0;
    return sound;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Volume(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, float volume)
{
// Java: if (volume <= 0.0F) throw new IllegalArgumentException(...)
    if (sound != NULL && volume > 0.0f) sound->volume = volume;
    return sound;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Pitch(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, float pitch)
{
    if (sound != NULL && pitch > 0.0f) sound->pitch = pitch;
    return sound;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Weight(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int weight)
{
    if (sound != NULL && weight > 0) sound->weight = weight;
    return sound;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Stream(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    return LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_StreamFlag(sound, 1);
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_StreamFlag(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int stream)
{
    if (sound != NULL) sound->stream = stream != 0;
    return sound;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_AttenuationDistance(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int distance)
{
    if (sound != NULL) sound->attenuationDistance = distance;
    return sound;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Preload(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    return LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_PreloadFlag(sound, 1);
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_PreloadFlag(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound, int preload)
{
    if (sound != NULL) sound->preload = preload != 0;
    return sound;
}

const LIBMATTI_MC_Identifier *LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Name(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    return sound != NULL ? sound->name : NULL;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Type(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    return sound != NULL ? sound->type
                         : LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_SOUND;
}

// Java: Sound.serialize()
LIBMATTI_GSON_JsonElement *LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Serialize(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    if (sound == NULL) return NULL;

    char *name = strip_mc_prefix(sound->name);
    if (can_be_short(sound))
    {
        LIBMATTI_GSON_JsonElement *shortForm =
                LIBMATTI_GSON_JsonElement_NewPrimitiveString(name);
        free(name);
        return shortForm;
    }

    LIBMATTI_GSON_JsonElement *object = LIBMATTI_GSON_JsonElement_NewObject();
    LIBMATTI_GSON_JsonElement_AddMember(object, "name",
                                        LIBMATTI_GSON_JsonElement_NewPrimitiveString(name));
    free(name);

    if (sound->type != LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_SOUND)
        LIBMATTI_GSON_JsonElement_AddMember(
                object, "type",
                LIBMATTI_GSON_JsonElement_NewPrimitiveString(
                        sound->type == LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_EVENT
                                ? "event" : "sound"));
    if (sound->volume != 1.0f)
        LIBMATTI_GSON_JsonElement_AddMember(object, "volume", number_float(sound->volume));
    if (sound->pitch != 1.0f)
        LIBMATTI_GSON_JsonElement_AddMember(object, "pitch", number_float(sound->pitch));
    if (sound->weight != 1)
        LIBMATTI_GSON_JsonElement_AddMember(object, "weight", number_int(sound->weight));
    if (sound->stream)
        LIBMATTI_GSON_JsonElement_AddMember(object, "stream",
                                            LIBMATTI_GSON_JsonElement_NewPrimitiveBoolean(1));
    if (sound->preload)
        LIBMATTI_GSON_JsonElement_AddMember(object, "preload",
                                            LIBMATTI_GSON_JsonElement_NewPrimitiveBoolean(1));
    if (sound->attenuationDistance != 16)
        LIBMATTI_GSON_JsonElement_AddMember(object, "attenuation_distance",
                                            number_int(sound->attenuationDistance));
    return object;
}

void LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Free(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    if (sound == NULL) return;
    LIBMATTI_MC_Identifier_Free(sound->name);
    free(sound);
}

// Java: SoundDefinition.definition()
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Definition(void)
{
    return calloc(1, sizeof(LIBMATTI_NEOFORGE_Common_Data_SoundDefinition));
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Replace(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition, int replace)
{
    if (definition != NULL) definition->replace = replace != 0;
    return definition;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Subtitle(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition, const char *subtitle)
{
    if (definition == NULL) return NULL;
    free(definition->subtitle);
    definition->subtitle = subtitle != NULL ? strdup(subtitle) : NULL;
    return definition;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_With(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound)
{
    if (definition == NULL || sound == NULL) return definition;
    if (definition->soundCount == definition->soundCapacity)
    {
        definition->soundCapacity = definition->soundCapacity == 0
                                            ? 4 : definition->soundCapacity * 2;
        definition->sounds = realloc(definition->sounds,
                                     sizeof(*definition->sounds) * definition->soundCapacity);
    }
    definition->sounds[definition->soundCount++] = sound;
    return definition;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound **
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundList(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition, size_t *count)
{
    if (count != NULL) *count = definition != NULL ? definition->soundCount : 0;
    return definition != NULL ? definition->sounds : NULL;
}

// Java: SoundDefinition.serialize()
LIBMATTI_GSON_JsonElement *LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Serialize(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition)
{
    if (definition == NULL || definition->soundCount == 0) return NULL;

    LIBMATTI_GSON_JsonElement *object = LIBMATTI_GSON_JsonElement_NewObject();
    if (definition->replace)
        LIBMATTI_GSON_JsonElement_AddMember(object, "replace",
                                            LIBMATTI_GSON_JsonElement_NewPrimitiveBoolean(1));
    if (definition->subtitle != NULL)
        LIBMATTI_GSON_JsonElement_AddMember(
                object, "subtitle",
                LIBMATTI_GSON_JsonElement_NewPrimitiveString(definition->subtitle));

    LIBMATTI_GSON_JsonElement *sounds = LIBMATTI_GSON_JsonElement_NewArray();
    for (size_t i = 0; i < definition->soundCount; i++)
        LIBMATTI_GSON_JsonElement_AddElement(
                sounds,
                LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Serialize(
                        definition->sounds[i]));
    LIBMATTI_GSON_JsonElement_AddMember(object, "sounds", sounds);
    return object;
}

void LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Free(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition)
{
    if (definition == NULL) return;
    for (size_t i = 0; i < definition->soundCount; i++)
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Free(definition->sounds[i]);
    free(definition->sounds);
    free(definition->subtitle);
    free(definition);
}
