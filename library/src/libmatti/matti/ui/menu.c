







#include "libmatti/matti/ui/menu.h"

#include "libmatti/matti/Platform.h"
#include "libmatti/matti/render/render.h"
#include "libmatti/matti/ui/bridge.h"
#include "libmatti/matti/ui/texture.h"
#include "libmatti/org/lwjgl/glfw/GLFW.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <direct.h>
#define MATTI_MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MATTI_MKDIR(path) mkdir(path, 0777)
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define GUI_BUTTON_WIDTH 200
#define GUI_BUTTON_HEIGHT 20
#define GUI_BUTTON_STEP 24
#define GUI_MAX_SCALE 4
#define GUI_TEXT_WHITE 0xFFFFFFFFu
#define GUI_TEXT_GRAY 0xFFA0A0A0u
#define GUI_TEXT_YELLOW 0xFFFFFF55u
#define GUI_TEXT_RED 0xFFFF5555u



#define WIDGETS_NORMAL_Y 66
#define WIDGETS_HOVER_Y 86
#define WIDGETS_DISABLED_Y 46
#define WIDGETS_BUTTON_WIDTH 200
#define WIDGETS_BUTTON_HEIGHT 20

static LIBMATTI_UI_Screen screen = LIBMATTI_UI_SCREEN_TITLE;
static LIBMATTI_UI_Screen options_return = LIBMATTI_UI_SCREEN_TITLE;
static LIBMATTI_UI_Screen mods_return = LIBMATTI_UI_SCREEN_TITLE;
// OptionsScreen category page (0 = the 2x5 category grid, 1..10 = sub screens)
// and the ModListScreen scroll state.
static int options_page = 0;
static int options_scroll = 0;
static int options_max_scroll = 0;
static int mods_scroll = 0;
static int mods_max_scroll = 0;
static double menu_wheel_fraction = 0.0;
static int menu_scale = 0;
static int should_close = 0;
static int previous_mouse_down = 0;
static int previous_escape = 0;
static int mouse_gui_x = 0;
static int mouse_gui_y = 0;
static int restart_pending = 0;
static int restart_fullscreen = 0;
static char restart_selection[32] = "";

// Select World / Create New World. The screens are C (like the rest of the
// menu); Rust only owns the window and launches the native loop when
// SCREEN_WORLD becomes current.
#define WORLD_MAX_ENTRIES 32
#define WORLD_VISIBLE_ROWS 5
#define WORLD_ROW_HEIGHT 36
#define WORLD_LIST_WIDTH 300
#define CREATE_CONTROL_WIDTH 240
#define WORLD_NAME_MAX 32

typedef struct WorldEntry
{
    char name[64];
    int game_mode;
    int difficulty;
    int cheats;
    int world_type;
    long long seed;
    long long last_played;
} WorldEntry;

static WorldEntry worlds[WORLD_MAX_ENTRIES];
static int world_count = 0;
static int world_selected = 0;
static int world_scroll = 0;
static double last_world_click = 0.0;
static int last_world_click_index = -1;
static int editing_world = -1;
static int create_game_mode = 0;
static int create_difficulty = 2;
static int create_cheats = 0;
static int create_world_type = 0;
static long long create_seed = 0;
static int create_focused = 1;
static int create_seed_focused = 0;
static int create_name_selected = 0;
static int create_seed_selected = 0;
static int create_tab = 0;
static int create_generate_structures = 1;
static int create_bonus_chest = 0;
static char create_name[WORLD_NAME_MAX + 1] = "New World";
static char create_seed_text[32] = "";
static char create_error[96] = "";
static int text_key_down[512];
static double text_key_next[512];

static LIBMATTI_UI_Texture *widgets_texture = NULL;
static LIBMATTI_UI_Texture *dirt_texture = NULL;
static LIBMATTI_UI_Texture *logo_texture = NULL;
static LIBMATTI_UI_Texture *edition_texture = NULL;
static LIBMATTI_UI_Texture *panorama[6];
static int menu_assets_loaded = 0;

// 1.21.11 GUI sprites (nine-slice widgets, list background, separators).
static LIBMATTI_UI_Texture *button_texture = NULL;
static LIBMATTI_UI_Texture *button_highlighted_texture = NULL;
static LIBMATTI_UI_Texture *button_disabled_texture = NULL;
static LIBMATTI_UI_Texture *text_field_texture = NULL;
static LIBMATTI_UI_Texture *text_field_highlighted_texture = NULL;
static LIBMATTI_UI_Texture *scroller_texture = NULL;
static LIBMATTI_UI_Texture *scroller_background_texture = NULL;
static LIBMATTI_UI_Texture *menu_background_texture = NULL;
static LIBMATTI_UI_Texture *menu_list_background_texture = NULL;
static LIBMATTI_UI_Texture *header_separator_texture = NULL;
static LIBMATTI_UI_Texture *footer_separator_texture = NULL;
static LIBMATTI_UI_Texture *tab_header_texture = NULL;
static LIBMATTI_UI_Texture *tab_texture = NULL;
static LIBMATTI_UI_Texture *tab_selected_texture = NULL;
static LIBMATTI_UI_Texture *tab_highlighted_texture = NULL;
static LIBMATTI_UI_Texture *tab_selected_highlighted_texture = NULL;
static LIBMATTI_UI_Texture *world_icon_texture = NULL;

// Select World search box + filtered view of the saved worlds.
static char select_search[64] = "";
static int select_search_focused = 0;
static int select_filter[WORLD_MAX_ENTRIES];
static int select_filter_count = 0;

#define SELECT_HEADER_HEIGHT 49
#define SELECT_FOOTER_HEIGHT 60
#define SELECT_ROW_HEIGHT 36
#define SELECT_ROW_WIDTH 270






int LIBMATTI_UI_GuiScale(void)
{
    int width = LIBMATTI_UI_WindowWidth();
    int height = LIBMATTI_UI_WindowHeight();
    if (menu_scale > 0)
        return menu_scale;
    int scale = 1;
    while (scale < GUI_MAX_SCALE && width / (scale + 1) >= 320
           && height / (scale + 1) >= 240)
        scale++;
    return scale;
}

void LIBMATTI_UI_SetGuiScale(int scale)
{
    menu_scale = scale < 0 ? 0 : scale > GUI_MAX_SCALE ? GUI_MAX_SCALE : scale;
}

int LIBMATTI_UI_GuiWidth(void)
{
    int scale = LIBMATTI_UI_GuiScale();
    return scale > 0 ? LIBMATTI_UI_WindowWidth() / scale : LIBMATTI_UI_WindowWidth();
}

int LIBMATTI_UI_GuiHeight(void)
{
    int scale = LIBMATTI_UI_GuiScale();
    return scale > 0 ? LIBMATTI_UI_WindowHeight() / scale : LIBMATTI_UI_WindowHeight();
}

static int button_x(int width)
{
    return (LIBMATTI_UI_GuiWidth() - width) / 2;
}

static int button_rect(int index, int count, int first_y, int *out_x, int *out_y, int *out_w, int *out_h)
{
    (void) count;
    int x = button_x(GUI_BUTTON_WIDTH);
    int y = first_y + index * GUI_BUTTON_STEP;
    if (out_x != NULL) *out_x = x;
    if (out_y != NULL) *out_y = y;
    if (out_w != NULL) *out_w = GUI_BUTTON_WIDTH;
    if (out_h != NULL) *out_h = GUI_BUTTON_HEIGHT;
    return 1;
}

static int in_rect(int px, int py, int x, int y, int width, int height)
{
    return px >= x && py >= y && px < x + width && py < y + height;
}

static LIBMATTI_UI_Texture *language_icon_texture;
static LIBMATTI_UI_Texture *accessibility_icon_texture;

static void ensure_assets(void)
{
    if (menu_assets_loaded)
        return;
    menu_assets_loaded = 1;

    const char *assets = getenv("MATTI_ASSETS_DIR");
    if (assets != NULL && assets[0] != '\0')
        LIBMATTI_UI_Texture_SetAssetRoot(assets);

    widgets_texture = LIBMATTI_UI_Texture_Load("gui/widgets.png");
    dirt_texture = LIBMATTI_UI_Texture_Load("gui/options_background.png");
    logo_texture = LIBMATTI_UI_Texture_Load("gui/title/minecraft.png");
    edition_texture = LIBMATTI_UI_Texture_Load("gui/title/edition.png");
    button_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/button.png");
    button_highlighted_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/button_highlighted.png");
    button_disabled_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/button_disabled.png");
    text_field_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/text_field.png");
    text_field_highlighted_texture =
        LIBMATTI_UI_Texture_Load("gui/sprites/widget/text_field_highlighted.png");
    language_icon_texture = LIBMATTI_UI_Texture_Load("gui/sprites/icon/language.png");
    accessibility_icon_texture = LIBMATTI_UI_Texture_Load("gui/sprites/icon/accessibility.png");
    scroller_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/scroller.png");
    scroller_background_texture =
        LIBMATTI_UI_Texture_Load("gui/sprites/widget/scroller_background.png");
    menu_background_texture = LIBMATTI_UI_Texture_Load("gui/menu_background.png");
    menu_list_background_texture = LIBMATTI_UI_Texture_Load("gui/menu_list_background.png");
    header_separator_texture = LIBMATTI_UI_Texture_Load("gui/header_separator.png");
    footer_separator_texture = LIBMATTI_UI_Texture_Load("gui/footer_separator.png");
    tab_header_texture = LIBMATTI_UI_Texture_Load("gui/tab_header_background.png");
    tab_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/tab.png");
    tab_selected_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/tab_selected.png");
    tab_highlighted_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/tab_highlighted.png");
    tab_selected_highlighted_texture =
        LIBMATTI_UI_Texture_Load("gui/sprites/widget/tab_selected_highlighted.png");
    world_icon_texture = LIBMATTI_UI_Texture_Load("misc/unknown_server.png");
    for (int i = 0; i < 6; i++)
    {
        char name[64];
        snprintf(name, sizeof(name), "gui/title/background/panorama_%d.png", i);
        panorama[i] = LIBMATTI_UI_Texture_Load(name);
    }
}

void LIBMATTI_UI_PreloadAssets(void)
{
    ensure_assets();
}

static void fill_gui_rect(int x, int y, int width, int height, uint32_t argb)
{
    int gui = LIBMATTI_UI_GuiScale();
    LIBMATTI_UI_FillRect(x * gui, y * gui, width * gui, height * gui, argb);
}

static void blend_gui_rect(int x, int y, int width, int height, uint32_t argb)
{
    int gui = LIBMATTI_UI_GuiScale();
    LIBMATTI_UI_FillRectBlend(x * gui, y * gui, width * gui, height * gui, argb);
}

// Java: GuiGraphics.blitSprite with a nine_slice mcmeta - the corners keep
// their sprite pixels, the edges and the centre stretch to the target size.
static void draw_nine_slice(const LIBMATTI_UI_Texture *texture, int x, int y, int width,
                            int height, int border)
{
    if (texture == NULL || texture->pixels == NULL || width <= 0 || height <= 0)
        return;
    int gui = LIBMATTI_UI_GuiScale();
    int tw = texture->width;
    int th = texture->height;
    int px = x * gui, py = y * gui, pw = width * gui, ph = height * gui;
    int bp = border * gui;
    if (bp * 2 > pw) bp = pw / 2;
    if (bp * 2 > ph) bp = ph / 2;
    if (border * 2 >= tw || border * 2 >= th || bp <= 0)
    {
        LIBMATTI_UI_DrawTextureRegion(texture, px, py, pw, ph, 0, 0, tw, th, 0xFFFFFFFFu);
        return;
    }

    int middle_w = pw - bp * 2;
    int middle_h = ph - bp * 2;
    int source_middle_w = tw - border * 2;
    int source_middle_h = th - border * 2;

    for (int row = 0; row < 3; row++)
    {
        int source_y = row == 0 ? 0 : (row == 1 ? border : th - border);
        int source_h = row == 1 ? source_middle_h : border;
        int dest_y = row == 0 ? py : (row == 1 ? py + bp : py + ph - bp);
        int dest_h = row == 1 ? middle_h : bp;
        if (dest_h <= 0)
            continue;
        for (int column = 0; column < 3; column++)
        {
            int source_x = column == 0 ? 0 : (column == 1 ? border : tw - border);
            int source_w = column == 1 ? source_middle_w : border;
            int dest_x = column == 0 ? px : (column == 1 ? px + bp : px + pw - bp);
            int dest_w = column == 1 ? middle_w : bp;
            if (dest_w <= 0)
                continue;
            LIBMATTI_UI_DrawTextureRegion(texture, dest_x, dest_y, dest_w, dest_h, source_x, source_y,
                                          source_w, source_h, 0xFFFFFFFFu);
        }
    }
}

static void draw_texture_gui(const LIBMATTI_UI_Texture *texture, int x, int y, int width, int height)
{
    if (texture == NULL || texture->pixels == NULL)
        return;
    int gui = LIBMATTI_UI_GuiScale();
    LIBMATTI_UI_DrawTextureRegion(texture, x * gui, y * gui, width * gui, height * gui, 0, 0,
                                  texture->width, texture->height, 0xFFFFFFFFu);
}

static int world_name_matches(const char *name, const char *query)
{
    size_t query_length = strlen(query);
    if (query_length == 0)
        return 1;
    for (const char *start = name; *start != '\0'; start++)
    {
        size_t matched = 0;
        while (matched < query_length && start[matched] != '\0'
               && tolower((unsigned char) start[matched]) == tolower((unsigned char) query[matched]))
            matched++;
        if (matched == query_length)
            return 1;
    }
    return 0;
}

static int select_position_of(int world_index)
{
    for (int i = 0; i < select_filter_count; i++)
    {
        if (select_filter[i] == world_index)
            return i;
    }
    return -1;
}

static void select_rebuild_filter(void)
{
    select_filter_count = 0;
    for (int i = 0; i < world_count; i++)
    {
        if (world_name_matches(worlds[i].name, select_search))
            select_filter[select_filter_count++] = i;
    }
    if (select_position_of(world_selected) < 0)
        world_selected = -1;
}

static void format_world_date(long long timestamp, char *out, size_t out_size)
{
    out[0] = '\0';
    if (timestamp <= 0)
        return;
    time_t value = (time_t) timestamp;
    struct tm broken_down;
#if defined(_WIN32)
    struct tm *local = localtime(&value);
    if (local == NULL)
        return;
    broken_down = *local;
#else
    if (localtime_r(&value, &broken_down) == NULL)
        return;
#endif
    // Java: FormatStyle.SHORT for en_US - no leading zero on month/day.
    snprintf(out, out_size, "%d/%d/%02d", broken_down.tm_mon + 1, broken_down.tm_mday,
             (broken_down.tm_year + 1900) % 100);
}

static const char *game_mode_name(int mode)
{
    switch (mode)
    {
        case 1: return "Creative";
        case 2: return "Hardcore";
        default: return "Survival";
    }
}

static const char *difficulty_name(int difficulty)
{
    switch (difficulty)
    {
        case 0: return "Peaceful";
        case 1: return "Easy";
        case 3: return "Hard";
        default: return "Normal";
    }
}

static const char *world_type_name(int world_type)
{
    return world_type == 1 ? "Superflat" : "Normal";
}

// Java: the level stem's seed is stored with the world. The hash keeps old
// metadata reproducible; new worlds mix in the creation time.
static long long world_seed_from_name(const char *name)
{
    unsigned long long hash = 1469598103934665603ULL;
    for (const unsigned char *read = (const unsigned char *) name; read != NULL && *read != '\0'; read++)
    {
        hash ^= (unsigned long long) *read;
        hash *= 1099511628211ULL;
    }
    return (long long) hash;
}

static long long world_seed_for_new(const char *name)
{
    // New worlds must never reuse the seed of the previous one. The old
    // implementation folded in time(NULL), so two worlds created in the same
    // second received the same seed (and looked identical). Use nanoseconds
    // plus a process-local counter so every Create New World click is unique.
    struct timespec now;
    unsigned long long stamp = 0;
#ifdef CLOCK_REALTIME
    if (clock_gettime(CLOCK_REALTIME, &now) == 0)
        stamp = (unsigned long long) now.tv_sec * 1000000000ULL
                + (unsigned long long) now.tv_nsec;
#endif
    if (stamp == 0)
        stamp = (unsigned long long) time(NULL) * 1000000000ULL
                + (unsigned long long) clock();
    static unsigned long long sequence;
    sequence++;

    unsigned long long hash = (unsigned long long) world_seed_from_name(name);
    hash ^= stamp;
    hash ^= sequence * 0x9E3779B97F4A7C15ULL;
    hash ^= (unsigned long long) (uintptr_t) name;
    hash ^= hash >> 33;
    hash *= 0xFF51AFD7ED558CCDULL;
    hash ^= hash >> 33;
    hash *= 0xC4CEB9FE1A85EC53ULL;
    hash ^= hash >> 33;
    return (long long) hash;
}

static void sanitize_world_name(char *name)
{
    char *write = name;
    for (const char *read = name; *read != '\0'; read++)
    {
        unsigned char character = (unsigned char) *read;
        if (character >= 32 && character < 127)
            *write++ = (char) character;
    }
    *write = '\0';

    char *start = name;
    while (*start == ' ')
        start++;
    if (start != name)
        memmove(name, start, strlen(start) + 1);
    size_t length = strlen(name);
    while (length > 0 && name[length - 1] == ' ')
        name[--length] = '\0';
    if (length > WORLD_NAME_MAX)
        name[WORLD_NAME_MAX] = '\0';
}

static const char *world_index_path(void)
{
    static char path[1024];
    char saves[1024];
    const char *base = getenv("MATTI_GAME_DIR");
    if (base == NULL || base[0] == '\0')
        base = ".";
    snprintf(saves, sizeof(saves), "%s/saves", base);
    MATTI_MKDIR(saves);
    snprintf(path, sizeof(path), "%s/worlds.tsv", saves);
    return path;
}

static void world_store_sort(void)
{
    for (int i = 1; i < world_count; i++)
    {
        WorldEntry key = worlds[i];
        int j = i - 1;
        while (j >= 0 && (worlds[j].last_played < key.last_played
                          || (worlds[j].last_played == key.last_played
                              && strcmp(worlds[j].name, key.name) > 0)))
        {
            worlds[j + 1] = worlds[j];
            j--;
        }
        worlds[j + 1] = key;
    }
}

static void world_store_save(void)
{
    FILE *file = fopen(world_index_path(), "w");
    if (file == NULL)
        return;
    for (int i = 0; i < world_count; i++)
    {
        fprintf(file, "%s\t%d\t%d\t%d\t%lld\t%d\t%lld\n", worlds[i].name, worlds[i].game_mode,
                worlds[i].difficulty, worlds[i].cheats, worlds[i].last_played, worlds[i].world_type,
                worlds[i].seed);
    }
    fclose(file);
}

static void world_store_load(void)
{
    world_count = 0;
    world_selected = -1;
    world_scroll = 0;
    FILE *file = fopen(world_index_path(), "r");
    if (file == NULL)
        return;

    char line[256];
    while (world_count < WORLD_MAX_ENTRIES && fgets(line, sizeof(line), file) != NULL)
    {
        char *save = NULL;
        char *name = strtok_r(line, "\t\r\n", &save);
        char *mode = strtok_r(NULL, "\t\r\n", &save);
        char *difficulty = strtok_r(NULL, "\t\r\n", &save);
        char *cheats = strtok_r(NULL, "\t\r\n", &save);
        char *played = strtok_r(NULL, "\t\r\n", &save);
        char *world_type = strtok_r(NULL, "\t\r\n", &save);
        char *seed = strtok_r(NULL, "\t\r\n", &save);
        if (name == NULL || name[0] == '\0' || mode == NULL || difficulty == NULL || cheats == NULL)
            continue;

        WorldEntry *entry = &worlds[world_count++];
        snprintf(entry->name, sizeof(entry->name), "%s", name);
        sanitize_world_name(entry->name);
        if (entry->name[0] == '\0')
        {
            world_count--;
            continue;
        }
        entry->game_mode = atoi(mode);
        entry->difficulty = atoi(difficulty);
        entry->cheats = atoi(cheats);
        entry->world_type = world_type != NULL ? atoi(world_type) : 0;
        entry->seed = seed != NULL ? atoll(seed) : world_seed_from_name(entry->name);
        entry->last_played = played != NULL ? atoll(played) : 0;
    }
    fclose(file);
    world_store_sort();
}

static int world_store_find(const char *name)
{
    for (int i = 0; i < world_count; i++)
    {
        if (strcmp(worlds[i].name, name) == 0)
            return i;
    }
    return -1;
}

static void world_store_mark_played(int index)
{
    if (index < 0 || index >= world_count)
        return;
    worlds[index].last_played = (long long) time(NULL);
    world_store_save();
}

static int world_store_add(const char *name, int mode, int difficulty, int cheats, int world_type,
                           long long seed)
{
    if (world_count >= WORLD_MAX_ENTRIES)
        return -1;
    WorldEntry *entry = &worlds[world_count++];
    snprintf(entry->name, sizeof(entry->name), "%s", name);
    entry->game_mode = mode;
    entry->difficulty = difficulty;
    entry->cheats = cheats;
    entry->world_type = world_type;
    entry->seed = seed;
    entry->last_played = (long long) time(NULL);
    world_store_sort();
    world_selected = world_store_find(name);
    if (world_selected < 0)
        world_selected = 0;
    world_store_mark_played(world_selected);
    return world_selected;
}

static int world_store_update(int index, const char *name, int mode, int difficulty, int cheats,
                              int world_type, long long seed)
{
    if (index < 0 || index >= world_count)
        return -1;
    snprintf(worlds[index].name, sizeof(worlds[index].name), "%s", name);
    worlds[index].game_mode = mode;
    worlds[index].difficulty = difficulty;
    worlds[index].cheats = cheats;
    worlds[index].world_type = world_type;
    worlds[index].seed = seed;
    worlds[index].last_played = (long long) time(NULL);
    world_store_sort();
    world_selected = world_store_find(name);
    if (world_selected < 0)
        world_selected = 0;
    world_store_mark_played(world_selected);
    return world_selected;
}

static void world_store_delete(int index)
{
    if (index < 0 || index >= world_count)
        return;
    for (int i = index; i + 1 < world_count; i++)
        worlds[i] = worlds[i + 1];
    world_count--;
    if (world_selected >= world_count)
        world_selected = world_count > 0 ? world_count - 1 : 0;
    if (world_scroll > world_selected)
        world_scroll = world_selected;
    world_store_save();
}

static int world_store_copy(int index)
{
    if (index < 0 || index >= world_count)
        return -1;
    char copy[64];
    snprintf(copy, sizeof(copy), "%s Copy", worlds[index].name);
    int suffix = 2;
    while (world_store_find(copy) >= 0)
    {
        snprintf(copy, sizeof(copy), "%s Copy %d", worlds[index].name, suffix++);
    }
    return world_store_add(copy, worlds[index].game_mode, worlds[index].difficulty,
                           worlds[index].cheats, worlds[index].world_type, worlds[index].seed);
}

static void select_list_rect(int *x, int *y, int *width, int *height);

static int world_visible_rows(void)
{
    int list_x, list_y, list_w, list_h;
    select_list_rect(&list_x, &list_y, &list_w, &list_h);
    int rows = (list_h - 4) / SELECT_ROW_HEIGHT;
    return rows > 0 ? rows : 1;
}

// Java: HeaderAndFooterLayout(this, 49, 60) - the content list spans the whole
// screen width, the entries sit in the centred 270 px row area.
static void select_list_rect(int *x, int *y, int *width, int *height)
{
    *x = 0;
    *y = SELECT_HEADER_HEIGHT;
    *width = LIBMATTI_UI_GuiWidth();
    *height = LIBMATTI_UI_GuiHeight() - SELECT_HEADER_HEIGHT - SELECT_FOOTER_HEIGHT;
    if (*height < 4)
        *height = 4;
}

static int select_row_left(void)
{
    return LIBMATTI_UI_GuiWidth() / 2 - SELECT_ROW_WIDTH / 2;
}

// Java: the 4-column GridLayout footer. Row 1: Play Selected World (150) +
// Create New World (150) with an 8 px gap and 154 px total inset. Row 2:
// Edit / Delete / Re-Create / Back, 71 px wide with 8 px gaps.
static void select_footer_rect(int which, int *x, int *y, int *width, int *height)
{
    int center = LIBMATTI_UI_GuiWidth() / 2;
    if (which < 2)
    {
        *width = 150;
        *height = 20;
        *x = center - 154 + which * 158;
        *y = LIBMATTI_UI_GuiHeight() - 52;
    }
    else
    {
        *width = 71;
        *height = 20;
        *x = center - 154 + (which - 2) * 79;
        *y = LIBMATTI_UI_GuiHeight() - 28;
    }
}

static void ensure_world_visible(void)
{
    int rows = world_visible_rows();
    int position = select_position_of(world_selected);
    if (position >= 0)
    {
        if (position < world_scroll)
            world_scroll = position;
        if (position >= world_scroll + rows)
            world_scroll = position - rows + 1;
    }
    if (world_scroll < 0)
        world_scroll = 0;
    int maximum = select_filter_count - rows;
    if (maximum < 0)
        maximum = 0;
    if (world_scroll > maximum)
        world_scroll = maximum;
}

static void draw_world_icon(int x, int y)
{
    // Java: FaviconTexture.forWorld - worlds without an icon.png fall back to
    // the vanilla unknown_server texture, scaled to the 32x32 slot.
    if (world_icon_texture != NULL)
    {
        draw_texture_gui(world_icon_texture, x, y, 32, 32);
        return;
    }
    fill_gui_rect(x, y, 32, 32, 0xFF7FB4E8);
    fill_gui_rect(x, y + 12, 32, 6, 0xFF5A9E3E);
    fill_gui_rect(x, y + 18, 32, 14, 0xFF6B4F32);
}

static void draw_text_field(int x, int y, int width, int height, const char *text, int focused,
                            double time)
{
    int gui = LIBMATTI_UI_GuiScale();
    const LIBMATTI_UI_Texture *sprite = focused ? text_field_highlighted_texture : text_field_texture;
    if (sprite != NULL)
        draw_nine_slice(sprite, x, y, width, height, 1);
    else
    {
        fill_gui_rect(x, y, width, height, 0xFF000000);
        fill_gui_rect(x, y, width, 1, focused ? 0xFFFFFFFFu : 0xFFA0A0A0u);
        fill_gui_rect(x, y + height - 1, width, 1, focused ? 0xFFFFFFFFu : 0xFFA0A0A0u);
        fill_gui_rect(x, y, 1, height, 0xFFFFFFFFu);
        fill_gui_rect(x + width - 1, y, 1, height, 0xFFFFFFFFu);
    }

    const char *shown = text;
    int available = (width - 8) * gui;
    while (*shown != '\0' && LIBMATTI_UI_TextWidth(shown, gui) > available)
        shown++;
    LIBMATTI_UI_DrawLabel(shown, x + 4, y + 6, GUI_TEXT_WHITE, 1, 1);

    if (focused && ((int) (time * 2.0) & 1) == 0)
    {
        int cursor = x + 4 + LIBMATTI_UI_TextWidth(shown, gui) / gui;
        fill_gui_rect(cursor, y + 4, 1, 12, 0xFFD0D0D0u);
    }
}

static void draw_select_search(double time)
{
    int gui = LIBMATTI_UI_GuiScale();
    int x = LIBMATTI_UI_GuiWidth() / 2 - 100;
    int y = 22;
    const LIBMATTI_UI_Texture *sprite =
        select_search_focused ? text_field_highlighted_texture : text_field_texture;
    if (sprite != NULL)
        draw_nine_slice(sprite, x, y, 200, 20, 1);
    else
        draw_text_field(x, y, 200, 20, select_search, select_search_focused, time);

    if (select_search[0] == '\0')
    {
        LIBMATTI_UI_DrawLabel("Search...", x + 4, y + 6, 0xFF808080u, 1, 1);
        if (select_search_focused && ((int) (time * 2.0) & 1) == 0)
            fill_gui_rect(x + 4, y + 4, 1, 12, 0xFFD0D0D0u);
        return;
    }

    const char *shown = select_search;
    int available = 192 * gui;
    while (*shown != '\0' && LIBMATTI_UI_TextWidth(shown, gui) > available)
        shown++;
    LIBMATTI_UI_DrawLabel(shown, x + 4, y + 6, GUI_TEXT_WHITE, 1, 1);
    if (select_search_focused && ((int) (time * 2.0) & 1) == 0)
    {
        int cursor = x + 4 + LIBMATTI_UI_TextWidth(shown, gui) / gui;
        fill_gui_rect(cursor, y + 4, 1, 12, 0xFFD0D0D0u);
    }
}

static void open_create_screen(int edit_index)
{
    editing_world = edit_index;
    if (edit_index >= 0 && edit_index < world_count)
    {
        snprintf(create_name, sizeof(create_name), "%s", worlds[edit_index].name);
        create_game_mode = worlds[edit_index].game_mode;
        create_difficulty = worlds[edit_index].difficulty;
        create_cheats = worlds[edit_index].cheats;
        create_world_type = worlds[edit_index].world_type;
        create_seed = worlds[edit_index].seed;
    }
    else
    {
        snprintf(create_name, sizeof(create_name), "New World");
        create_game_mode = 0;
        create_difficulty = 2;
        create_cheats = 0;
        create_world_type = 0;
        create_seed = world_seed_for_new(create_name);
    }
    create_error[0] = '\0';
    create_focused = 1;
    create_seed_focused = 0;
    create_name_selected = 0;
    create_seed_selected = 0;
    create_tab = 0;
    create_generate_structures = 1;
    create_bonus_chest = 0;
    snprintf(create_seed_text, sizeof(create_seed_text), "%lld", create_seed);
    memset(text_key_down, 0, sizeof(text_key_down));
    memset(text_key_next, 0, sizeof(text_key_next));
    screen = LIBMATTI_UI_SCREEN_CREATE_WORLD;
}

static void launch_world(int index)
{
    if (index < 0 || index >= world_count)
        return;
    world_selected = index;
    world_store_mark_played(index);
    screen = LIBMATTI_UI_SCREEN_WORLD;
}

static void create_submit(void)
{
    sanitize_world_name(create_name);
    if (create_name[0] == '\0')
    {
        snprintf(create_error, sizeof(create_error), "Enter a world name");
        create_focused = 1;
        return;
    }

    char *seed_end = NULL;
    long long seed = strtoll(create_seed_text, &seed_end, 10);
    if (create_seed_text[0] == '\0' || seed_end == NULL || *seed_end != '\0')
        seed = world_seed_for_new(create_name);
    create_seed = seed;

    int existing = world_store_find(create_name);
    if (existing >= 0 && existing != editing_world)
    {
        snprintf(create_error, sizeof(create_error), "A world with that name already exists");
        create_focused = 1;
        return;
    }

    int index;
    if (editing_world >= 0)
        index = world_store_update(editing_world, create_name, create_game_mode, create_difficulty,
                                   create_cheats, create_world_type, create_seed);
    else
        index = world_store_add(create_name, create_game_mode, create_difficulty, create_cheats,
                                create_world_type, create_seed);
    if (index < 0)
    {
        snprintf(create_error, sizeof(create_error), "The world list is full");
        return;
    }
    launch_world(index);
}

static int text_key_event(int key, double now)
{
    int down = LIBMATTI_UI_KeyDown(key);
    if (down && !text_key_down[key])
    {
        text_key_down[key] = 1;
        text_key_next[key] = now + 0.40;
        return 1;
    }
    if (down && text_key_down[key] && now >= text_key_next[key])
    {
        text_key_next[key] = now + 0.05;
        return 1;
    }
    if (!down)
        text_key_down[key] = 0;
    return 0;
}

static void append_text_character(char *buffer, size_t maximum, char character)
{
    size_t length = strlen(buffer);
    if (length >= maximum)
        return;
    buffer[length] = character;
    buffer[length + 1] = '\0';
}

// Selecting all text is a logical selection: the next printable key or
// backspace replaces the complete field, exactly like the vanilla EditBox.
static void replace_selected_text(char *buffer, int *selected)
{
    if (*selected)
    {
        buffer[0] = '\0';
        *selected = 0;
    }
}

static void text_input_update(double now)
{
    if (!create_focused && !create_seed_focused)
        return;

    char *buffer = create_seed_focused ? create_seed_text : create_name;
    size_t maximum = create_seed_focused ? sizeof(create_seed_text) - 1 : WORLD_NAME_MAX;
    int *selected = create_seed_focused ? &create_seed_selected : &create_name_selected;
    int shift = LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_LEFT_SHIFT)
                || LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_RIGHT_SHIFT);
    int control = LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_LEFT_CONTROL)
                  || LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_RIGHT_CONTROL);

    // Ctrl+A (GLFW key A); keep it out of the normal character path.
    if (control && text_key_event('A', now))
    {
        *selected = buffer[0] != '\0';
        return;
    }

    if (!create_seed_focused)
    {
        for (int key = 'A'; key <= 'Z'; key++)
        {
            if (text_key_event(key, now))
            {
                replace_selected_text(buffer, selected);
                append_text_character(buffer, maximum, (char) (shift ? key : key + ('a' - 'A')));
            }
        }
        if (text_key_event(32, now))
        {
            replace_selected_text(buffer, selected);
            append_text_character(buffer, maximum, ' ');
        }
        if (text_key_event(45, now))
        {
            replace_selected_text(buffer, selected);
            append_text_character(buffer, maximum, shift ? '_' : '-');
        }
        if (text_key_event(46, now))
        {
            replace_selected_text(buffer, selected);
            append_text_character(buffer, maximum, '.');
        }
        if (text_key_event(39, now))
        {
            replace_selected_text(buffer, selected);
            append_text_character(buffer, maximum, '\'');
        }
    }
    else if (text_key_event(45, now))
    {
        replace_selected_text(buffer, selected);
        append_text_character(buffer, maximum, '-');
    }

    for (int key = '0'; key <= '9'; key++)
    {
        if (text_key_event(key, now))
        {
            replace_selected_text(buffer, selected);
            append_text_character(buffer, maximum, (char) key);
        }
    }

    if (text_key_event(LIBMATTI_UI_KEY_BACKSPACE, now) || text_key_event(LIBMATTI_UI_KEY_DELETE, now))
    {
        if (*selected)
        {
            buffer[0] = '\0';
            *selected = 0;
        }
        else
        {
            size_t length = strlen(buffer);
            if (length > 0)
                buffer[length - 1] = '\0';
        }
    }
    if (text_key_event(LIBMATTI_UI_KEY_ENTER, now))
        create_submit();
}






void LIBMATTI_UI_DrawLabel(const char *text, int x, int y, uint32_t argb, int scale, int shadow)
{
    int gui = LIBMATTI_UI_GuiScale();
    int text_scale = (scale < 1 ? 1 : scale) * gui;
    LIBMATTI_UI_DrawText(text, x * gui, y * gui, argb, text_scale, shadow);
}

void LIBMATTI_UI_DrawLabelCentered(const char *text, int y, uint32_t argb, int scale, int shadow)
{
    int gui = LIBMATTI_UI_GuiScale();
    int text_scale = (scale < 1 ? 1 : scale) * gui;
    int width = LIBMATTI_UI_TextWidth(text, text_scale);
    LIBMATTI_UI_DrawText(text, (LIBMATTI_UI_GuiWidth() * gui - width) / 2, y * gui, argb, text_scale,
                         shadow);
}

void LIBMATTI_UI_DrawButton(int x, int y, int width, int height, const char *label, int hovered, int enabled)
{
    int gui = LIBMATTI_UI_GuiScale();
    ensure_assets();

    const LIBMATTI_UI_Texture *sprite =
        !enabled ? button_disabled_texture : (hovered ? button_highlighted_texture : button_texture);
    if (sprite == NULL)
        sprite = widgets_texture;
    if (sprite != NULL)
    {
        if (sprite == widgets_texture)
        {
            int sprite_y = !enabled ? WIDGETS_DISABLED_Y : hovered ? WIDGETS_HOVER_Y : WIDGETS_NORMAL_Y;
            LIBMATTI_UI_DrawTextureRegion(widgets_texture, x * gui, y * gui, width * gui, height * gui, 0,
                                          sprite_y, WIDGETS_BUTTON_WIDTH, WIDGETS_BUTTON_HEIGHT,
                                          0xFFFFFFFFu);
        }
        else
        {
            draw_nine_slice(sprite, x, y, width, height, 3);
        }
    }
    else
    {
        LIBMATTI_UI_FillRect(x * gui, y * gui, width * gui, height * gui, enabled ? 0xFF6E6E6Eu : 0xFF3E3E3Eu);
    }

    int text_width = LIBMATTI_UI_TextWidth(label, gui);
    LIBMATTI_UI_DrawText(label, x * gui + (width * gui - text_width) / 2,
                         y * gui + (height * gui - 8 * gui) / 2, enabled ? GUI_TEXT_WHITE : GUI_TEXT_GRAY,
                         gui, 1);
}

void LIBMATTI_UI_DrawButtonCentered(int y, int width, const char *label, int hovered, int enabled)
{
    LIBMATTI_UI_DrawButton(button_x(width), y, width, GUI_BUTTON_HEIGHT, label, hovered, enabled);
}

// The dirt background and its darkening gradient are static for a given
// window size and GUI scale. Rendering the tiled texture + gradient per frame
// was the single most expensive part of every non-title screen, so the result
// is cached and blitted as one buffer.
static uint32_t *menu_background_cache = NULL;
static int menu_background_width = 0;
static int menu_background_height = 0;
static int menu_background_gui = 0;

static inline unsigned int menu_div255(unsigned int value)
{
    return (value + (value >> 8) + 1u) >> 8;
}

static void build_menu_background(uint32_t *dest, int width, int height, int gui)
{
    if (dirt_texture != NULL && dirt_texture->pixels != NULL)
    {
        int tile = 32 * (gui > 0 ? gui : 1);
        int texture_width = dirt_texture->width;
        int texture_height = dirt_texture->height;
        for (int y = 0; y < height; y++)
        {
            int source_y = (y % tile) * texture_height / tile;
            if (source_y >= texture_height)
                source_y = texture_height - 1;
            const uint32_t *source_row = dirt_texture->pixels + (size_t) source_y * (size_t) texture_width;
            uint32_t *dest_row = dest + (size_t) y * (size_t) width;
            for (int x = 0; x < width; x++)
            {
                int source_x = (x % tile) * texture_width / tile;
                if (source_x >= texture_width)
                    source_x = texture_width - 1;
                dest_row[x] = source_row[source_x];
            }
        }
    }
    else
    {
        size_t count = (size_t) width * (size_t) height;
        for (size_t i = 0; i < count; i++)
            dest[i] = 0xFF2B2119u;
    }

    // Java: Screen.renderMenuBackground - the 16x16 menu_background sprite is
    // stretched over the whole screen on top of the tiled dirt.
    if (menu_background_texture != NULL && menu_background_texture->pixels != NULL)
    {
        int texture_width = menu_background_texture->width;
        int texture_height = menu_background_texture->height;
        for (int y = 0; y < height; y++)
        {
            int source_y = y * texture_height / (height > 0 ? height : 1);
            if (source_y >= texture_height)
                source_y = texture_height - 1;
            const uint32_t *source_row =
                menu_background_texture->pixels + (size_t) source_y * (size_t) texture_width;
            uint32_t *dest_row = dest + (size_t) y * (size_t) width;
            for (int x = 0; x < width; x++)
            {
                int source_x = x * texture_width / (width > 0 ? width : 1);
                if (source_x >= texture_width)
                    source_x = texture_width - 1;
                uint32_t overlay = source_row[source_x];
                unsigned int alpha = (overlay >> 24) & 0xFFu;
                if (alpha == 0)
                    continue;
                uint32_t pixel = dest_row[x];
                unsigned int inverse = 255u - alpha;
                unsigned int red = menu_div255(((overlay >> 16) & 0xFFu) * alpha
                                               + ((pixel >> 16) & 0xFFu) * inverse);
                unsigned int green = menu_div255(((overlay >> 8) & 0xFFu) * alpha
                                                 + ((pixel >> 8) & 0xFFu) * inverse);
                unsigned int blue = menu_div255((overlay & 0xFFu) * alpha
                                                + (pixel & 0xFFu) * inverse);
                dest_row[x] = 0xFF000000u | red << 16 | green << 8 | blue;
            }
        }
    }
    else
    {
        // Fallback: the 4 px gradient bands from the vanilla background overlay.
        for (int y = 0; y < height; y += 4)
        {
            unsigned int alpha = (unsigned int) (0x70 - 0x40 * y / (height > 0 ? height : 1));
            unsigned int inverse = 255u - alpha;
            unsigned int rows = (unsigned int) (height - y < 4 ? height - y : 4);
            for (unsigned int row = 0; row < rows; row++)
            {
                uint32_t *dest_row = dest + (size_t) (y + (int) row) * (size_t) width;
                for (int x = 0; x < width; x++)
                {
                    uint32_t pixel = dest_row[x];
                    unsigned int red = menu_div255(((pixel >> 16) & 0xFFu) * inverse);
                    unsigned int green = menu_div255(((pixel >> 8) & 0xFFu) * inverse);
                    unsigned int blue = menu_div255((pixel & 0xFFu) * inverse);
                    dest_row[x] = 0xFF000000u | red << 16 | green << 8 | blue;
                }
            }
        }
    }
}

void LIBMATTI_UI_DrawMenuBackground(void)
{
    ensure_assets();
    int gui = LIBMATTI_UI_GuiScale();
    int width = LIBMATTI_UI_WindowWidth();
    int height = LIBMATTI_UI_WindowHeight();
    if (width <= 0 || height <= 0)
        return;

    if (menu_background_cache == NULL || menu_background_width != width || menu_background_height != height
        || menu_background_gui != gui)
    {
        uint32_t *grown = realloc(menu_background_cache, (size_t) width * (size_t) height * sizeof(uint32_t));
        if (grown == NULL)
        {
            LIBMATTI_UI_Clear(0xFF2B2119u);
            return;
        }
        menu_background_cache = grown;
        menu_background_width = width;
        menu_background_height = height;
        menu_background_gui = gui;
        build_menu_background(menu_background_cache, width, height, gui);
    }

    LIBMATTI_UI_DrawImage(menu_background_cache, width, height);
}





// The panorama is a six-face cubemap raycast. Computing it per displayed
// pixel every frame was the dominant cost of the title screen (~8 ms at
// 854x480 and ~18 ms at 1280x720). The cubemap rotates at 2 deg/s, so the
// projection is sampled into a reduced-resolution buffer and refreshed at
// 8 Hz; frames in between blit the cached full-size image. The upscale is
// bilinear so the low-res source does not show stair-stepped cube edges.
#define PANORAMA_MAX_WIDTH 640
#define PANORAMA_REFRESH_SECONDS (1.0 / 8.0)

static uint32_t *panorama_cache = NULL;
static uint32_t *panorama_source = NULL;
static int panorama_cache_width = 0;
static int panorama_cache_height = 0;
static int panorama_source_width = 0;
static int panorama_source_height = 0;
static double panorama_last_time = -1.0;

static void render_panorama_source(uint32_t *dest, int width, int height, double time)
{
    const float fov = 85.0f * (float) M_PI / 180.0f;
    const float pitch = 10.0f * (float) M_PI / 180.0f;
    const float yaw = (float) (time * 2.0 * M_PI / 180.0);
    const float tan_half = tanf(fov * 0.5f);
    const float aspect = (float) width / (float) height;
    const float cp = cosf(pitch), sp = sinf(pitch);
    const float cy = cosf(yaw), sy = sinf(yaw);

    for (int y = 0; y < height; y++)
    {
        float ndy = (1.0f - 2.0f * ((float) y + 0.5f) / (float) height) * tan_half;
        uint32_t *row = dest + (size_t) y * (size_t) width;
        for (int x = 0; x < width; x++)
        {
            float ndx = (2.0f * ((float) x + 0.5f) / (float) width - 1.0f) * tan_half * aspect;

            float dx = ndx, dy = ndy, dz = -1.0f;
            float dy1 = dy * cp - dz * sp;
            float dz1 = dy * sp + dz * cp;
            float dx2 = dx * cy + dz1 * sy;
            float dz2 = -dx * sy + dz1 * cy;

            float ax = fabsf(dx2), ay = fabsf(dy1), az = fabsf(dz2);
            int face;
            float u, v;
            if (ay >= ax && ay >= az)
            {
                face = dy1 > 0.0f ? 4 : 5;
                u = dx2 / ay;
                v = dz2 / ay;
            }
            else if (ax >= az)
            {
                face = dx2 > 0.0f ? 1 : 3;
                u = dz2 / ax;
                v = dy1 / ax;
            }
            else
            {
                face = dz2 > 0.0f ? 0 : 2;
                u = dx2 / az;
                v = dy1 / az;
            }

            u = (u + 1.0f) * 0.5f;
            v = (v + 1.0f) * 0.5f;
            if (face == 1 || face == 2 || face == 4)
                u = 1.0f - u;
            if (face == 2 || face == 3 || face == 5)
                v = 1.0f - v;
            if (u < 0.0f) u = 0.0f;
            if (u > 0.999999f) u = 0.999999f;
            if (v < 0.0f) v = 0.0f;
            if (v > 0.999999f) v = 0.999999f;

            const LIBMATTI_UI_Texture *texture = panorama[face];
            int tx = (int) (u * (float) texture->width);
            int ty = (int) (v * (float) texture->height);
            row[x] = texture->pixels[ty * texture->width + tx] | 0xFF000000u;
        }
    }
}

static void upscale_panorama(uint32_t *dest, int dest_width, int dest_height,
                             const uint32_t *source, int source_width, int source_height)
{
    // 16.16 fixed-point coordinates; enough precision for a 2x upscale.
    for (int y = 0; y < dest_height; y++)
    {
        int fixed_y = (int) ((((long long) y * 2 + 1) * source_height << 15) / dest_height - (1 << 15));
        if (fixed_y < 0)
            fixed_y = 0;
        int y0 = fixed_y >> 16;
        int weight_y = fixed_y & 0xFFFF;
        if (y0 >= source_height - 1)
        {
            y0 = source_height - 1;
            weight_y = 0;
        }
        const uint32_t *row0 = source + (size_t) y0 * (size_t) source_width;
        const uint32_t *row1 = source + (size_t) (y0 + 1 < source_height ? y0 + 1 : y0) * (size_t) source_width;
        uint32_t *dest_row = dest + (size_t) y * (size_t) dest_width;

        for (int x = 0; x < dest_width; x++)
        {
            int fixed_x = (int) ((((long long) x * 2 + 1) * source_width << 15) / dest_width - (1 << 15));
            if (fixed_x < 0)
                fixed_x = 0;
            int x0 = fixed_x >> 16;
            int weight_x = fixed_x & 0xFFFF;
            if (x0 >= source_width - 1)
            {
                x0 = source_width - 1;
                weight_x = 0;
            }
            int x1 = x0 + 1 < source_width ? x0 + 1 : x0;

            uint32_t p00 = row0[x0], p10 = row0[x1], p01 = row1[x0], p11 = row1[x1];
            unsigned int inv_x = 0x10000u - (unsigned int) weight_x;
            unsigned int inv_y = 0x10000u - (unsigned int) weight_y;
            unsigned int w00 = inv_x * inv_y >> 16;
            unsigned int w10 = (unsigned int) weight_x * inv_y >> 16;
            unsigned int w01 = inv_x * (unsigned int) weight_y >> 16;
            // The other three weights are truncated; give the remainder to
            // the last tap so the total stays exactly 1.0 and flat colour
            // areas do not drift darker.
            unsigned int w11 = 0x10000u - w00 - w10 - w01;

            unsigned int red = (((p00 >> 16) & 0xFFu) * w00 + ((p10 >> 16) & 0xFFu) * w10
                                + ((p01 >> 16) & 0xFFu) * w01 + ((p11 >> 16) & 0xFFu) * w11) >> 16;
            unsigned int green = (((p00 >> 8) & 0xFFu) * w00 + ((p10 >> 8) & 0xFFu) * w10
                                  + ((p01 >> 8) & 0xFFu) * w01 + ((p11 >> 8) & 0xFFu) * w11) >> 16;
            unsigned int blue = ((p00 & 0xFFu) * w00 + (p10 & 0xFFu) * w10
                                 + (p01 & 0xFFu) * w01 + (p11 & 0xFFu) * w11) >> 16;
            dest_row[x] = 0xFF000000u | red << 16 | green << 8 | blue;
        }
    }
}

void LIBMATTI_UI_DrawPanorama(double time)
{
    ensure_assets();
    int width = LIBMATTI_UI_WindowWidth();
    int height = LIBMATTI_UI_WindowHeight();
    if (width <= 0 || height <= 0)
        return;

    int have_faces = 1;
    for (int i = 0; i < 6; i++)
    {
        if (panorama[i] == NULL)
            have_faces = 0;
    }
    if (!have_faces)
    {
        LIBMATTI_UI_DrawMenuBackground();
        return;
    }

    int source_width = width < PANORAMA_MAX_WIDTH ? width : PANORAMA_MAX_WIDTH;
    int source_height = (int) ((long long) height * source_width / width);
    if (source_height < 1)
        source_height = 1;

    if (panorama_cache == NULL || panorama_cache_width != width || panorama_cache_height != height
        || panorama_source_width != source_width || panorama_source_height != source_height
        || panorama_source == NULL)
    {
        uint32_t *grown = realloc(panorama_cache, (size_t) width * (size_t) height * sizeof(uint32_t));
        if (grown == NULL)
        {
            LIBMATTI_UI_Clear(0xFF000000u);
            return;
        }
        panorama_cache = grown;
        uint32_t *source = realloc(panorama_source,
                                   (size_t) source_width * (size_t) source_height * sizeof(uint32_t));
        if (source == NULL)
        {
            free(panorama_cache);
            panorama_cache = NULL;
            LIBMATTI_UI_Clear(0xFF000000u);
            return;
        }
        panorama_source = source;
        panorama_cache_width = width;
        panorama_cache_height = height;
        panorama_source_width = source_width;
        panorama_source_height = source_height;
        panorama_last_time = -1.0;
    }

    if (panorama_last_time < 0.0 || time < panorama_last_time
        || time - panorama_last_time >= PANORAMA_REFRESH_SECONDS)
    {
        render_panorama_source(panorama_source, source_width, source_height, time);
        upscale_panorama(panorama_cache, width, height, panorama_source, source_width, source_height);
        panorama_last_time = time;
    }

    LIBMATTI_UI_DrawImage(panorama_cache, width, height);
}






// Java: SpriteIconButton - a 20x20 button with the 16x16 language/accessibility
// sprite centred inside it.
static void draw_icon_button(int x, int y, const LIBMATTI_UI_Texture *icon, int hovered)
{
    int gui = LIBMATTI_UI_GuiScale();
    const LIBMATTI_UI_Texture *sprite =
        hovered ? button_highlighted_texture : button_texture;
    if (sprite != NULL)
        draw_nine_slice(sprite, x, y, 20, 20, 3);
    else
        fill_gui_rect(x, y, 20, 20, hovered ? 0xFF8A8A8Au : 0xFF6E6E6Eu);
    if (icon != NULL && icon->pixels != NULL)
        LIBMATTI_UI_DrawTexture(icon, (x + 2) * gui, (y + 2) * gui, 16 * gui, 16 * gui);
}

static void draw_title(double time)
{
    LIBMATTI_UI_DrawPanorama(time);
    int gui = LIBMATTI_UI_GuiScale();
    int width = LIBMATTI_UI_GuiWidth();
    int height = LIBMATTI_UI_GuiHeight();




    if (logo_texture != NULL)
    {
        int logo_w = 256 * gui;
        int logo_h = 44 * gui;
        LIBMATTI_UI_DrawTextureRegion(logo_texture, (LIBMATTI_UI_WindowWidth() - logo_w) / 2, 30 * gui, logo_w, logo_h,
                                      0, 0, logo_texture->width, logo_texture->height * 44 / 64, 0xFFFFFFFFu);
    }
    if (edition_texture != NULL)
    {
        int edition_w = 128 * gui;
        int edition_h = 16 * gui;
        LIBMATTI_UI_DrawTextureRegion(edition_texture, (LIBMATTI_UI_WindowWidth() - edition_w) / 2, (30 + 44 - 7) * gui,
                                      edition_w, edition_h, 0, 0, edition_texture->width, edition_texture->height,
                                      0xFFFFFFFFu);
    }

    int splash_width = LIBMATTI_UI_TextWidth("Also try Matticraft!", gui);
    LIBMATTI_UI_DrawText("Also try Matticraft!", width / 2 * gui + 104 * gui - splash_width / 2, 74 * gui,
                         GUI_TEXT_YELLOW, gui, 1);

    // Java 1.21.11 + NeoForge TitleScreen layout:
    // Singleplayer / Multiplayer / Realms at height/4+32, the Mods button at
    // +72, and the Language / Options / Quit / Accessibility row at +108.
    int first_y = height / 4 + 32;
    const char *labels[3] = {"Singleplayer", "Multiplayer", "Minecraft Realms"};
    for (int i = 0; i < 3; i++)
    {
        int x = button_x(200);
        int y = first_y + i * 24;
        int hovered = in_rect(mouse_gui_x, mouse_gui_y, x, y, 200, 20);
        LIBMATTI_UI_DrawButton(x, y, 200, 20, labels[i], hovered, 1);
    }

    int row_y = first_y + 108;
    LIBMATTI_UI_DrawButton(button_x(200), first_y + 72, 200, 20, "Mods",
                           in_rect(mouse_gui_x, mouse_gui_y, button_x(200), first_y + 72, 200,
                                   20),
                           1);
    draw_icon_button(width / 2 - 124, row_y, language_icon_texture,
                     in_rect(mouse_gui_x, mouse_gui_y, width / 2 - 124, row_y, 20, 20));
    LIBMATTI_UI_DrawButton(width / 2 - 100, row_y, 98, 20, "Options...",
                           in_rect(mouse_gui_x, mouse_gui_y, width / 2 - 100, row_y, 98, 20),
                           1);
    LIBMATTI_UI_DrawButton(width / 2 + 2, row_y, 98, 20, "Quit Game",
                           in_rect(mouse_gui_x, mouse_gui_y, width / 2 + 2, row_y, 98, 20), 1);
    draw_icon_button(width / 2 + 104, row_y, accessibility_icon_texture,
                     in_rect(mouse_gui_x, mouse_gui_y, width / 2 + 104, row_y, 20, 20));

    LIBMATTI_UI_DrawText("Minecraft 1.21.11", 2 * gui, LIBMATTI_UI_WindowHeight() - 10 * gui,
                         GUI_TEXT_WHITE, gui, 1);
    const char *copyright = "Copyright Mojang AB. Do not distribute!";
    int copy_width = LIBMATTI_UI_TextWidth(copyright, gui);
    LIBMATTI_UI_DrawText(copyright, LIBMATTI_UI_WindowWidth() - copy_width - 2 * gui,
                         LIBMATTI_UI_WindowHeight() - 10 * gui, GUI_TEXT_WHITE, gui, 1);
}

// ---------------------------------------------------------------------------
// OptionsScreen (1.21.11): HeaderAndFooterLayout(61, 33), the FOV button and
// "Online..." in the sub header, a 2-column GridLayout of category buttons and
// the Done button in the footer. The category screens are OptionsSubScreen
// lists of 150/310 px widgets (2/1 columns).
// ---------------------------------------------------------------------------
#define OPT_MAX_HITS 128
#define OPTIONS_PAGE_COUNT 10

typedef enum OPT_Kind
{
    OPT_HEADER,
    OPT_CYCLE,
    OPT_TOGGLE,
    OPT_SLIDER,
    OPT_BUTTON
} OPT_Kind;

typedef struct OPT_Row
{
    const char *label;
    OPT_Kind kind;
    int big;
    int *value;
    const char *const *values;
    int value_count;
    int min;
    int max;
    const char *suffix;
    int special; // 1 = GUI scale, 2 = fullscreen
} OPT_Row;

typedef struct OPT_Page
{
    const char *title;
    const OPT_Row *rows;
    int count;
} OPT_Page;

typedef struct OPT_Hit
{
    int x, y, w, h, row;
} OPT_Hit;

static OPT_Hit option_hits[OPT_MAX_HITS];
static int option_hit_count = 0;
static int options_fov = 70;

// ---- Video ----
static int v_graphics = 1, v_rd = 12, v_sd = 12, v_fps = 1, v_vsync = 1, v_gui = 0;
static int v_bright = 50, v_clouds = 2, v_particles = 0, v_mip = 4, v_shadows = 1;
static int v_edist = 100, v_blur = 5, v_cloudrange = 128, v_cutout = 0, v_transp = 0;
static int v_filter = 0, v_aniso = 0, v_weather = 10, v_autosave = 1, v_vignette = 1;
static int v_attack = 0, v_fade = 0, v_biome = 2, v_fullscreen = 0;
static int v_inactivity = 1;
static const char *const values_graphics[] = {"Fast", "Fancy", "Fabulous!"};
static const char *const values_fps[] = {"60", "120", "144", "240", "Unlimited"};
static const char *const values_clouds[] = {"Off", "Fast", "Fancy"};
static const char *const values_particles[] = {"All", "Decreased", "Minimal"};
static const char *const values_attack[] = {"Off", "Crosshair", "Hotbar"};
static const char *const values_filter[] = {"None", "Anisotropic"};
static const char *const values_inactivity[] = {"AFK", "Minimized", "Off"};
static const OPT_Row video_rows[] = {
    {"Display", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Fullscreen", OPT_TOGGLE, 1, &v_fullscreen, NULL, 0, 0, 0, NULL, 2},
    {"GUI Scale", OPT_CYCLE, 0, &v_gui, NULL, 5, 0, 0, NULL, 1},
    {"Brightness", OPT_SLIDER, 0, &v_bright, NULL, 0, 0, 100, "%", 0},
    {"Max Framerate", OPT_CYCLE, 0, &v_fps, values_fps, 5, 0, 0, NULL, 0},
    {"VSync", OPT_TOGGLE, 0, &v_vsync, NULL, 0, 0, 0, NULL, 0},
    {"Quality", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Graphics", OPT_CYCLE, 1, &v_graphics, values_graphics, 3, 0, 0, NULL, 0},
    {"Render Distance", OPT_SLIDER, 0, &v_rd, NULL, 0, 4, 32, "", 0},
    {"Simulation Distance", OPT_SLIDER, 0, &v_sd, NULL, 0, 5, 32, "", 0},
    {"Clouds", OPT_CYCLE, 0, &v_clouds, values_clouds, 3, 0, 0, NULL, 0},
    {"Particles", OPT_CYCLE, 0, &v_particles, values_particles, 3, 0, 0, NULL, 0},
    {"Mipmap Levels", OPT_SLIDER, 0, &v_mip, NULL, 0, 0, 4, "", 0},
    {"Max Anisotropy", OPT_SLIDER, 0, &v_aniso, NULL, 0, 0, 16, "", 0},
    {"Entity Shadows", OPT_TOGGLE, 0, &v_shadows, NULL, 0, 0, 0, NULL, 0},
    {"Entity Distance", OPT_SLIDER, 0, &v_edist, NULL, 0, 50, 500, "%", 0},
    {"Menu Background Blurriness", OPT_SLIDER, 0, &v_blur, NULL, 0, 0, 10, "", 0},
    {"Cloud Range", OPT_SLIDER, 0, &v_cloudrange, NULL, 0, 32, 512, "", 0},
    {"Cutout Leaves", OPT_TOGGLE, 0, &v_cutout, NULL, 0, 0, 0, NULL, 0},
    {"Improved Transparency", OPT_TOGGLE, 0, &v_transp, NULL, 0, 0, 0, NULL, 0},
    {"Texture Filtering", OPT_CYCLE, 0, &v_filter, values_filter, 2, 0, 0, NULL, 0},
    {"Weather Radius", OPT_SLIDER, 0, &v_weather, NULL, 0, 1, 32, "", 0},
    {"Biome Blend", OPT_SLIDER, 0, &v_biome, NULL, 0, 0, 7, "", 0},
    {"Preferences", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Autosave Indicator", OPT_TOGGLE, 0, &v_autosave, NULL, 0, 0, 0, NULL, 0},
    {"Vignette", OPT_TOGGLE, 0, &v_vignette, NULL, 0, 0, 0, NULL, 0},
    {"Attack Indicator", OPT_CYCLE, 0, &v_attack, values_attack, 3, 0, 0, NULL, 0},
    {"Chunk Fade In Time", OPT_SLIDER, 0, &v_fade, NULL, 0, 0, 100, "%", 0},
    {"Inactivity FPS Limit", OPT_CYCLE, 0, &v_inactivity, values_inactivity, 3, 0, 0, NULL, 0},
};

// ---- Sounds ----
static int s_master = 100, s_music = 100, s_jukebox = 100, s_weather = 100, s_blocks = 100;
static int s_hostile = 100, s_friendly = 100, s_players = 100, s_ambient = 100, s_ui = 100;
static int s_subtitles = 0, s_directional = 1;
static const OPT_Row sound_rows[] = {
    {"Master Volume", OPT_SLIDER, 1, &s_master, NULL, 0, 0, 100, "%", 0},
    {"Music", OPT_SLIDER, 0, &s_music, NULL, 0, 0, 100, "%", 0},
    {"Jukebox/Note Blocks", OPT_SLIDER, 0, &s_jukebox, NULL, 0, 0, 100, "%", 0},
    {"Weather", OPT_SLIDER, 0, &s_weather, NULL, 0, 0, 100, "%", 0},
    {"Blocks", OPT_SLIDER, 0, &s_blocks, NULL, 0, 0, 100, "%", 0},
    {"Hostile Creatures", OPT_SLIDER, 0, &s_hostile, NULL, 0, 0, 100, "%", 0},
    {"Friendly Creatures", OPT_SLIDER, 0, &s_friendly, NULL, 0, 0, 100, "%", 0},
    {"Players", OPT_SLIDER, 0, &s_players, NULL, 0, 0, 100, "%", 0},
    {"Ambient/Environment", OPT_SLIDER, 0, &s_ambient, NULL, 0, 0, 100, "%", 0},
    {"UI", OPT_SLIDER, 0, &s_ui, NULL, 0, 0, 100, "%", 0},
    {"Show Subtitles", OPT_TOGGLE, 0, &s_subtitles, NULL, 0, 0, 0, NULL, 0},
    {"Directional Audio", OPT_TOGGLE, 0, &s_directional, NULL, 0, 0, 0, NULL, 0},
};

// ---- Controls ----
static int c_crouch = 0, c_sprint = 0, c_attack = 0, c_use = 0, c_autojump = 0;
static int c_sprint_window = 0, c_operator_tab = 0;
static int c_sensitivity = 50, c_invert = 0, c_wheel = 100, c_raw = 0;
static const OPT_Row control_rows[] = {
    {"Mouse Settings...", OPT_BUTTON, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Key Binds...", OPT_BUTTON, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Toggle Crouch", OPT_TOGGLE, 0, &c_crouch, NULL, 0, 0, 0, NULL, 0},
    {"Toggle Sprint", OPT_TOGGLE, 0, &c_sprint, NULL, 0, 0, 0, NULL, 0},
    {"Toggle Attack", OPT_TOGGLE, 0, &c_attack, NULL, 0, 0, 0, NULL, 0},
    {"Toggle Use", OPT_TOGGLE, 0, &c_use, NULL, 0, 0, 0, NULL, 0},
    {"Auto-Jump", OPT_TOGGLE, 0, &c_autojump, NULL, 0, 0, 0, NULL, 0},
    {"Sprint Window", OPT_SLIDER, 0, &c_sprint_window, NULL, 0, 0, 100, "%", 0},
    {"Operator Items Tab", OPT_TOGGLE, 0, &c_operator_tab, NULL, 0, 0, 0, NULL, 0},
    {"Mouse Sensitivity", OPT_SLIDER, 1, &c_sensitivity, NULL, 0, 0, 100, "%", 0},
    {"Invert Mouse", OPT_TOGGLE, 0, &c_invert, NULL, 0, 0, 0, NULL, 0},
    {"Mouse Wheel Sensitivity", OPT_SLIDER, 0, &c_wheel, NULL, 0, 1, 200, "%", 0},
    {"Raw Input", OPT_TOGGLE, 0, &c_raw, NULL, 0, 0, 0, NULL, 0},
};

// ---- Chat ----
static int ch_visibility = 0, ch_colors = 1, ch_links = 1, ch_prompt = 1;
static int ch_opacity = 100, ch_background = 1, ch_bg_opacity = 50;
static int ch_height_focused = 50, ch_height_unfocused = 25, ch_width = 50;
static const char *const values_chat_visibility[] = {"FULL", "SYSTEM", "HIDDEN"};
static const char *const values_background[] = {"ON", "OFF"};
static const OPT_Row chat_rows[] = {
    {"Chat Visibility", OPT_CYCLE, 1, &ch_visibility, values_chat_visibility, 3, 0, 0, NULL, 0},
    {"Chat Colors", OPT_TOGGLE, 0, &ch_colors, NULL, 0, 0, 0, NULL, 0},
    {"Chat Links", OPT_TOGGLE, 0, &ch_links, NULL, 0, 0, 0, NULL, 0},
    {"Chat Links Prompt", OPT_TOGGLE, 0, &ch_prompt, NULL, 0, 0, 0, NULL, 0},
    {"Chat Opacity", OPT_SLIDER, 0, &ch_opacity, NULL, 0, 0, 100, "%", 0},
    {"Text Background", OPT_CYCLE, 0, &ch_background, values_background, 2, 0, 0, NULL, 0},
    {"Text Background Opacity", OPT_SLIDER, 0, &ch_bg_opacity, NULL, 0, 0, 100, "%", 0},
    {"Chat Height Focused", OPT_SLIDER, 0, &ch_height_focused, NULL, 0, 0, 100, "%", 0},
    {"Chat Height Unfocused", OPT_SLIDER, 0, &ch_height_unfocused, NULL, 0, 0, 100, "%", 0},
    {"Chat Width", OPT_SLIDER, 0, &ch_width, NULL, 0, 0, 100, "%", 0},
};

// ---- Skin customization ----
static int sk_main_hand = 1, sk_cape = 1, sk_jacket = 1, sk_left_sleeve = 1;
static int sk_right_sleeve = 1, sk_left_pants = 1, sk_right_pants = 1, sk_hat = 1;
static const char *const values_hand[] = {"Left", "Right"};
static const OPT_Row skin_rows[] = {
    {"Main Hand", OPT_CYCLE, 1, &sk_main_hand, values_hand, 2, 0, 0, NULL, 0},
    {"Cape", OPT_TOGGLE, 0, &sk_cape, NULL, 0, 0, 0, NULL, 0},
    {"Jacket", OPT_TOGGLE, 0, &sk_jacket, NULL, 0, 0, 0, NULL, 0},
    {"Left Sleeve", OPT_TOGGLE, 0, &sk_left_sleeve, NULL, 0, 0, 0, NULL, 0},
    {"Right Sleeve", OPT_TOGGLE, 0, &sk_right_sleeve, NULL, 0, 0, 0, NULL, 0},
    {"Left Pants Leg", OPT_TOGGLE, 0, &sk_left_pants, NULL, 0, 0, 0, NULL, 0},
    {"Right Pants Leg", OPT_TOGGLE, 0, &sk_right_pants, NULL, 0, 0, 0, NULL, 0},
    {"Hat", OPT_TOGGLE, 0, &sk_hat, NULL, 0, 0, 0, NULL, 0},
};

// ---- Accessibility ----
static int a_narrator = 0, a_subtitles = 0, a_contrast = 0, a_damage_tilt = 100;
static int a_fov_effects = 100, a_darkness = 1, a_lightning = 0, a_glow = 1;
static int a_panorama = 100, a_background = 1, a_opacity = 100, a_crouch = 0, a_sprint = 0;
static const char *const values_narrator[] = {"OFF", "ALL", "CHAT", "SYSTEM"};
static const OPT_Row accessibility_rows[] = {
    {"Narrator", OPT_CYCLE, 1, &a_narrator, values_narrator, 4, 0, 0, NULL, 0},
    {"Show Subtitles", OPT_TOGGLE, 0, &a_subtitles, NULL, 0, 0, 0, NULL, 0},
    {"High Contrast", OPT_TOGGLE, 0, &a_contrast, NULL, 0, 0, 0, NULL, 0},
    {"Damage Tilt", OPT_SLIDER, 0, &a_damage_tilt, NULL, 0, 0, 100, "%", 0},
    {"FOV Effects", OPT_SLIDER, 0, &a_fov_effects, NULL, 0, 0, 100, "%", 0},
    {"Darkness Pulsing", OPT_TOGGLE, 0, &a_darkness, NULL, 0, 0, 0, NULL, 0},
    {"Hide Lightning Flashes", OPT_TOGGLE, 0, &a_lightning, NULL, 0, 0, 0, NULL, 0},
    {"Screenshot Glow", OPT_TOGGLE, 0, &a_glow, NULL, 0, 0, 0, NULL, 0},
    {"Panorama Scroll Speed", OPT_SLIDER, 0, &a_panorama, NULL, 0, 0, 100, "%", 0},
    {"Text Background", OPT_CYCLE, 0, &a_background, values_background, 2, 0, 0, NULL, 0},
    {"Chat Opacity", OPT_SLIDER, 0, &a_opacity, NULL, 0, 0, 100, "%", 0},
    {"Toggle Crouch", OPT_TOGGLE, 0, &a_crouch, NULL, 0, 0, 0, NULL, 0},
    {"Toggle Sprint", OPT_TOGGLE, 0, &a_sprint, NULL, 0, 0, 0, NULL, 0},
};

// ---- Language / packs / telemetry / credits ----
static int language_selected = 0;
static const char *const values_language[] = {
    "English (United States)", "Deutsch", "Francais", "Espanol", "Italiano",
    "Portugues (BR)", "Nihongo", "Hangugeo", "Chinese (Simplified)",
};
static const OPT_Row language_rows[] = {
    {"Language", OPT_CYCLE, 1, &language_selected, values_language, 9, 0, 0, NULL, 0},
    {"Language files are loaded from the vanilla jar.", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
};
static int pack_default = 1;
static const OPT_Row pack_rows[] = {
    {"Available", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Default", OPT_BUTTON, 1, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Open Pack Folder...", OPT_BUTTON, 1, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Selected", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Default", OPT_BUTTON, 1, &pack_default, NULL, 0, 0, 0, NULL, 0},
};
static int telemetry_level = 0;
static const char *const values_telemetry[] = {"Minimal", "All", "None"};
static const OPT_Row telemetry_rows[] = {
    {"Telemetry Data", OPT_CYCLE, 1, &telemetry_level, values_telemetry, 3, 0, 0, NULL, 0},
    {"Show Telemetry Data...", OPT_BUTTON, 1, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Telemetry data helps improve the game.", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
};
static const OPT_Row credits_rows[] = {
    {"Minecraft 1.21.11", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Copyright Mojang AB. Do not distribute!", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"Matticraft - C port of the Java client", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"NeoForge 21.11.0", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
    {"libmatti, GLFW, stb, Monocraft", OPT_HEADER, 0, NULL, NULL, 0, 0, 0, NULL, 0},
};

static const OPT_Page option_pages[OPTIONS_PAGE_COUNT] = {
    {"Video Settings", video_rows, (int) (sizeof(video_rows) / sizeof(video_rows[0]))},
    {"Music & Sounds", sound_rows, (int) (sizeof(sound_rows) / sizeof(sound_rows[0]))},
    {"Controls", control_rows, (int) (sizeof(control_rows) / sizeof(control_rows[0]))},
    {"Chat Settings", chat_rows, (int) (sizeof(chat_rows) / sizeof(chat_rows[0]))},
    {"Skin Customization", skin_rows, (int) (sizeof(skin_rows) / sizeof(skin_rows[0]))},
    {"Accessibility Settings", accessibility_rows,
     (int) (sizeof(accessibility_rows) / sizeof(accessibility_rows[0]))},
    {"Language", language_rows, (int) (sizeof(language_rows) / sizeof(language_rows[0]))},
    {"Resource Packs", pack_rows, (int) (sizeof(pack_rows) / sizeof(pack_rows[0]))},
    {"Telemetry Data", telemetry_rows, (int) (sizeof(telemetry_rows) / sizeof(telemetry_rows[0]))},
    {"Credits & Attribution", credits_rows, (int) (sizeof(credits_rows) / sizeof(credits_rows[0]))},
};

static const char *const option_categories[OPTIONS_PAGE_COUNT] = {
    "Skin Customization...", "Music & Sounds...", "Video Settings...", "Controls...",
    "Language...", "Chat Settings...", "Resource Packs...", "Accessibility Settings...",
    "Telemetry Data...", "Credits & Attribution...",
};

static int options_clamp(int value, int minimum, int maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static int option_percent(const OPT_Row *row)
{
    if (row->value == NULL || row->max <= row->min)
        return 0;
    return options_clamp((*row->value - row->min) * 100 / (row->max - row->min), 0, 100);
}

static void option_text(const OPT_Row *row, char *out, size_t out_size)
{
    if (row->value == NULL)
    {
        snprintf(out, out_size, "%s", row->label);
        return;
    }
    if (row->special == 1)
    {
        if (*row->value <= 0)
            snprintf(out, out_size, "%s: Auto (%d)", row->label, LIBMATTI_UI_GuiScale());
        else
            snprintf(out, out_size, "%s: %d", row->label, *row->value);
        return;
    }
    if (row->kind == OPT_TOGGLE)
    {
        snprintf(out, out_size, "%s: %s", row->label, *row->value ? "ON" : "OFF");
        return;
    }
    if (row->kind == OPT_CYCLE)
    {
        const char *value = (*row->value >= 0 && *row->value < row->value_count)
                                ? row->values[*row->value]
                                : "?";
        snprintf(out, out_size, "%s: %s", row->label, value);
        return;
    }
    snprintf(out, out_size, "%s: %d%s", row->label, *row->value, row->suffix != NULL ? row->suffix : "");
}

static void draw_option_slider(const char *label, int x, int y, int width, int fill)
{
    int hovered = in_rect(mouse_gui_x, mouse_gui_y, x, y, width, 20);
    LIBMATTI_UI_DrawButton(x, y, width, 20, label, hovered, 1);
    fill = options_clamp(fill, 0, 100);
    int knob_x = x + 2 + (width - 12) * fill / 100;
    if (button_highlighted_texture != NULL)
        draw_nine_slice(button_highlighted_texture, knob_x, y, 8, 20, 3);
    else
        fill_gui_rect(knob_x, y, 8, 20, 0xFFB0B0B0u);
}

static void draw_option_widget(const OPT_Row *row, int row_index, int x, int y, int width)
{
    char label[128];
    option_text(row, label, sizeof(label));
    if (row->kind == OPT_SLIDER)
        draw_option_slider(label, x, y, width, option_percent(row));
    else
        LIBMATTI_UI_DrawButton(x, y, width, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, x, y, width, 20), 1);
    if (option_hit_count < OPT_MAX_HITS)
        option_hits[option_hit_count++] = (OPT_Hit) {x, y, width, 20, row_index};
}

static void draw_option_done(void)
{
    int center = LIBMATTI_UI_GuiWidth() / 2;
    int y = LIBMATTI_UI_GuiHeight() - 27;
    LIBMATTI_UI_DrawButton(center - 100, y, 200, 20, "Done",
                           in_rect(mouse_gui_x, mouse_gui_y, center - 100, y, 200, 20), 1);
}

static void draw_options_page(void)
{
    const OPT_Page *page = &option_pages[options_page - 1];
    LIBMATTI_UI_DrawMenuBackground();
    LIBMATTI_UI_DrawLabelCentered(page->title, 12, GUI_TEXT_WHITE, 1, 1);

    int center = LIBMATTI_UI_GuiWidth() / 2;
    int height = LIBMATTI_UI_GuiHeight();
    int top = 33;
    int bottom = height - 33;
    int list_height = bottom - top;

    options_scroll = options_clamp(options_scroll, 0, options_max_scroll);
    option_hit_count = 0;
    int y = top - options_scroll;
    int last_end = y;
    for (int i = 0; i < page->count;)
    {
        const OPT_Row *row = &page->rows[i];
        if (row->kind == OPT_HEADER)
        {
            if (y + 8 >= top && y + 16 <= bottom)
                LIBMATTI_UI_DrawLabel(row->label, center - 155, y + 4, 0xFFA0A0A0u, 1, 1);
            y += 20;
            last_end = y;
            i++;
            continue;
        }

        int columns = row->big ? 1 : 1;
        if (!row->big && i + 1 < page->count && page->rows[i + 1].kind != OPT_HEADER
            && !page->rows[i + 1].big)
            columns = 2;
        for (int column = 0; column < columns; column++)
        {
            const OPT_Row *widget = &page->rows[i + column];
            int width = columns == 2 ? 150 : 310;
            int x = center - 155 + column * 160;
            if (y >= top && y + 20 <= bottom)
                draw_option_widget(widget, i + column, x, y, width);
        }
        i += columns;
        y += 24;
        last_end = y;
    }

    int content_height = last_end + options_scroll - top;
    options_max_scroll = content_height > list_height ? content_height - list_height : 0;
    options_scroll = options_clamp(options_scroll, 0, options_max_scroll);

    if (options_max_scroll > 0)
    {
        int track_x = center + 160;
        int track_h = list_height;
        if (scroller_background_texture != NULL)
            draw_nine_slice(scroller_background_texture, track_x, top, 6, track_h, 1);
        else
            fill_gui_rect(track_x, top, 6, track_h, 0x80000000u);
        int thumb_h = list_height * list_height / (list_height + options_max_scroll);
        if (thumb_h < 16) thumb_h = 16;
        int thumb_y = top + (track_h - thumb_h) * options_scroll / options_max_scroll;
        if (scroller_texture != NULL)
            draw_nine_slice(scroller_texture, track_x, thumb_y, 6, thumb_h, 1);
        else
            blend_gui_rect(track_x, thumb_y, 6, thumb_h, 0xC0C0C0C0u);
    }

    draw_option_done();
}

static void draw_options(void)
{
    if (options_page > 0)
    {
        draw_options_page();
        return;
    }

    LIBMATTI_UI_DrawMenuBackground();
    int center = LIBMATTI_UI_GuiWidth() / 2;
    LIBMATTI_UI_DrawLabelCentered("Options", 12, GUI_TEXT_WHITE, 1, 1);

    char fov_label[48];
    snprintf(fov_label, sizeof(fov_label), "FOV: %d", options_fov);
    draw_option_slider(fov_label, center - 154, 29, 150, (options_fov - 30) * 100 / 80);
    LIBMATTI_UI_DrawButton(center + 4, 29, 150, 20, "Online...",
                           in_rect(mouse_gui_x, mouse_gui_y, center + 4, 29, 150, 20), 1);

    for (int i = 0; i < OPTIONS_PAGE_COUNT; i++)
    {
        int x = center - 154 + (i % 2) * 158;
        int y = 61 + (i / 2) * 24;
        LIBMATTI_UI_DrawButton(x, y, 150, 20, option_categories[i],
                               in_rect(mouse_gui_x, mouse_gui_y, x, y, 150, 20), 1);
    }

    draw_option_done();
}

// ---------------------------------------------------------------------------
// Mods screen (NeoForge ModListScreen): a bordered, scrolling 300 px mod list
// with the mod name/version and description, plus the Done button.
// ---------------------------------------------------------------------------
typedef struct MATTI_ModEntry
{
    char id[48];
    char name[64];
    char version[32];
    char description[160];
} MATTI_ModEntry;

static MATTI_ModEntry mod_entries[64];
static int mod_count = 0;
static int mods_loaded = 0;

static void mods_add(const char *id, const char *name, const char *version, const char *description)
{
    if (id == NULL || id[0] == '\0' || mod_count >= (int) (sizeof(mod_entries) / sizeof(mod_entries[0])))
        return;
    for (int i = 0; i < mod_count; i++)
        if (strcmp(mod_entries[i].id, id) == 0)
            return;
    MATTI_ModEntry *entry = &mod_entries[mod_count++];
    snprintf(entry->id, sizeof(entry->id), "%s", id);
    snprintf(entry->name, sizeof(entry->name), "%s", name != NULL ? name : id);
    snprintf(entry->version, sizeof(entry->version), "%s", version != NULL ? version : "");
    snprintf(entry->description, sizeof(entry->description), "%s",
             description != NULL ? description : "");
}

static char *menu_read_file(const char *path, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return NULL;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (size <= 0)
    {
        fclose(file);
        return NULL;
    }
    char *data = malloc((size_t) size + 1);
    if (data == NULL)
    {
        fclose(file);
        return NULL;
    }
    size_t read = fread(data, 1, (size_t) size, file);
    fclose(file);
    data[read] = '\0';
    if (out_size != NULL)
        *out_size = read;
    return data;
}

static int json_string_field(const char *begin, const char *end, const char *key, char *out,
                             size_t out_size)
{
    char needle[64];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    for (const char *search = begin; search < end;)
    {
        const char *found = strstr(search, needle);
        if (found == NULL || found >= end)
            return 0;
        const char *cursor = found + strlen(needle);
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n'))
            cursor++;
        if (cursor < end && *cursor == ':')
        {
            cursor++;
            while (cursor < end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n'))
                cursor++;
            if (cursor < end && *cursor == '"')
            {
                cursor++;
                size_t length = 0;
                while (cursor < end && *cursor != '"')
                {
                    char character = *cursor++;
                    if (character == '\\' && cursor < end)
                    {
                        char escaped = *cursor++;
                        character = escaped == 'n' ? '\n' : escaped == 't' ? '\t' : escaped;
                    }
                    if (length + 1 < out_size)
                        out[length++] = character;
                }
                out[length] = '\0';
                return 1;
            }
            return 0;
        }
        search = found + strlen(needle);
    }
    return 0;
}

static const char *json_object_end(const char *start, const char *limit)
{
    int depth = 0;
    int quoted = 0;
    for (const char *cursor = start; cursor < limit; cursor++)
    {
        if (quoted)
        {
            if (*cursor == '\\')
                cursor++;
            else if (*cursor == '"')
                quoted = 0;
            continue;
        }
        if (*cursor == '"')
            quoted = 1;
        else if (*cursor == '{')
            depth++;
        else if (*cursor == '}')
        {
            depth--;
            if (depth == 0)
                return cursor;
        }
    }
    return limit;
}

static void mods_load(void)
{
    if (mods_loaded)
        return;
    mods_loaded = 1;
    mod_count = 0;
    mods_add("minecraft", "Minecraft", "1.21.11", "The base game. Ported to C by libmatti.");
    mods_add("neoforge", "NeoForge", "21.11.0", "Mod loading API for Minecraft 1.21.11.");

    const char *bases[3] = {getenv("MATTI_GAME_DIR"), ".", MATTI_SOURCE_DIR};
    for (int b = 0; b < 3; b++)
    {
        if (bases[b] == NULL || bases[b][0] == '\0')
            continue;
        char path[1024];
        snprintf(path, sizeof(path), "%s/mods/mods.json", bases[b]);
        size_t size = 0;
        char *text = menu_read_file(path, &size);
        if (text == NULL)
            continue;
        const char *end = text + size;
        const char *array = strstr(text, "\"mods\"");
        const char *cursor = array != NULL ? array : text;
        while (cursor < end)
        {
            const char *open = strchr(cursor, '{');
            if (open == NULL || open >= end)
                break;
            const char *close = json_object_end(open, end);
            char id[48] = "", name[64] = "", version[32] = "", description[160] = "";
            json_string_field(open, close, "id", id, sizeof(id));
            json_string_field(open, close, "name", name, sizeof(name));
            json_string_field(open, close, "version", version, sizeof(version));
            json_string_field(open, close, "description", description, sizeof(description));
            if (id[0] != '\0')
                mods_add(id, name, version, description);
            if (close >= end)
                break;
            cursor = close + 1;
        }
        free(text);
        break;
    }
}

static void draw_mods(void)
{
    mods_load();
    LIBMATTI_UI_DrawMenuBackground();
    int center = LIBMATTI_UI_GuiWidth() / 2;
    int height = LIBMATTI_UI_GuiHeight();
    LIBMATTI_UI_DrawLabelCentered("Mods", 8, GUI_TEXT_WHITE, 1, 1);
    char count_label[48];
    snprintf(count_label, sizeof(count_label), "%d mods loaded", mod_count);
    LIBMATTI_UI_DrawLabelCentered(count_label, 20, 0xFFA0A0A0u, 1, 1);

    int list_x = center - 150;
    int list_y = 36;
    int list_w = 300;
    int list_h = height - 33 - list_y;
    if (menu_list_background_texture != NULL)
    {
        int gui = LIBMATTI_UI_GuiScale();
        LIBMATTI_UI_DrawTextureTiled(menu_list_background_texture, list_x * gui, list_y * gui,
                                     list_w * gui, list_h * gui, 16 * gui);
    }
    else
        fill_gui_rect(list_x, list_y, list_w, list_h, 0xC0101010u);
    draw_texture_gui(header_separator_texture, list_x, list_y - 2, list_w, 2);
    draw_texture_gui(footer_separator_texture, list_x, list_y + list_h, list_w, 2);

    const int row_height = 36;
    int content_height = mod_count * row_height;
    mods_max_scroll = content_height > list_h ? content_height - list_h : 0;
    mods_scroll = options_clamp(mods_scroll, 0, mods_max_scroll);

    for (int i = 0; i < mod_count; i++)
    {
        int row_y = list_y + i * row_height - mods_scroll;
        if (row_y + row_height <= list_y || row_y >= list_y + list_h)
            continue;
        const MATTI_ModEntry *entry = &mod_entries[i];
        LIBMATTI_UI_DrawLabel(entry->name, list_x + 4, row_y + 4, GUI_TEXT_WHITE, 1, 1);
        if (entry->version[0] != '\0')
        {
            char version[48];
            snprintf(version, sizeof(version), "v%s", entry->version);
            int width = LIBMATTI_UI_TextWidth(version, 1);
            LIBMATTI_UI_DrawLabel(version, list_x + list_w - width - 4, row_y + 4, 0xFFA0A0A0u, 1, 1);
        }
        LIBMATTI_UI_DrawLabel(entry->description, list_x + 4, row_y + 16, 0xFFA0A0A0u, 1, 1);
        LIBMATTI_UI_DrawLabel(entry->id, list_x + 4, row_y + 27, 0xFF707070u, 1, 1);
        fill_gui_rect(list_x + 4, row_y + row_height - 1, list_w - 8, 1, 0x30FFFFFFu);
    }

    if (mods_max_scroll > 0)
    {
        int track_x = list_x + list_w + 2;
        if (scroller_background_texture != NULL)
            draw_nine_slice(scroller_background_texture, track_x, list_y, 6, list_h, 1);
        else
            fill_gui_rect(track_x, list_y, 6, list_h, 0x80000000u);
        int thumb_h = list_h * list_h / content_height;
        if (thumb_h < 16) thumb_h = 16;
        int thumb_y = list_y + (list_h - thumb_h) * mods_scroll / mods_max_scroll;
        if (scroller_texture != NULL)
            draw_nine_slice(scroller_texture, track_x, thumb_y, 6, thumb_h, 1);
        else
            blend_gui_rect(track_x, thumb_y, 6, thumb_h, 0xC0C0C0C0u);
    }

    draw_option_done();
}

static void draw_pause(void)
{
    LIBMATTI_UI_DrawMenuBackground();
    int height = LIBMATTI_UI_GuiHeight();
    LIBMATTI_UI_DrawLabelCentered("Game Menu", height / 5, GUI_TEXT_WHITE, 2, 1);

    const char *labels[4] = {"Back to Game", "Options...", "Mods", "Save and Quit to Title"};
    int first_y = height / 4 + 40;
    for (int i = 0; i < 4; i++)
    {
        int x, y, w, h;
        button_rect(i, 4, first_y, &x, &y, &w, &h);
        int hovered = in_rect(mouse_gui_x, mouse_gui_y, x, y, w, h);
        LIBMATTI_UI_DrawButton(x, y, w, h, labels[i], hovered, 1);
    }
}

static void draw_world(void)
{
    int width = LIBMATTI_UI_WindowWidth();
    int height = LIBMATTI_UI_WindowHeight();
    int horizon = height * 2 / 3;
    const int bands = 24;
    for (int band = 0; band < bands; band++)
    {
        int y = band * horizon / bands;
        int next = (band + 1) * horizon / bands;
        float t = (float) band / (float) (bands - 1);
        unsigned int r = (unsigned int) (0x6F + (0xBF - 0x6F) * t);
        unsigned int g = (unsigned int) (0xA8 + (0xD9 - 0xA8) * t);
        unsigned int b = (unsigned int) (0xDC + (0xF2 - 0xDC) * t);
        LIBMATTI_UI_FillRect(0, y, width, next - y + 1, 0xFF000000u | r << 16 | g << 8 | b);
    }
    LIBMATTI_UI_FillRect(0, horizon, width, 8, 0xFF5E9E3Eu);
    LIBMATTI_UI_FillRect(0, horizon + 8, width, height - horizon - 8, 0xFF7A5A3Au);

    LIBMATTI_UI_DrawLabelCentered("World rendering is ported next", LIBMATTI_UI_GuiHeight() / 2 - 20, GUI_TEXT_WHITE, 2, 1);
    LIBMATTI_UI_DrawLabelCentered("ESC opens the game menu", LIBMATTI_UI_GuiHeight() / 2 + 10, GUI_TEXT_WHITE, 1, 1);
}

static void draw_select_world(double time)
{
    select_rebuild_filter();
    LIBMATTI_UI_DrawMenuBackground();
    // Java: the title StringWidget sits at the top of the 49 px header with
    // the normal (not doubled) font size.
    LIBMATTI_UI_DrawLabelCentered("Select World", 8, GUI_TEXT_WHITE, 1, 1);
    draw_select_search(time);

    int list_x, list_y, list_w, list_h;
    select_list_rect(&list_x, &list_y, &list_w, &list_h);
    if (menu_list_background_texture != NULL)
    {
        int gui = LIBMATTI_UI_GuiScale();
        LIBMATTI_UI_DrawTextureTiled(menu_list_background_texture, list_x * gui, list_y * gui,
                                     list_w * gui, list_h * gui, 16 * gui);
    }
    else
        fill_gui_rect(list_x, list_y, list_w, list_h, 0xC0101010u);
    draw_texture_gui(header_separator_texture, list_x, list_y - 2, list_w, 2);
    draw_texture_gui(footer_separator_texture, list_x, list_y + list_h, list_w, 2);

    int rows = world_visible_rows();
    if (select_filter_count > 0)
        ensure_world_visible();
    int row_x = select_row_left();
    int drawn = select_filter_count - world_scroll;
    if (drawn > rows)
        drawn = rows;
    if (drawn < 0)
        drawn = 0;
    for (int visible = 0; visible < drawn; visible++)
    {
        int index = select_filter[world_scroll + visible];
        int row_y = list_y + 2 + visible * SELECT_ROW_HEIGHT;
        // Java: renderSelection fills the row and then the 1 px inside black,
        // so the selected entry is a black box with a white outline.
        if (index == world_selected)
        {
            fill_gui_rect(row_x, row_y, SELECT_ROW_WIDTH, SELECT_ROW_HEIGHT, 0xFFFFFFFFu);
            fill_gui_rect(row_x + 1, row_y + 1, SELECT_ROW_WIDTH - 2, SELECT_ROW_HEIGHT - 2,
                          0xFF000000u);
        }
        int content_x = row_x + 2;
        int content_y = row_y + 2;
        draw_world_icon(content_x, content_y);

        LIBMATTI_UI_DrawLabel(worlds[index].name, content_x + 35, content_y + 1, GUI_TEXT_WHITE,
                              1, 1);

        char date[32];
        format_world_date(worlds[index].last_played, date, sizeof(date));
        char id_line[128];
        if (date[0] != '\0')
            snprintf(id_line, sizeof(id_line), "%s (%s)", worlds[index].name, date);
        else
            snprintf(id_line, sizeof(id_line), "%s", worlds[index].name);
        LIBMATTI_UI_DrawLabel(id_line, content_x + 35, content_y + 12, 0xFF808080u, 1, 1);

        char info[128];
        snprintf(info, sizeof(info), "%s Mode, %s", game_mode_name(worlds[index].game_mode),
                 difficulty_name(worlds[index].difficulty));
        if (worlds[index].cheats)
        {
            size_t length = strlen(info);
            snprintf(info + length, sizeof(info) - length, ", Cheats");
        }
        LIBMATTI_UI_DrawLabel(info, content_x + 35, content_y + 21, 0xFF808080u, 1, 1);
    }

    if (select_filter_count == 0)
        LIBMATTI_UI_DrawLabelCentered("No worlds found", list_y + list_h / 2 - 4, GUI_TEXT_GRAY, 1, 1);

    // Java: AbstractSelectionList.renderScrollbar - 6 px track at rowRight + 8.
    int maximum_scroll = select_filter_count - rows;
    if (maximum_scroll > 0)
    {
        int track_x = row_x + SELECT_ROW_WIDTH + 8;
        int track_y = list_y + 2;
        int track_h = list_h - 4;
        if (scroller_background_texture != NULL)
            draw_nine_slice(scroller_background_texture, track_x, track_y, 6, track_h, 1);
        else
            fill_gui_rect(track_x, track_y, 6, track_h, 0x80000000u);
        int thumb_h = track_h * rows / select_filter_count;
        if (thumb_h < 16)
            thumb_h = 16;
        int thumb_y = track_y + (track_h - thumb_h) * world_scroll / maximum_scroll;
        if (scroller_texture != NULL)
            draw_nine_slice(scroller_texture, track_x, thumb_y, 6, thumb_h, 1);
        else
            blend_gui_rect(track_x, thumb_y, 6, thumb_h, 0xC0C0C0C0u);
    }

    int has_selection = select_position_of(world_selected) >= 0;
    const char *top_labels[2] = {"Play Selected World", "Create New World"};
    for (int i = 0; i < 2; i++)
    {
        int x, y, width, height;
        select_footer_rect(i, &x, &y, &width, &height);
        int hovered = in_rect(mouse_gui_x, mouse_gui_y, x, y, width, height);
        LIBMATTI_UI_DrawButton(x, y, width, height, top_labels[i], hovered, i == 1 || has_selection);
    }

    const char *bottom_labels[4] = {"Edit", "Delete", "Re-Create", "Back"};
    for (int i = 0; i < 4; i++)
    {
        int x, y, width, height;
        select_footer_rect(2 + i, &x, &y, &width, &height);
        int hovered = in_rect(mouse_gui_x, mouse_gui_y, x, y, width, height);
        LIBMATTI_UI_DrawButton(x, y, width, height, bottom_labels[i], hovered, i == 3 || has_selection);
    }
}

// Java: CreateWorldScreen - HeaderAndFooterLayout(33), a 24 px TabNavigationBar on
// top and the GridLayoutTab content aligned at 1/6 of the tab area.
#define CREATE_TAB_HEIGHT 24
#define CREATE_FOOTER_HEIGHT 33
#define CREATE_TAB_COUNT 3

static int round_toward(int value, int alignment)
{
    if (alignment <= 1)
        return value;
    if (value >= 0)
        return (value + alignment / 2) / alignment * alignment;
    return -((-value + alignment / 2) / alignment * alignment);
}

static int create_tab_width(void)
{
    int width = LIBMATTI_UI_GuiWidth();
    int tabs = (width < 400 ? width : 400) - 28;
    if (tabs < 0)
        tabs = 0;
    return round_toward(tabs / CREATE_TAB_COUNT, 2);
}

static int create_tabs_x(void)
{
    int width = LIBMATTI_UI_GuiWidth();
    int tabs = (width < 400 ? width : 400) - 28;
    if (tabs < 0)
        tabs = 0;
    return round_toward((width - tabs) / 2, 2);
}

static int create_content_height(void)
{
    return LIBMATTI_UI_GuiHeight() - CREATE_FOOTER_HEIGHT - CREATE_TAB_HEIGHT;
}

static int create_game_y(void)
{
    return CREATE_TAB_HEIGHT + (create_content_height() - 117) / 6;
}

static int create_world_y(void)
{
    return CREATE_TAB_HEIGHT + (create_content_height() - 89) / 6;
}

static int create_more_y(void)
{
    return CREATE_TAB_HEIGHT + (create_content_height() - 76) / 6;
}

static int create_footer_y(void)
{
    return LIBMATTI_UI_GuiHeight() - CREATE_FOOTER_HEIGHT + 6;
}

static void draw_create_tab_bar(void)
{
    int width = LIBMATTI_UI_GuiWidth();
    int gui = LIBMATTI_UI_GuiScale();
    if (tab_header_texture != NULL)
        draw_texture_gui(tab_header_texture, 0, 0, width, CREATE_TAB_HEIGHT);
    else
        fill_gui_rect(0, 0, width, CREATE_TAB_HEIGHT, 0xFF202020u);

    int tab_width = create_tab_width();
    int tabs_x = create_tabs_x();
    if (header_separator_texture != NULL)
    {
        draw_texture_gui(header_separator_texture, 0, CREATE_TAB_HEIGHT - 2, tabs_x, 2);
        int after = tabs_x + tab_width * CREATE_TAB_COUNT;
        if (after < width)
            draw_texture_gui(header_separator_texture, after, CREATE_TAB_HEIGHT - 2, width - after, 2);
    }

    static const char *labels[CREATE_TAB_COUNT] = {"Game", "World", "More"};
    for (int i = 0; i < CREATE_TAB_COUNT; i++)
    {
        int x = tabs_x + i * tab_width;
        int selected = create_tab == i;
        int hovered = in_rect(mouse_gui_x, mouse_gui_y, x, 0, tab_width, CREATE_TAB_HEIGHT);
        const LIBMATTI_UI_Texture *sprite =
            selected ? (hovered ? tab_selected_highlighted_texture : tab_selected_texture)
                     : (hovered ? tab_highlighted_texture : tab_texture);
        if (sprite != NULL)
            draw_texture_gui(sprite, x, 0, tab_width, CREATE_TAB_HEIGHT);
        else
            fill_gui_rect(x, 0, tab_width, CREATE_TAB_HEIGHT,
                          selected ? 0xFF3A3A3Au : 0xFF202020u);

        // Java: TabButton.renderWidget - the selected tab redraws the menu
        // background inside its 2 px border, then the focus underline.
        if (selected && dirt_texture != NULL)
            LIBMATTI_UI_DrawTextureTiled(dirt_texture, (x + 2) * gui, 2 * gui,
                                         (tab_width - 4) * gui, (CREATE_TAB_HEIGHT - 2) * gui,
                                         32 * (gui > 0 ? gui : 1));

        int text_width = LIBMATTI_UI_TextWidth(labels[i], 1);
        LIBMATTI_UI_DrawLabel(labels[i], x + (tab_width - text_width) / 2, selected ? 8 : 9,
                              selected ? GUI_TEXT_WHITE : GUI_TEXT_GRAY, 1, 1);
        if (selected)
        {
            int underline = text_width < tab_width - 4 ? text_width : tab_width - 4;
            fill_gui_rect(x + (tab_width - underline) / 2, CREATE_TAB_HEIGHT - 2, underline, 1,
                          GUI_TEXT_WHITE);
        }
    }
}

static void draw_create_field(int x, int y, int width, const char *text, const char *hint,
                              int focused, int selected, double time)
{
    const LIBMATTI_UI_Texture *sprite =
        focused ? text_field_highlighted_texture : text_field_texture;
    if (sprite != NULL)
        draw_nine_slice(sprite, x, y, width, 20, 1);
    else
        fill_gui_rect(x, y, width, 20, 0xFF000000u);

    int empty = text[0] == '\0';
    if (selected && !empty)
        fill_gui_rect(x + 2, y + 2, width - 4, 16, 0x804B7BFFu);
    LIBMATTI_UI_DrawLabel(empty ? hint : text, x + 4, y + 6,
                          empty ? 0xFF808080u : GUI_TEXT_WHITE, 1, 0);
    if (focused && !selected && ((int) (time * 2.0) & 1) == 0)
        fill_gui_rect(x + 4 + LIBMATTI_UI_TextWidth(text, 1), y + 4, 1, 12, 0xFFD0D0D0u);
}

static void draw_create_world(double time)
{
    LIBMATTI_UI_DrawMenuBackground();
    draw_create_tab_bar();

    int center = LIBMATTI_UI_GuiWidth() / 2;
    if (create_tab == 0)
    {
        int game_y = create_game_y();
        int left = center - 105;
        LIBMATTI_UI_DrawLabelCentered("World Name", game_y, GUI_TEXT_WHITE, 1, 1);
        draw_create_field(left + 1, game_y + 13, 208, create_name, "", create_focused,
                          create_name_selected, time);

        char label[64];
        snprintf(label, sizeof(label), "Game Mode: %s", game_mode_name(create_game_mode));
        LIBMATTI_UI_DrawButton(left, game_y + 41, 210, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, left, game_y + 41, 210, 20), 1);
        snprintf(label, sizeof(label), "Difficulty: %s", difficulty_name(create_difficulty));
        LIBMATTI_UI_DrawButton(left, game_y + 69, 210, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, left, game_y + 69, 210, 20), 1);
        snprintf(label, sizeof(label), "Allow Cheats: %s", create_cheats ? "ON" : "OFF");
        LIBMATTI_UI_DrawButton(left, game_y + 97, 210, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, left, game_y + 97, 210, 20), 1);
    }
    else if (create_tab == 1)
    {
        int world_y = create_world_y();
        int left = center - 155;
        char label[64];
        snprintf(label, sizeof(label), "World Type: %s", world_type_name(create_world_type));
        LIBMATTI_UI_DrawButton(left, world_y, 150, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, left, world_y, 150, 20), 1);
        LIBMATTI_UI_DrawButton(left + 160, world_y, 150, 20, "Customize",
                               in_rect(mouse_gui_x, mouse_gui_y, left + 160, world_y, 150, 20), 0);

        LIBMATTI_UI_DrawLabel("Seed", left, world_y + 28, GUI_TEXT_WHITE, 1, 1);
        draw_create_field(left + 1, world_y + 41, 308, create_seed_text,
                          "Leave blank for a random seed", create_seed_focused,
                          create_seed_selected, time);

        snprintf(label, sizeof(label), "Generate Structures: %s",
                 create_generate_structures ? "ON" : "OFF");
        LIBMATTI_UI_DrawButton(left, world_y + 69, 150, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, left, world_y + 69, 150, 20), 1);
        snprintf(label, sizeof(label), "Bonus Chest: %s", create_bonus_chest ? "ON" : "OFF");
        LIBMATTI_UI_DrawButton(left + 160, world_y + 69, 150, 20, label,
                               in_rect(mouse_gui_x, mouse_gui_y, left + 160, world_y + 69, 150, 20), 1);
    }
    else
    {
        int more_y = create_more_y();
        int left = center - 105;
        static const char *more_labels[3] = {"Game Rules...", "Experiments...", "Data Packs..."};
        for (int i = 0; i < 3; i++)
        {
            int y = more_y + i * 28;
            LIBMATTI_UI_DrawButton(left, y, 210, 20, more_labels[i],
                                   in_rect(mouse_gui_x, mouse_gui_y, left, y, 210, 20), 1);
        }
    }

    int footer_y = create_footer_y();
    if (footer_separator_texture != NULL)
        draw_texture_gui(footer_separator_texture, 0,
                         LIBMATTI_UI_GuiHeight() - CREATE_FOOTER_HEIGHT - 2,
                         LIBMATTI_UI_GuiWidth(), 2);

    if (create_error[0] != '\0')
        LIBMATTI_UI_DrawLabelCentered(create_error, footer_y - 14, GUI_TEXT_RED, 1, 1);

    int create_x = center - 154;
    LIBMATTI_UI_DrawButton(create_x, footer_y, 150, 20, "Create New World",
                           in_rect(mouse_gui_x, mouse_gui_y, create_x, footer_y, 150, 20), 1);
    LIBMATTI_UI_DrawButton(create_x + 158, footer_y, 150, 20, "Cancel",
                           in_rect(mouse_gui_x, mouse_gui_y, create_x + 158, footer_y, 150, 20), 1);
}

static void draw_confirm_delete(void)
{
    LIBMATTI_UI_DrawMenuBackground();
    LIBMATTI_UI_DrawLabelCentered("Delete World", 20, GUI_TEXT_WHITE, 2, 1);

    int center = LIBMATTI_UI_GuiWidth() / 2;
    blend_gui_rect(center - 155, 68, 310, 72, 0xB0000000u);
    fill_gui_rect(center - 155, 68, 310, 1, 0xFF606060u);
    fill_gui_rect(center - 155, 139, 310, 1, 0xFF606060u);
    LIBMATTI_UI_DrawLabelCentered("Are you sure you want to delete this world?", 82, GUI_TEXT_WHITE,
                                  1, 1);
    const char *name = world_selected >= 0 && world_selected < world_count
                           ? worlds[world_selected].name
                           : "";
    LIBMATTI_UI_DrawLabelCentered(name, 96, GUI_TEXT_YELLOW, 1, 1);
    LIBMATTI_UI_DrawLabelCentered("This cannot be undone!", 112, GUI_TEXT_GRAY, 1, 1);

    int delete_y = LIBMATTI_UI_GuiHeight() - 46;
    int x = center - 100;
    LIBMATTI_UI_DrawButton(x, delete_y, 200, 20, "Delete",
                           in_rect(mouse_gui_x, mouse_gui_y, x, delete_y, 200, 20), 1);
    int cancel_y = LIBMATTI_UI_GuiHeight() - 22;
    LIBMATTI_UI_DrawButton(x, cancel_y, 200, 20, "Cancel",
                           in_rect(mouse_gui_x, mouse_gui_y, x, cancel_y, 200, 20), 1);
}






void LIBMATTI_UI_MainWindow_Reset(void)
{
    screen = LIBMATTI_UI_SCREEN_TITLE;
    options_return = LIBMATTI_UI_SCREEN_TITLE;
    should_close = 0;
    previous_mouse_down = 0;
    previous_escape = 0;
    restart_pending = 0;
    restart_fullscreen = 0;
    mouse_gui_x = 0;
    mouse_gui_y = 0;
    menu_assets_loaded = 0;
    world_store_load();
    world_selected = -1;
    select_search[0] = '\0';
    select_search_focused = 0;
    select_filter_count = 0;
    editing_world = -1;
    last_world_click_index = -1;
    last_world_click = 0.0;
    create_error[0] = '\0';
    create_focused = 1;
    options_page = 0;
    options_scroll = 0;
    options_max_scroll = 0;
    mods_scroll = 0;
    mods_max_scroll = 0;
    mods_loaded = 0;
    menu_wheel_fraction = 0.0;
    memset(text_key_down, 0, sizeof(text_key_down));
    memset(text_key_next, 0, sizeof(text_key_next));
}

void LIBMATTI_UI_MainWindow_SetScreen(LIBMATTI_UI_Screen new_screen)
{
    screen = new_screen;
}

void LIBMATTI_UI_MainWindow_SetScreenByName(const char *name)
{
    if (name == NULL)
        return;
    if (strcmp(name, "options") == 0)
        screen = LIBMATTI_UI_SCREEN_OPTIONS;
    else if (strcmp(name, "pause") == 0)
        screen = LIBMATTI_UI_SCREEN_PAUSE;
    else if (strcmp(name, "world") == 0)
        screen = LIBMATTI_UI_SCREEN_WORLD;
    else if (strcmp(name, "select-world") == 0 || strcmp(name, "selectworld") == 0)
    {
        screen = LIBMATTI_UI_SCREEN_SELECT_WORLD;
        select_search_focused = 1;
    }
    else if (strcmp(name, "create-world") == 0 || strcmp(name, "createworld") == 0)
        open_create_screen(-1);
    else if (strcmp(name, "mods") == 0 || strcmp(name, "mod-menu") == 0)
    {
        mods_return = LIBMATTI_UI_SCREEN_TITLE;
        mods_scroll = 0;
        screen = LIBMATTI_UI_SCREEN_MODS;
    }
    else if (strncmp(name, "options-", 8) == 0)
    {
        static const char *const pages[10] = {
            "video", "sounds", "controls", "chat", "skin",
            "accessibility", "language", "packs", "telemetry", "credits",
        };
        options_page = 0;
        for (int i = 0; i < 10; i++)
            if (strcmp(name + 8, pages[i]) == 0)
                options_page = i + 1;
        options_scroll = 0;
        screen = LIBMATTI_UI_SCREEN_OPTIONS;
    }
    else
        screen = LIBMATTI_UI_SCREEN_TITLE;
}

LIBMATTI_UI_Screen LIBMATTI_UI_MainWindow_CurrentScreen(void)
{
    return screen;
}

const char *LIBMATTI_UI_MainWindow_ScreenName(void)
{
    switch (screen)
    {
        case LIBMATTI_UI_SCREEN_OPTIONS: return "options";
        case LIBMATTI_UI_SCREEN_PAUSE: return "pause";
        case LIBMATTI_UI_SCREEN_WORLD: return "world";
        case LIBMATTI_UI_SCREEN_SELECT_WORLD: return "select-world";
        case LIBMATTI_UI_SCREEN_CREATE_WORLD: return "create-world";
        case LIBMATTI_UI_SCREEN_CONFIRM_DELETE: return "confirm-delete";
        case LIBMATTI_UI_SCREEN_MODS: return "mods";
        default: return "title";
    }
}

int LIBMATTI_UI_MainWindow_ShouldClose(void)
{
    return should_close;
}

int LIBMATTI_UI_MainWindow_TakeRestart(char *selection, int selection_size, int *fullscreen)
{
    if (!restart_pending)
        return 0;
    restart_pending = 0;
    if (selection != NULL && selection_size > 0)
        snprintf(selection, (size_t) selection_size, "%s", restart_selection);
    if (fullscreen != NULL)
        *fullscreen = restart_fullscreen;
    return 1;
}

int LIBMATTI_UI_MainWindow_TakeWorldLaunch(char *name, int name_size, int *game_mode,
                                           int *difficulty, int *cheats, int *world_type,
                                           long long *seed)
{
    if (screen != LIBMATTI_UI_SCREEN_WORLD || world_count <= 0 || world_selected < 0
        || world_selected >= world_count)
        return 0;

    WorldEntry *entry = &worlds[world_selected];
    if (name != NULL && name_size > 0)
        snprintf(name, (size_t) name_size, "%s", entry->name);
    if (game_mode != NULL)
        *game_mode = entry->game_mode;
    if (difficulty != NULL)
        *difficulty = entry->difficulty;
    if (cheats != NULL)
        *cheats = entry->cheats;
    if (world_type != NULL)
        *world_type = entry->world_type;
    if (seed != NULL)
        *seed = entry->seed;
    return 1;
}

static void click_title(int x, int y)
{
    int width = LIBMATTI_UI_GuiWidth();
    int first_y = LIBMATTI_UI_GuiHeight() / 4 + 32;
    for (int i = 0; i < 3; i++)
    {
        int bx = button_x(200);
        int by = first_y + i * 24;
        if (!in_rect(x, y, bx, by, 200, 20))
            continue;
        if (i == 0)
        {
            // Java: WorldSelectionList opens Create New World directly when
            // the saves folder has no worlds.
            if (world_count > 0)
            {
                screen = LIBMATTI_UI_SCREEN_SELECT_WORLD;
                select_search_focused = 1;
            }
            else
                open_create_screen(-1);
        }
        else
            screen = LIBMATTI_UI_SCREEN_WORLD;
        return;
    }

    int row_y = first_y + 108;
    if (in_rect(x, y, button_x(200), first_y + 72, 200, 20))
    {
        mods_return = LIBMATTI_UI_SCREEN_TITLE;
        mods_scroll = 0;
        screen = LIBMATTI_UI_SCREEN_MODS;
        return;
    }
    if (in_rect(x, y, width / 2 - 100, row_y, 98, 20))
    {
        options_return = LIBMATTI_UI_SCREEN_TITLE;
        options_page = 0;
        options_scroll = 0;
        screen = LIBMATTI_UI_SCREEN_OPTIONS;
        return;
    }
    if (in_rect(x, y, width / 2 + 2, row_y, 98, 20))
    {
        should_close = 1;
        return;
    }
    if (in_rect(x, y, width / 2 - 124, row_y, 20, 20))
    {
        options_return = LIBMATTI_UI_SCREEN_TITLE;
        options_page = 5; // Language
        options_scroll = 0;
        screen = LIBMATTI_UI_SCREEN_OPTIONS;
    }
    else if (in_rect(x, y, width / 2 + 104, row_y, 20, 20))
    {
        options_return = LIBMATTI_UI_SCREEN_TITLE;
        options_page = 8; // Accessibility
        options_scroll = 0;
        screen = LIBMATTI_UI_SCREEN_OPTIONS;
    }
}

static void option_apply(const OPT_Row *row, int local_x, int width)
{
    if (row->special == 1)
    {
        v_gui = (v_gui + 1) % 5;
        LIBMATTI_UI_SetGuiScale(v_gui);
        return;
    }
    if (row->special == 2)
    {
        v_fullscreen = !v_fullscreen;
        restart_fullscreen = v_fullscreen;
        restart_pending = 1;
        snprintf(restart_selection, sizeof(restart_selection), "%s", LIBMATTI_UI_RequestedSelection());
        return;
    }
    if (row->value == NULL)
        return;
    if (row->kind == OPT_TOGGLE)
    {
        *row->value = !*row->value;
        return;
    }
    if (row->kind == OPT_CYCLE)
    {
        if (row->value_count > 0)
            *row->value = (*row->value + 1) % row->value_count;
        return;
    }
    if (row->kind == OPT_SLIDER)
    {
        int percent = options_clamp((local_x - 2) * 100 / (width - 4), 0, 100);
        *row->value = row->min + (row->max - row->min) * percent / 100;
    }
}

static void click_options(int x, int y)
{
    int center = LIBMATTI_UI_GuiWidth() / 2;
    int height = LIBMATTI_UI_GuiHeight();

    if (options_page > 0)
    {
        if (in_rect(x, y, center - 100, height - 27, 200, 20))
        {
            options_page = 0;
            options_scroll = 0;
            return;
        }
        const OPT_Page *page = &option_pages[options_page - 1];
        for (int i = 0; i < option_hit_count; i++)
        {
            const OPT_Hit *hit = &option_hits[i];
            if (!in_rect(x, y, hit->x, hit->y, hit->w, hit->h))
                continue;
            if (hit->row >= 0 && hit->row < page->count)
                option_apply(&page->rows[hit->row], x - hit->x, hit->w);
            return;
        }
        return;
    }

    if (in_rect(x, y, center - 154, 29, 150, 20))
    {
        int percent = options_clamp((x - (center - 154) - 2) * 100 / 146, 0, 100);
        options_fov = 30 + 80 * percent / 100;
        return;
    }
    if (in_rect(x, y, center + 4, 29, 150, 20))
        return;
    if (in_rect(x, y, center - 100, height - 27, 200, 20))
    {
        screen = options_return;
        return;
    }
    for (int i = 0; i < OPTIONS_PAGE_COUNT; i++)
    {
        int bx = center - 154 + (i % 2) * 158;
        int by = 61 + (i / 2) * 24;
        if (in_rect(x, y, bx, by, 150, 20))
        {
            options_page = i + 1;
            options_scroll = 0;
            return;
        }
    }
}

static void click_pause(int x, int y)
{
    int first_y = LIBMATTI_UI_GuiHeight() / 4 + 40;
    for (int i = 0; i < 4; i++)
    {
        int bx, by, bw, bh;
        button_rect(i, 4, first_y, &bx, &by, &bw, &bh);
        if (!in_rect(x, y, bx, by, bw, bh))
            continue;
        if (i == 0)
            screen = LIBMATTI_UI_SCREEN_WORLD;
        else if (i == 1)
        {
            options_return = LIBMATTI_UI_SCREEN_PAUSE;
            options_page = 0;
            options_scroll = 0;
            screen = LIBMATTI_UI_SCREEN_OPTIONS;
        }
        else if (i == 2)
        {
            mods_return = LIBMATTI_UI_SCREEN_PAUSE;
            mods_scroll = 0;
            screen = LIBMATTI_UI_SCREEN_MODS;
        }
        else
            screen = LIBMATTI_UI_SCREEN_TITLE;
        return;
    }
}

static void click_select_world(int x, int y)
{
    select_rebuild_filter();

    // Java: the 200x20 search box in the header has the initial focus.
    if (in_rect(x, y, LIBMATTI_UI_GuiWidth() / 2 - 100, 22, 200, 20))
    {
        select_search_focused = 1;
        return;
    }
    select_search_focused = 0;

    int list_x, list_y, list_w, list_h;
    select_list_rect(&list_x, &list_y, &list_w, &list_h);
    int rows = world_visible_rows();
    int row_x = select_row_left();
    if (x >= row_x && x < row_x + SELECT_ROW_WIDTH && y >= list_y + 2
        && y < list_y + 2 + rows * SELECT_ROW_HEIGHT)
    {
        int row = (y - (list_y + 2)) / SELECT_ROW_HEIGHT;
        int position = world_scroll + row;
        if (row >= 0 && row < rows && position >= 0 && position < select_filter_count)
        {
            int index = select_filter[position];
            // Java: clicking the 32x32 icon joins immediately; double-clicking
            // anywhere in the row does the same.
            int icon = x < row_x + 2 + 32;
            double now = LIBMATTI_UI_Time();
            int activate = icon || (index == world_selected && last_world_click_index == index
                                    && now - last_world_click <= 0.45);
            world_selected = index;
            last_world_click = now;
            last_world_click_index = index;
            ensure_world_visible();
            if (activate)
                launch_world(index);
        }
        return;
    }

    for (int i = 0; i < 2; i++)
    {
        int bx, by, bw, bh;
        select_footer_rect(i, &bx, &by, &bw, &bh);
        if (!in_rect(x, y, bx, by, bw, bh))
            continue;
        if (i == 0)
        {
            if (select_position_of(world_selected) >= 0)
                launch_world(world_selected);
        }
        else
            open_create_screen(-1);
        return;
    }

    for (int i = 0; i < 4; i++)
    {
        int bx, by, bw, bh;
        select_footer_rect(2 + i, &bx, &by, &bw, &bh);
        if (!in_rect(x, y, bx, by, bw, bh))
            continue;
        if (i == 3)
        {
            screen = LIBMATTI_UI_SCREEN_TITLE;
            return;
        }
        if (select_position_of(world_selected) < 0)
            return;
        if (i == 0)
            open_create_screen(world_selected);
        else if (i == 1)
            screen = LIBMATTI_UI_SCREEN_CONFIRM_DELETE;
        else
        {
            int copy = world_store_copy(world_selected);
            if (copy >= 0)
            {
                world_selected = copy;
                select_rebuild_filter();
                ensure_world_visible();
            }
        }
        return;
    }
}

static void click_create_world(int x, int y)
{
    int center = LIBMATTI_UI_GuiWidth() / 2;
    int tab_width = create_tab_width();
    int tabs_x = create_tabs_x();
    for (int i = 0; i < CREATE_TAB_COUNT; i++)
    {
        if (in_rect(x, y, tabs_x + i * tab_width, 0, tab_width, CREATE_TAB_HEIGHT))
        {
            create_tab = i;
            return;
        }
    }

    int footer_y = create_footer_y();
    if (in_rect(x, y, center - 154, footer_y, 150, 20))
    {
        create_submit();
        return;
    }
    if (in_rect(x, y, center + 4, footer_y, 150, 20))
    {
        editing_world = -1;
        create_error[0] = '\0';
        screen = LIBMATTI_UI_SCREEN_SELECT_WORLD;
        return;
    }

    if (create_tab == 0)
    {
        int game_y = create_game_y();
        int left = center - 105;
        if (in_rect(x, y, left + 1, game_y + 13, 208, 20))
        {
            create_focused = 1;
            create_seed_focused = 0;
            create_name_selected = 0;
            create_seed_selected = 0;
            return;
        }
        if (in_rect(x, y, left, game_y + 41, 210, 20))
        {
            create_game_mode = create_game_mode == 0 ? 2 : (create_game_mode == 2 ? 1 : 0);
            return;
        }
        if (in_rect(x, y, left, game_y + 69, 210, 20))
        {
            create_difficulty = (create_difficulty + 1) % 4;
            return;
        }
        if (in_rect(x, y, left, game_y + 97, 210, 20))
        {
            create_cheats = !create_cheats;
            return;
        }
    }
    else if (create_tab == 1)
    {
        int world_y = create_world_y();
        int left = center - 155;
        if (in_rect(x, y, left, world_y, 150, 20))
        {
            create_world_type = (create_world_type + 1) % 2;
            return;
        }
        if (in_rect(x, y, left + 1, world_y + 41, 308, 20))
        {
            create_seed_focused = 1;
            create_focused = 0;
            create_name_selected = 0;
            create_seed_selected = 0;
            return;
        }
        if (in_rect(x, y, left, world_y + 69, 150, 20))
        {
            create_generate_structures = !create_generate_structures;
            return;
        }
        if (in_rect(x, y, left + 160, world_y + 69, 150, 20))
        {
            create_bonus_chest = !create_bonus_chest;
            return;
        }
    }
}

static void click_confirm_delete(int x, int y)
{
    int center = LIBMATTI_UI_GuiWidth() / 2;
    int delete_y = LIBMATTI_UI_GuiHeight() - 46;
    if (in_rect(x, y, center - 100, delete_y, 200, 20))
    {
        world_store_delete(world_selected);
        screen = LIBMATTI_UI_SCREEN_SELECT_WORLD;
        return;
    }
    int cancel_y = LIBMATTI_UI_GuiHeight() - 22;
    if (in_rect(x, y, center - 100, cancel_y, 200, 20))
        screen = LIBMATTI_UI_SCREEN_SELECT_WORLD;
}

static void select_append_character(char character)
{
    size_t length = strlen(select_search);
    if (length + 1 >= sizeof(select_search))
        return;
    select_search[length] = character;
    select_search[length + 1] = '\0';
    select_rebuild_filter();
    ensure_world_visible();
}

static void select_text_input(double now)
{
    if (!select_search_focused)
        return;

    int shift = LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_LEFT_SHIFT)
                || LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_RIGHT_SHIFT);
    for (int key = 'A'; key <= 'Z'; key++)
    {
        if (text_key_event(key, now))
            select_append_character((char) (shift ? key : key + ('a' - 'A')));
    }
    for (int key = '0'; key <= '9'; key++)
    {
        if (text_key_event(key, now))
            select_append_character((char) key);
    }
    if (text_key_event(32, now))
        select_append_character(' ');
    if (text_key_event(45, now))
        select_append_character(shift ? '_' : '-');
    if (text_key_event(46, now))
        select_append_character('.');
    if (text_key_event(39, now))
        select_append_character('\'');

    if (text_key_event(LIBMATTI_UI_KEY_BACKSPACE, now) || text_key_event(LIBMATTI_UI_KEY_DELETE, now))
    {
        size_t length = strlen(select_search);
        if (length > 0)
        {
            select_search[length - 1] = '\0';
            select_rebuild_filter();
            ensure_world_visible();
        }
    }
}

static void update_select_keys(double now)
{
    select_rebuild_filter();
    if (select_filter_count <= 0)
        return;

    int position = select_position_of(world_selected);
    if (text_key_event(LIBMATTI_UI_KEY_UP, now))
    {
        if (position < 0)
            position = 0;
        else if (position > 0)
            position--;
        world_selected = select_filter[position];
        ensure_world_visible();
    }
    if (text_key_event(LIBMATTI_UI_KEY_DOWN, now))
    {
        if (position < 0)
            position = 0;
        else if (position + 1 < select_filter_count)
            position++;
        world_selected = select_filter[position];
        ensure_world_visible();
    }
    if (text_key_event(LIBMATTI_UI_KEY_ENTER, now) && select_position_of(world_selected) >= 0)
        launch_world(world_selected);
}

void LIBMATTI_UI_MainWindow_Update(void)
{
    ensure_assets();
    int scale = LIBMATTI_UI_GuiScale();
    mouse_gui_x = LIBMATTI_UI_MouseX() / (scale > 0 ? scale : 1);
    mouse_gui_y = LIBMATTI_UI_MouseY() / (scale > 0 ? scale : 1);
    double now = LIBMATTI_UI_Time();

    int mouse_down = LIBMATTI_UI_MouseDown(LIBMATTI_UI_MOUSE_LEFT);
    int clicked = mouse_down && !previous_mouse_down;
    previous_mouse_down = mouse_down;

    int escape_down = LIBMATTI_UI_KeyDown(LIBMATTI_UI_KEY_ESCAPE);
    int escape = escape_down && !previous_escape;
    previous_escape = escape_down;

    if (escape)
    {
        switch (screen)
        {
            case LIBMATTI_UI_SCREEN_TITLE: should_close = 1; break;
            case LIBMATTI_UI_SCREEN_OPTIONS:
                if (options_page > 0)
                {
                    options_page = 0;
                    options_scroll = 0;
                }
                else
                    screen = options_return;
                break;
            case LIBMATTI_UI_SCREEN_MODS: screen = mods_return; break;
            case LIBMATTI_UI_SCREEN_SELECT_WORLD: screen = LIBMATTI_UI_SCREEN_TITLE; break;
            case LIBMATTI_UI_SCREEN_CREATE_WORLD:
            case LIBMATTI_UI_SCREEN_CONFIRM_DELETE:
                screen = LIBMATTI_UI_SCREEN_SELECT_WORLD;
                select_search_focused = 1;
                break;
            case LIBMATTI_UI_SCREEN_PAUSE: screen = LIBMATTI_UI_SCREEN_WORLD; break;
            default: screen = LIBMATTI_UI_SCREEN_PAUSE; break;
        }
        return;
    }

    // Java: Screen.mouseScrolled - vanilla options screens and the mod list
    // scroll their list in 24 px (options) / 36 px (mods) steps per notch.
    menu_wheel_fraction += LIBMATTI_GLFW_glfwConsumeScroll();
    int wheel_steps = (int) menu_wheel_fraction;
    if (wheel_steps != 0)
    {
        menu_wheel_fraction -= wheel_steps;
        if (screen == LIBMATTI_UI_SCREEN_OPTIONS && options_page > 0)
            options_scroll = options_clamp(options_scroll - wheel_steps * 24, 0, options_max_scroll);
        else if (screen == LIBMATTI_UI_SCREEN_MODS)
            mods_scroll = options_clamp(mods_scroll - wheel_steps * 36, 0, mods_max_scroll);
    }

    if (clicked)
    {
        switch (screen)
        {
            case LIBMATTI_UI_SCREEN_TITLE: click_title(mouse_gui_x, mouse_gui_y); break;
            case LIBMATTI_UI_SCREEN_OPTIONS: click_options(mouse_gui_x, mouse_gui_y); break;
            case LIBMATTI_UI_SCREEN_PAUSE: click_pause(mouse_gui_x, mouse_gui_y); break;
            case LIBMATTI_UI_SCREEN_SELECT_WORLD: click_select_world(mouse_gui_x, mouse_gui_y); break;
            case LIBMATTI_UI_SCREEN_CREATE_WORLD: click_create_world(mouse_gui_x, mouse_gui_y); break;
            case LIBMATTI_UI_SCREEN_CONFIRM_DELETE: click_confirm_delete(mouse_gui_x, mouse_gui_y); break;
            case LIBMATTI_UI_SCREEN_MODS:
                if (in_rect(mouse_gui_x, mouse_gui_y, LIBMATTI_UI_GuiWidth() / 2 - 100,
                            LIBMATTI_UI_GuiHeight() - 27, 200, 20))
                    screen = mods_return;
                break;
            default: break;
        }
    }

    if (screen == LIBMATTI_UI_SCREEN_SELECT_WORLD)
    {
        update_select_keys(now);
        select_text_input(now);
    }
    else if (screen == LIBMATTI_UI_SCREEN_CREATE_WORLD)
        text_input_update(now);
}

void LIBMATTI_UI_MainWindow_Draw(double time)
{
    ensure_assets();
    switch (screen)
    {
        case LIBMATTI_UI_SCREEN_OPTIONS: draw_options(); break;
        case LIBMATTI_UI_SCREEN_PAUSE: draw_pause(); break;
        case LIBMATTI_UI_SCREEN_WORLD: draw_world(); break;
        case LIBMATTI_UI_SCREEN_SELECT_WORLD: draw_select_world(time); break;
        case LIBMATTI_UI_SCREEN_CREATE_WORLD: draw_create_world(time); break;
        case LIBMATTI_UI_SCREEN_CONFIRM_DELETE: draw_confirm_delete(); break;
        case LIBMATTI_UI_SCREEN_MODS: draw_mods(); break;
        default: draw_title(time); break;
    }
}
