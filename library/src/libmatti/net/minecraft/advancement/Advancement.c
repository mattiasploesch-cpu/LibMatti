#include "libmatti/net/minecraft/advancement/Advancement.h"
#include <stdlib.h>
#include <string.h>

// ----------------------------------------------------------------------------
// AdvancementRequirements implementation
// ----------------------------------------------------------------------------

LIBMATTI_MC_AdvancementRequirements *LIBMATTI_MC_AdvancementRequirements_New(int num_groups, int *group_sizes, char ***group_names)
{
    LIBMATTI_MC_AdvancementRequirements *req = (LIBMATTI_MC_AdvancementRequirements *)malloc(sizeof(LIBMATTI_MC_AdvancementRequirements));
    if (!req) return NULL;

    req->num_groups = num_groups;
    req->total_criteria = 0;

    if (num_groups > 0) {
        req->group_sizes = (int *)malloc(num_groups * sizeof(int));
        req->group_names = (char ***)malloc(num_groups * sizeof(char **));

        for (int i = 0; i < num_groups; i++) {
            req->group_sizes[i] = group_sizes ? group_sizes[i] : 0;

            int count = group_sizes ? group_sizes[i] : 0;
            if (count > 0 && group_names && group_names[i]) {
                req->group_names[i] = (char **)malloc(count * sizeof(char *));
                for (int j = 0; j < count; j++) {
                    if (group_names[i][j]) {
                        req->group_names[i][j] = strdup(group_names[i][j]);
                    } else {
                        req->group_names[i][j] = strdup("");
                    }
                    req->total_criteria++;
                }
            } else {
                req->group_names[i] = (char **)malloc(sizeof(char *));
                req->group_names[i][0] = strdup("");
            }
        }
    } else {
        req->group_sizes = NULL;
        req->group_names = NULL;
    }

    return req;
}

int LIBMATTI_MC_AdvancementRequirements_Size(LIBMATTI_MC_AdvancementRequirements *req)
{
    if (!req) return 0;
    return req->total_criteria;
}

void LIBMATTI_MC_AdvancementRequirements_Names(LIBMATTI_MC_AdvancementRequirements *req,
                                               int *out_size, const char ***out_names)
{
    if (!req) {
        if (out_size) *out_size = 0;
        if (out_names) *out_names = NULL;
        return;
    }

    if (out_size) *out_size = req->total_criteria;

    int capacity = req->total_criteria;
    char **names = (char **)malloc(capacity * sizeof(char *));
    int count = 0;

    for (int i = 0; i < req->num_groups; i++) {
        for (int j = 0; j < req->group_sizes[i]; j++) {
            int found = 0;
            for (int k = 0; k < count; k++) {
                if (strcmp(names[k], req->group_names[i][j]) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found && count < capacity) {
                names[count] = strdup(req->group_names[i][j]);
                count++;
            }
        }
    }

    if (out_names) *out_names = (const char **)names;
}

int LIBMATTI_MC_AdvancementRequirements_Test(LIBMATTI_MC_AdvancementRequirements *req,
                                             const char *criterion_name)
{
    if (!req || !criterion_name) return 0;

    for (int i = 0; i < req->num_groups; i++) {
        for (int j = 0; j < req->group_sizes[i]; j++) {
            if (strcmp(req->group_names[i][j], criterion_name) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

int LIBMATTI_MC_AdvancementRequirements_Count(LIBMATTI_MC_AdvancementRequirements *req,
                                               int (*predicate)(const char *))
{
    if (!req || !predicate) return 0;

    int count = 0;
    for (int i = 0; i < req->num_groups; i++) {
        for (int j = 0; j < req->group_sizes[i]; j++) {
            if (predicate(req->group_names[i][j])) {
                count++;
            }
        }
    }
    return count;
}

void LIBMATTI_MC_AdvancementRequirements_Free(LIBMATTI_MC_AdvancementRequirements *req)
{
    if (!req) return;

    if (req->group_sizes) free(req->group_sizes);
    if (req->group_names) {
        for (int i = 0; i < req->num_groups; i++) {
            if (req->group_names[i]) {
                for (int j = 0; j < req->group_sizes[i]; j++) {
                    free(req->group_names[i][j]);
                }
                free(req->group_names[i]);
            }
        }
        free(req->group_names);
    }
    free(req);
}

// ----------------------------------------------------------------------------
// Criterion implementation
// ----------------------------------------------------------------------------

LIBMATTI_MC_Criterion *LIBMATTI_MC_Criterion_New(const char *trigger_id, const char *instance_data)
{
    LIBMATTI_MC_Criterion *criterion = (LIBMATTI_MC_Criterion *)malloc(sizeof(LIBMATTI_MC_Criterion));
    if (!criterion) return NULL;

    criterion->trigger_id = trigger_id ? strdup(trigger_id) : strdup("");
    criterion->instance_data = instance_data ? strdup(instance_data) : strdup("");

    return criterion;
}

void LIBMATTI_MC_Criterion_Free(LIBMATTI_MC_Criterion *criterion)
{
    if (!criterion) return;
    free((void *)criterion->trigger_id);
    free((void *)criterion->instance_data);
    free(criterion);
}

const char *LIBMATTI_MC_Criterion_GetTriggerId(LIBMATTI_MC_Criterion *criterion)
{
    return criterion ? criterion->trigger_id : NULL;
}

const char *LIBMATTI_MC_Criterion_GetInstanceData(LIBMATTI_MC_Criterion *criterion)
{
    return criterion ? criterion->instance_data : NULL;
}

// ----------------------------------------------------------------------------
// DisplayInfo implementation
// ----------------------------------------------------------------------------

LIBMATTI_MC_DisplayInfo *LIBMATTI_MC_DisplayInfo_New(const char *title, const char *description,
                                                     LIBMATTI_MC_AdvancementType type)
{
    LIBMATTI_MC_DisplayInfo *info = (LIBMATTI_MC_DisplayInfo *)malloc(sizeof(LIBMATTI_MC_DisplayInfo));
    if (!info) return NULL;

    info->title = title ? strdup(title) : strdup("");
    info->description = description ? strdup(description) : strdup("");
    info->type = type;
    info->icon = NULL;
    info->hidden = 0;
    info->show_toast = 1;
    info->announce_to_chat = 1;

    return info;
}

void LIBMATTI_MC_DisplayInfo_Free(LIBMATTI_MC_DisplayInfo *info)
{
    if (!info) return;
    free((void *)info->title);
    free((void *)info->description);
    free(info);
}

// ----------------------------------------------------------------------------
// AdvancementRewards implementation
// ----------------------------------------------------------------------------

LIBMATTI_MC_AdvancementRewards *LIBMATTI_MC_AdvancementRewards_New(void)
{
    LIBMATTI_MC_AdvancementRewards *rewards = (LIBMATTI_MC_AdvancementRewards *)malloc(sizeof(LIBMATTI_MC_AdvancementRewards));
    if (!rewards) return NULL;

    rewards->experience = NULL;
    rewards->display = NULL;
    rewards->num_achievements = 0;
    rewards->achievement_ids = NULL;
    rewards->num_bonuses = 0;

    return rewards;
}

void LIBMATTI_MC_AdvancementRewards_Free(LIBMATTI_MC_AdvancementRewards *rewards)
{
    if (!rewards) return;
    free((void *)rewards->experience);
    free((void *)rewards->display);
    if (rewards->achievement_ids) {
        for (int i = 0; i < rewards->num_achievements; i++) {
            free((void *)rewards->achievement_ids[i]);
        }
        free(rewards->achievement_ids);
    }
    free(rewards);
}

// ----------------------------------------------------------------------------
// Advancement implementation
// ----------------------------------------------------------------------------

LIBMATTI_MC_Advancement *LIBMATTI_MC_Advancement_New(void)
{
    LIBMATTI_MC_Advancement *adv = (LIBMATTI_MC_Advancement *)malloc(sizeof(LIBMATTI_MC_Advancement));
    if (!adv) return NULL;

    adv->parent_id = NULL;
    adv->display = NULL;
    adv->rewards = LIBMATTI_MC_AdvancementRewards_New();
    adv->num_criteria = 0;
    adv->criterion_names = NULL;
    adv->criteria = NULL;
    adv->requirements = NULL;
    adv->sends_telemetry_event = 0;
    adv->name = NULL;

    return adv;
}

void LIBMATTI_MC_Advancement_Free(LIBMATTI_MC_Advancement *adv)
{
    if (!adv) return;

    free((void *)adv->parent_id);
    if (adv->display) LIBMATTI_MC_DisplayInfo_Free(adv->display);
    if (adv->rewards) LIBMATTI_MC_AdvancementRewards_Free(adv->rewards);

    if (adv->criterion_names) {
        for (int i = 0; i < adv->num_criteria; i++) {
            free((void *)adv->criterion_names[i]);
        }
        free(adv->criterion_names);
    }
    if (adv->criteria) {
        for (int i = 0; i < adv->num_criteria; i++) {
            if (adv->criteria[i]) LIBMATTI_MC_Criterion_Free(adv->criteria[i]);
        }
        free(adv->criteria);
    }
    if (adv->requirements) LIBMATTI_MC_AdvancementRequirements_Free(adv->requirements);
    free((void *)adv->name);
    free(adv);
}

const char *LIBMATTI_MC_Advancement_GetParent(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->parent_id : NULL;
}

void LIBMATTI_MC_Advancement_SetParent(LIBMATTI_MC_Advancement *adv, const char *parent_id)
{
    if (!adv) return;
    free((void *)adv->parent_id);
    adv->parent_id = parent_id ? strdup(parent_id) : NULL;
}

LIBMATTI_MC_DisplayInfo *LIBMATTI_MC_Advancement_GetDisplay(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->display : NULL;
}

void LIBMATTI_MC_Advancement_SetDisplay(LIBMATTI_MC_Advancement *adv, LIBMATTI_MC_DisplayInfo *display)
{
    if (!adv) return;
    adv->display = display;
}

LIBMATTI_MC_AdvancementRewards *LIBMATTI_MC_Advancement_GetRewards(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->rewards : NULL;
}

void LIBMATTI_MC_Advancement_SetRewards(LIBMATTI_MC_Advancement *adv, LIBMATTI_MC_AdvancementRewards *rewards)
{
    if (!adv) return;
    adv->rewards = rewards;
}

int LIBMATTI_MC_Advancement_GetNumCriteria(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->num_criteria : 0;
}

void LIBMATTI_MC_Advancement_AddCriterion(LIBMATTI_MC_Advancement *adv,
                                          const char *criterion_name, LIBMATTI_MC_Criterion *criterion)
{
    if (!adv) return;

    adv->num_criteria++;
    adv->criterion_names = (const char **)realloc(adv->criterion_names, adv->num_criteria * sizeof(const char *));
    adv->criteria = (LIBMATTI_MC_Criterion **)realloc(adv->criteria, adv->num_criteria * sizeof(LIBMATTI_MC_Criterion *));

    adv->criterion_names[adv->num_criteria - 1] = criterion_name ? strdup(criterion_name) : strdup("");
    adv->criteria[adv->num_criteria - 1] = criterion;
}

LIBMATTI_MC_Criterion *LIBMATTI_MC_Advancement_GetCriterion(LIBMATTI_MC_Advancement *adv,
                                           const char *criterion_name)
{
    if (!adv || !criterion_name) return NULL;

    for (int i = 0; i < adv->num_criteria; i++) {
        if (strcmp(adv->criterion_names[i], criterion_name) == 0) {
            return adv->criteria[i];
        }
    }
    return NULL;
}

LIBMATTI_MC_AdvancementRequirements *LIBMATTI_MC_Advancement_GetRequirements(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->requirements : NULL;
}

void LIBMATTI_MC_Advancement_SetRequirements(LIBMATTI_MC_Advancement *adv,
                                            LIBMATTI_MC_AdvancementRequirements *requirements)
{
    if (!adv) return;
    adv->requirements = requirements;
}

int LIBMATTI_MC_Advancement_IsRoot(LIBMATTI_MC_Advancement *adv)
{
    return adv && adv->parent_id == NULL;
}

int LIBMATTI_MC_Advancement_SendsTelemetry(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->sends_telemetry_event : 0;
}

void LIBMATTI_MC_Advancement_SetSendsTelemetry(LIBMATTI_MC_Advancement *adv, int sends_telemetry)
{
    if (!adv) return;
    adv->sends_telemetry_event = sends_telemetry;
}

const char *LIBMATTI_MC_Advancement_GetName(LIBMATTI_MC_Advancement *adv)
{
    return adv ? adv->name : NULL;
}

void LIBMATTI_MC_Advancement_SetName(LIBMATTI_MC_Advancement *adv, const char *name)
{
    if (!adv) return;
    free((void *)adv->name);
    adv->name = name ? strdup(name) : NULL;
}