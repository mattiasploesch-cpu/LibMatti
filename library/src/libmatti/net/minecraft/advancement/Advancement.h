#ifndef MATTICRAFT_NET_MINECRAFT_ADVANCEMENT_ADVANCEMENT_H
#define MATTICRAFT_NET_MINECRAFT_ADVANCEMENT_ADVANCEMENT_H

#include "libmatti/net/minecraft/resources/Identifier.h"

// ----------------------------------------------------------------------------
// Java: public record Advancement(
// Java:     Optional<Identifier> parent,
// Java:     Optional<DisplayInfo> display,
// Java:     AdvancementRewards rewards,
// Java:     Map<String, Criterion<?>> criteria,
// Java:     AdvancementRequirements requirements,
// Java:     boolean sendsTelemetryEvent,
// Java:     Optional<Component> name
//Java: )
// ----------------------------------------------------------------------------

// Java: AdvancementType enum - TASK("task", GREEN), CHALLENGE("challenge", DARK_PURPLE), GOAL("goal", GREEN)
typedef enum LIBMATTI_MC_AdvancementType {
    LIBMATTI_MC_ADVANCEMENT_TYPE_TASK,
    LIBMATTI_MC_ADVANCEMENT_TYPE_CHALLENGE,
    LIBMATTI_MC_ADVANCEMENT_TYPE_GOAL,
} LIBMATTI_MC_AdvancementType;

// Java: DisplayInfo
// Java: ItemLike item - the display icon
// Java: Component title, description
// Java: AdvancementType type
// Java: @Nullable Identifier icon
// Java: boolean hidden, showToast, announceToChat
typedef struct LIBMATTI_MC_DisplayInfo {
    const char *title;
    const char *description;
    LIBMATTI_MC_AdvancementType type;
    // icon - optional Identifier (stored as string, NULL if none)
    const char *icon;
    int hidden;
    int show_toast;
    int announce_to_chat;
} LIBMATTI_MC_DisplayInfo;

// Java: AdvancementRewards
// Java: Optional<Identifier> experience
// Java: Optional<Identifier> display (title/background)
// java.util.Set<Identifier> achievements
// java.util.Set<ItemStack> bonuses
typedef struct LIBMATTI_MC_AdvancementRewards {
    const char *experience;      // NULL if no experience (Optional absent)
    const char *display;         // NULL if no display (Optional absent)
    int num_achievements;
    const char **achievement_ids; // Array of achievement IDs, or NULL
    int num_bonuses;
    // In simplified C port: bonuses are not stored as ItemStacks
} LIBMATTI_MC_AdvancementRewards;

// Java: AdvancementRequirements
// Java: List<List<String>> requirements - AND/OR groups
// Java: boolean isEmpty()
// Java: Set<String> names()
// Java: int size()
// Java: boolean test(Predicate<String>)
// Java: int count(Predicate<String>)
// Java: DataResult<AdvancementRequirements> validate(Set<String>)
typedef struct LIBMATTI_MC_AdvancementRequirements {
    int num_groups;
    int *group_sizes;       // sizes of each AND group
    char ***group_names;    // names in each group (array of arrays)

    // Cached data
    int total_criteria;     // total unique criterion names across all groups
} LIBMATTI_MC_AdvancementRequirements;

// ----------------------------------------------------------------------------
// Criterion
// Java: record Criterion<T extends CriterionTriggerInstance>(CriterionTrigger trigger, T instance)
// Java: Map<String, Criterion<?>> criteria in Advancement
typedef struct LIBMATTI_MC_Criterion {
    const char *trigger_id;      // e.g., "minecraft:impossible"
    const char *instance_data;   // JSON data for the criterion instance
} LIBMATTI_MC_Criterion;

// ----------------------------------------------------------------------------
// Function declarations for AdvancementRequirements
// ----------------------------------------------------------------------------

// Create a new advancement requirements from requirement groups
// group_sizes: array of sizes for each AND group (num_groups elements)
// group_names: array of num_groups elements, each being an array of criterion name strings
LIBMATTI_MC_AdvancementRequirements *LIBMATTI_MC_AdvancementRequirements_New(int num_groups, int *group_sizes, char ***group_names);

// Get the total number of unique criterion names
int LIBMATTI_MC_AdvancementRequirements_Size(LIBMATTI_MC_AdvancementRequirements *req);

// Get all criterion names as a set (output array and size)
void LIBMATTI_MC_AdvancementRequirements_Names(LIBMATTI_MC_AdvancementRequirements *req,
                                               int *out_size, const char ***out_names);

// Test if a criterion name matches the requirements (returns 1 if matches, 0 otherwise)
int LIBMATTI_MC_AdvancementRequirements_Test(LIBMATTI_MC_AdvancementRequirements *req,
                                            const char *criterion_name);

// Count how many criterion names match the predicate
int LIBMATTI_MC_AdvancementRequirements_Count(LIBMATTI_MC_AdvancementRequirements *req,
                                             int (*predicate)(const char *));

// Free advancement requirements
void LIBMATTI_MC_AdvancementRequirements_Free(LIBMATTI_MC_AdvancementRequirements *req);

// ----------------------------------------------------------------------------
// Criterion functions
// ----------------------------------------------------------------------------

// Create a new criterion
LIBMATTI_MC_Criterion *LIBMATTI_MC_Criterion_New(const char *trigger_id, const char *instance_data);

// Free a criterion
void LIBMATTI_MC_Criterion_Free(LIBMATTI_MC_Criterion *criterion);

// Get trigger ID
const char *LIBMATTI_MC_Criterion_GetTriggerId(LIBMATTI_MC_Criterion *criterion);

// Get instance data
const char *LIBMATTI_MC_Criterion_GetInstanceData(LIBMATTI_MC_Criterion *criterion);

// ----------------------------------------------------------------------------
// DisplayInfo functions
// ----------------------------------------------------------------------------

// Create a new display info
LIBMATTI_MC_DisplayInfo *LIBMATTI_MC_DisplayInfo_New(const char *title, const char *description,
                                                       LIBMATTI_MC_AdvancementType type);

// Free display info
void LIBMATTI_MC_DisplayInfo_Free(LIBMATTI_MC_DisplayInfo *info);

// ----------------------------------------------------------------------------
// AdvancementRewards functions
// ----------------------------------------------------------------------------

// Create new advancement rewards
LIBMATTI_MC_AdvancementRewards *LIBMATTI_MC_AdvancementRewards_New(void);

// Free advancement rewards
void LIBMATTI_MC_AdvancementRewards_Free(LIBMATTI_MC_AdvancementRewards *rewards);

// ----------------------------------------------------------------------------
// Java: Advancement record - the main advancement struct
// Java: fields: parent, display, rewards, criteria, requirements, sendsTelemetryEvent, name
// ----------------------------------------------------------------------------

// Full advancement structure mirroring Java record
typedef struct LIBMATTI_MC_Advancement {
    // Optional<Identifier> parent - parent advancement (NULL if root)
    const char *parent_id;      // NULL if no parent / root advancement

    // Optional<DisplayInfo> display
    LIBMATTI_MC_DisplayInfo *display;

    // AdvancementRewards rewards
    LIBMATTI_MC_AdvancementRewards *rewards;

    // Map<String, Criterion<?>> criteria - criteria by name
    // In C: simple array of name+criterion pairs, terminated by {NULL, NULL}
    int num_criteria;
    const char **criterion_names;
    LIBMATTI_MC_Criterion **criteria;  // Array of LIBMATTI_MC_Criterion*

    // AdvancementRequirements requirements
    LIBMATTI_MC_AdvancementRequirements *requirements;

    // boolean sendsTelemetryEvent
    int sends_telemetry_event;

    // Optional<Component> name
    const char *name;           // NULL if not set
} LIBMATTI_MC_Advancement;

// Create a new advancement (all fields initially NULL/empty)
LIBMATTI_MC_Advancement *LIBMATTI_MC_Advancement_New(void);

// Free an advancement
void LIBMATTI_MC_Advancement_Free(LIBMATTI_MC_Advancement *advancement);

// Get parent ID
const char *LIBMATTI_MC_Advancement_GetParent(LIBMATTI_MC_Advancement *advancement);

// Set parent
void LIBMATTI_MC_Advancement_SetParent(LIBMATTI_MC_Advancement *advancement, const char *parent_id);

// Get display info
LIBMATTI_MC_DisplayInfo *LIBMATTI_MC_Advancement_GetDisplay(LIBMATTI_MC_Advancement *advancement);

// Set display
void LIBMATTI_MC_Advancement_SetDisplay(LIBMATTI_MC_Advancement *advancement, LIBMATTI_MC_DisplayInfo *display);

// Get rewards
LIBMATTI_MC_AdvancementRewards *LIBMATTI_MC_Advancement_GetRewards(LIBMATTI_MC_Advancement *advancement);

// Set rewards
void LIBMATTI_MC_Advancement_SetRewards(LIBMATTI_MC_Advancement *advancement, LIBMATTI_MC_AdvancementRewards *rewards);

// Get criteria count
int LIBMATTI_MC_Advancement_GetNumCriteria(LIBMATTI_MC_Advancement *advancement);

// Add a criterion by name (takes ownership of criterion pointer)
void LIBMATTI_MC_Advancement_AddCriterion(LIBMATTI_MC_Advancement *advancement,
                                          const char *criterion_name, LIBMATTI_MC_Criterion *criterion);

// Get criterion by name (returns NULL if not found)
LIBMATTI_MC_Criterion *LIBMATTI_MC_Advancement_GetCriterion(LIBMATTI_MC_Advancement *advancement,
                                           const char *criterion_name);

// Get requirements
LIBMATTI_MC_AdvancementRequirements *LIBMATTI_MC_Advancement_GetRequirements(LIBMATTI_MC_Advancement *advancement);

// Set requirements (takes ownership)
void LIBMATTI_MC_Advancement_SetRequirements(LIBMATTI_MC_Advancement *advancement,
                                            LIBMATTI_MC_AdvancementRequirements *requirements);

// Check if advancement is root (no parent)
int LIBMATTI_MC_Advancement_IsRoot(LIBMATTI_MC_Advancement *advancement);

// Check sends telemetry
int LIBMATTI_MC_Advancement_SendsTelemetry(LIBMATTI_MC_Advancement *advancement);

// Set sends telemetry
void LIBMATTI_MC_Advancement_SetSendsTelemetry(LIBMATTI_MC_Advancement *advancement, int sends_telemetry);

// Get name
const char *LIBMATTI_MC_Advancement_GetName(LIBMATTI_MC_Advancement *advancement);

// Set name
void LIBMATTI_MC_Advancement_SetName(LIBMATTI_MC_Advancement *advancement, const char *name);

// ----------------------------------------------------------------------------
#endif // MATTICRAFT_NET_MINECRAFT_ADVANCEMENT_ADVANCEMENT_H