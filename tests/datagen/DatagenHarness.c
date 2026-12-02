// Datagen harness: DataProvider.saveStable, DataGenerator provider lifecycle,
// duplicate ids, merge/run, PackOutput paths and GatherDataEvent helpers.
//
// Java reference:
//   net.minecraft.data.DataProvider
//   net.minecraft.data.DataGenerator
//   net.neoforged.neoforge.data.event.GatherDataEvent

#include "libmatti/net/minecraft/data/DataGenerator.h"
#include "libmatti/net/minecraft/data/DataProvider.h"
#include "libmatti/net/neoforged/neoforge/data/event/GatherDataEvent.h"
#include "libmatti/net/neoforged/neoforge/data/loading/DatagenModLoader.h"
#include "libmatti/net/neoforged/neoforge/common/data/LanguageProvider.h"
#include "libmatti/net/neoforged/neoforge/common/data/RecipePrioritiesProvider.h"
#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinition.h"
#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinitionsProvider.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int checks;
static int failures;

#define CHECK(condition, message) \
    do { \
        checks++; \
        if (!(condition)) { \
            failures++; \
            printf("FAIL: %s\n", message); \
        } \
    } while (0)

typedef struct
{
    LIBMATTI_MC_DataProvider base;
    const char *name;
    int runs;
} TestProvider;

static LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *test_sound_definition;

static void add_language(void *self)
{
    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider = self;
    CHECK(LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddString(
                  provider, "item.testmod.widget", "Widget") == 1,
          "LanguageProvider adds a translation");
    CHECK(LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddString(
                  provider, "item.testmod.widget", "Duplicate") == 0,
          "LanguageProvider rejects a duplicate key");
}

static void add_sounds(void *self)
{
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider = self;
    LIBMATTI_MC_Identifier *id = LIBMATTI_MC_Identifier_Parse("testmod:test.hit");
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound *sound =
            LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Sound(
                    id, LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_SOUND);
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Volume(sound, 0.8f);
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Stream(sound);

    test_sound_definition = LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Definition();
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Subtitle(
            test_sound_definition, "subtitles.testmod.hit");
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_With(test_sound_definition, sound);
    CHECK(LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_AddString(
                  provider, "testmod:test.hit", test_sound_definition) == 1,
          "SoundDefinitionsProvider adds a sound definition");
    LIBMATTI_MC_Identifier_Free(id);
}

static void add_recipes(void *self)
{
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider = self;
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Replacing(provider);
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_AddString(
            provider, "testmod:widget", 5);
}

static int test_provider_run(void *self, LIBMATTI_MC_PackOutput *output)
{
    TestProvider *provider = self;
    provider->runs++;

    LIBMATTI_MC_PackOutput_PathProvider *paths = LIBMATTI_MC_PackOutput_CreatePathProvider(
            output, LIBMATTI_MC_PackOutput_Target_DATA_PACK, "test");
    char *path = LIBMATTI_MC_PackOutput_PathProvider_Json(
            paths, LIBMATTI_MC_PackOutput_Target_DATA_PACK, "datagen:hello");

    LIBMATTI_GSON_JsonElement *object = LIBMATTI_GSON_JsonElement_NewObject();
    LIBMATTI_GSON_JsonElement_AddMember(object, "z", LIBMATTI_GSON_JsonElement_NewPrimitiveNumber("2"));
    LIBMATTI_GSON_JsonElement_AddMember(object, "a", LIBMATTI_GSON_JsonElement_NewPrimitiveString("first"));
    LIBMATTI_GSON_JsonElement_AddMember(object, "m", LIBMATTI_GSON_JsonElement_NewPrimitiveBoolean(1));

    int result = LIBMATTI_MC_DataProvider_SaveStable(object, path);

    LIBMATTI_GSON_JsonElement_Free(object);
    free(path);
    LIBMATTI_MC_PackOutput_PathProvider_Free(paths);
    return result ? 0 : 1;
}

static const char *test_provider_name(void *self)
{
    return ((TestProvider *) self)->name;
}

static void test_provider_free(void *self)
{
    free(self);
}

static const LIBMATTI_MC_DataProvider_VTable TEST_PROVIDER_VTABLE = {
        test_provider_run,
        test_provider_name,
        test_provider_free
};

static TestProvider *new_provider(const char *name)
{
    TestProvider *provider = calloc(1, sizeof(*provider));
    provider->name = name;
    LIBMATTI_MC_DataProvider_Init(&provider->base, &TEST_PROVIDER_VTABLE, provider);
    return provider;
}

static char *json_path(const char *root)
{
    LIBMATTI_MC_PackOutput *output = LIBMATTI_MC_PackOutput_New(root);
    LIBMATTI_MC_PackOutput_PathProvider *paths = LIBMATTI_MC_PackOutput_CreatePathProvider(
            output, LIBMATTI_MC_PackOutput_Target_DATA_PACK, "test");
    char *path = LIBMATTI_MC_PackOutput_PathProvider_Json(
            paths, LIBMATTI_MC_PackOutput_Target_DATA_PACK, "datagen:hello");
    LIBMATTI_MC_PackOutput_PathProvider_Free(paths);
    LIBMATTI_MC_PackOutput_Free(output);
    return path;
}

static int file_exists(const char *path)
{
    return access(path, F_OK) == 0;
}

static char *read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) return NULL;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *text = malloc((size_t) size + 1);
    size_t read = fread(text, 1, (size_t) size, file);
    text[read] = '\0';
    fclose(file);
    return text;
}

static LIBMATTI_MC_DataProvider *build_provider(LIBMATTI_MC_PackOutput *output, void *userdata)
{
    (void) output;
    (void) userdata;
    return &new_provider("factory:test")->base;
}

int main(void)
{
    char template[] = "/tmp/matti-datagen-XXXXXX";
    char *root = mkdtemp(template);
    CHECK(root != NULL, "temporary datagen folder is created");
    if (root == NULL) return 1;

// Java: new PackOutput(root).createPathProvider(Target.DATA_PACK, "test").json(...)
    char *path = json_path(root);
    CHECK(path != NULL && strstr(path, "/data/test/datagen/hello.json") != NULL,
          "PackOutput creates data/<prefix>/<namespace>/<path>.json");

// Java: DataProvider.saveStable sorts the keys and writes two-space indentation
    TestProvider *first = new_provider("test:first");
    CHECK(first->base.vtable == &TEST_PROVIDER_VTABLE, "provider vtable is installed");
    CHECK(strcmp(LIBMATTI_MC_DataProvider_GetName(&first->base), "test:first") == 0,
          "provider name comes from getName");

// Java: DataGenerator.addProvider(false, provider) does not run it
    LIBMATTI_MC_DataGenerator *generator = LIBMATTI_MC_DataGenerator_New(root, "1.21.12", 1);
    LIBMATTI_MC_DataProvider *notRun =
            LIBMATTI_MC_DataGenerator_AddProvider(generator, 0, &first->base);
    CHECK(notRun == &first->base, "addProvider(false) returns the provider");
    CHECK(LIBMATTI_MC_DataGenerator_Run(generator) == 1, "DataGenerator.run succeeds");
    CHECK(first->runs == 0, "addProvider(false) did not run the provider");
    CHECK(!file_exists(path), "no file was written for a non-running provider");

// Java: the same provider id is rejected even when run is false
    TestProvider *duplicate = new_provider("test:first");
    CHECK(LIBMATTI_MC_DataGenerator_AddProvider(generator, 1, &duplicate->base) == NULL,
          "duplicate provider id is rejected");
    LIBMATTI_MC_DataProvider_Free(&duplicate->base);

// Java: addProvider(true, provider) runs on generator.run()
    TestProvider *second = new_provider("test:second");
    CHECK(LIBMATTI_MC_DataGenerator_AddProvider(generator, 1, &second->base) == &second->base,
          "addProvider(true) returns the provider");
    CHECK(LIBMATTI_MC_DataGenerator_GetProvider(generator, "test:second") == &second->base,
          "getProvider finds the registered provider");
    CHECK(LIBMATTI_MC_DataGenerator_Run(generator) == 1, "DataGenerator.run with provider succeeds");
    CHECK(second->runs == 1, "the running provider ran exactly once");
    CHECK(file_exists(path), "the generated JSON file exists");

    char *json = read_file(path);
    CHECK(json != NULL && strstr(json, "\"a\": \"first\"") != NULL,
          "stable JSON contains the first key");
    CHECK(json != NULL && strstr(json, "\"z\": 2") != NULL, "stable JSON contains the last key");
    CHECK(json != NULL && strstr(json, "\"a\"") < strstr(json, "\"m\"") &&
          strstr(json, "\"m\"") < strstr(json, "\"z\""),
          "object keys are sorted lexicographically");
    free(json);

// Java: addProvider(true, Factory) uses the PackOutput constructor
    LIBMATTI_MC_DataProvider *factory =
            LIBMATTI_MC_DataGenerator_AddProviderFactory(generator, 1, build_provider, NULL);
    CHECK(factory != NULL && LIBMATTI_MC_DataProvider_GetName(factory) != NULL,
          "factory provider is constructed and registered");

    size_t providerCount = 0;
    LIBMATTI_MC_DataGenerator_GetProvidersView(generator, &providerCount);
    CHECK(providerCount == 2, "two providers are scheduled before merge");

// Java: DataGenerator.merge moves providers and rejects duplicate ids
    LIBMATTI_MC_DataGenerator *other = LIBMATTI_MC_DataGenerator_New(root, "1.21.12", 1);
    TestProvider *merged = new_provider("test:merged");
    LIBMATTI_MC_DataGenerator_AddProvider(other, 1, &merged->base);
    CHECK(LIBMATTI_MC_DataGenerator_Merge(generator, other) == 1, "merge succeeds");
    CHECK(LIBMATTI_MC_DataGenerator_GetProvider(generator, "test:merged") == &merged->base,
          "merged provider is present on the parent");

// Java: DataGeneratorConfig / GatherDataEvent
    const char *mods[] = {"testmod"};
    const char *inputs[] = {"input-a", "input-b"};
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config =
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_New(
                    mods, 1, root, inputs, 2, NULL, 1, 0, 1, 0, NULL);
    CHECK(config != NULL, "DataGeneratorConfig is created");
    CHECK(LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_IsFlat(config) == 1,
          "a single mod is flat");

    LIBMATTI_MC_DataGenerator *eventGenerator =
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorForMod(
                    config, "testmod");
    CHECK(eventGenerator != NULL, "config creates a generator for the mod");

    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event =
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_New(NULL, eventGenerator, config);
    CHECK(event != NULL, "GatherDataEvent is created");
    CHECK(LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetGenerator(event) == eventGenerator,
          "event returns its generator");
    CHECK(LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_IncludeDev(event) == 1,
          "event exposes includeDev");
    CHECK(LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Validate(event) == 1,
          "event exposes validate");

    TestProvider *eventProvider = new_provider("test:event");
    CHECK(LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_AddProvider(event, &eventProvider->base) ==
                  &eventProvider->base,
          "GatherDataEvent.addProvider registers on the event generator");

    size_t inputCount = 0;
    const char **eventInputs =
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetInputs(event, &inputCount);
    CHECK(inputCount == 2 && strcmp(eventInputs[0], "input-a") == 0,
          "event exposes the configured inputs");

    CHECK(LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_IsRunningDataGen() == 0,
          "datagen is not running before begin");

// Java: LanguageProvider.addTranslations -> assets/<modid>/lang/<locale>.json
    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *language =
            LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_New(
                    LIBMATTI_MC_DataGenerator_GetPackOutput(eventGenerator), "testmod",
                    "en_us", add_language, NULL);
    CHECK(language != NULL, "LanguageProvider is created");
    CHECK(LIBMATTI_MC_DataProvider_Run(&language->base,
                                      LIBMATTI_MC_DataGenerator_GetPackOutput(eventGenerator)) == 0,
          "LanguageProvider.run succeeds");
    char language_path[1024];
    snprintf(language_path, sizeof(language_path), "%s/assets/testmod/lang/en_us.json", root);
    CHECK(file_exists(language_path), "LanguageProvider writes en_us.json");
    char *language_json = read_file(language_path);
    CHECK(language_json != NULL && strstr(language_json, "\"item.testmod.widget\": \"Widget\"") != NULL,
          "LanguageProvider writes the translation entry");
    free(language_json);
    CHECK(LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Get(language, "item.testmod.widget") != NULL,
          "LanguageProvider exposes the translation map");
    LIBMATTI_MC_DataProvider_Free(&language->base);

// Java: SoundDefinitionsProvider -> assets/<modid>/sounds.json
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *sounds =
            LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_New(
                    LIBMATTI_MC_DataGenerator_GetPackOutput(eventGenerator), "testmod",
                    add_sounds, NULL);
    CHECK(sounds != NULL, "SoundDefinitionsProvider is created");
    CHECK(LIBMATTI_MC_DataProvider_Run(&sounds->base,
                                      LIBMATTI_MC_DataGenerator_GetPackOutput(eventGenerator)) == 0,
          "SoundDefinitionsProvider.run succeeds");
    char sounds_path[1024];
    snprintf(sounds_path, sizeof(sounds_path), "%s/assets/testmod/sounds.json", root);
    CHECK(file_exists(sounds_path), "SoundDefinitionsProvider writes sounds.json");
    char *sounds_json = read_file(sounds_path);
    CHECK(sounds_json != NULL && strstr(sounds_json, "\"test.hit\"") != NULL,
          "SoundDefinitionsProvider writes the event key");
    CHECK(sounds_json != NULL && strstr(sounds_json, "subtitles.testmod.hit") != NULL,
          "SoundDefinitionsProvider writes the subtitle");
    free(sounds_json);
    CHECK(LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Get(sounds, "test.hit") ==
                  test_sound_definition,
          "SoundDefinitionsProvider exposes the definition");
    LIBMATTI_MC_DataProvider_Free(&sounds->base);
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Free(test_sound_definition);

// Java: RecipePrioritiesProvider -> data/neoforge/recipe_priorities.json
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *recipes =
            LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_New(
                    LIBMATTI_MC_DataGenerator_GetPackOutput(eventGenerator), "testmod",
                    add_recipes, NULL);
    CHECK(recipes != NULL, "RecipePrioritiesProvider is created");
    CHECK(LIBMATTI_MC_DataProvider_Run(&recipes->base,
                                      LIBMATTI_MC_DataGenerator_GetPackOutput(eventGenerator)) == 0,
          "RecipePrioritiesProvider.run succeeds");
    char recipes_path[1024];
    snprintf(recipes_path, sizeof(recipes_path), "%s/data/neoforge/recipe_priorities.json", root);
    CHECK(file_exists(recipes_path), "RecipePrioritiesProvider writes recipe_priorities.json");
    char *recipes_json = read_file(recipes_path);
    CHECK(recipes_json != NULL && strstr(recipes_json, "\"testmod:widget\": 5") != NULL,
          "RecipePrioritiesProvider writes the priority entry");
    free(recipes_json);
    LIBMATTI_MC_DataProvider_Free(&recipes->base);

    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Free(event);
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_Free(config);
    LIBMATTI_MC_DataGenerator_Free(eventGenerator);
    LIBMATTI_MC_DataGenerator_Free(other);
    LIBMATTI_MC_DataGenerator_Free(generator);
    LIBMATTI_MC_DataProvider_Free(&first->base);
    LIBMATTI_MC_DataProvider_Free(&second->base);
    LIBMATTI_MC_DataProvider_Free(&merged->base);
    LIBMATTI_MC_DataProvider_Free(&eventProvider->base);
    LIBMATTI_MC_DataProvider_Free(factory);
    free(path);

    printf("datagen: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
