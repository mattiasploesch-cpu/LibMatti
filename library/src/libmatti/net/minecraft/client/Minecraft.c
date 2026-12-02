



#include <ctype.h>
#include <fcntl.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/resource.h>
#include <unistd.h>



#include "libmatti/net/minecraft/client/Minecraft.h"

#include "libmatti/cpw/modlauncher/LogManager.h"
#include "libmatti/com/mojang/blaze3d/opengl/GlStateManager.h"
#include "libmatti/com/mojang/blaze3d/systems/RenderSystem.h"
#include "libmatti/java/lang/System.h"
#include "libmatti/matti/mixin/MixinHookTable.h"
#include "libmatti/matti_mixin.h"
#include "libmatti/net/minecraft/client/Camera.h"
#include "libmatti/net/minecraft/client/KeyMapping.h"
#include "libmatti/net/minecraft/client/player/LocalPlayer.h"
#include "libmatti/net/minecraft/client/renderer/culling/Frustum.h"
#include "libmatti/net/minecraft/client/renderer/SkyRenderer.h"
#include "libmatti/net/minecraft/client/renderer/CloudRenderer.h"
#include "libmatti/net/minecraft/client/renderer/texture/TextureManager.h"
#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlas.h"
#include "libmatti/net/minecraft/client/renderer/texture/AbstractTexture.h"
#include "libmatti/net/neoforged/fml/earlydisplay/EarlyFramebuffer.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionRenderDispatcher.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionShader.h"
#include "libmatti/net/minecraft/client/renderer/WorldRenderer.h"
#include "libmatti/net/minecraft/client/renderer/FirstPersonRenderer.h"
#include "libmatti/matti/audio/sound.h"
#include "libmatti/net/minecraft/core/SectionPos.h"
#include "libmatti/net/minecraft/client/resources/model/ModelManager.h"
#include "libmatti/net/minecraft/client/renderer/block/BlockRenderDispatcher.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockModels.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockTextures.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaJarResources.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaCelestialTextures.h"
#include "libmatti/net/minecraft/client/resources/model/SpriteGetter.h"
#include "libmatti/net/minecraft/client/renderer/chunk/ChunkSectionLayer.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/level/BlockGetter.h"
#include "libmatti/net/minecraft/world/level/ClipContext.h"
#include "libmatti/net/minecraft/world/phys/BlockHitResult.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/world/level/LevelReader.h"
#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/Bootstrap.h"
#include "libmatti/org/joml/Matrix4f.h"
#include "libmatti/net/neoforged/fml/earlydisplay/FontShader.h"
#include "libmatti/net/neoforged/fml/earlydisplay/SimpleFont.h"
#include "libmatti/net/neoforged/fml/loading/EarlyLoadingScreenController.h"
#include "libmatti/org/lwjgl/glfw/GLFW.h"
#include "libmatti/org/lwjgl/opengl/GL.h"
#include "libmatti/org/lwjgl/opengl/Constants.h"
#include "libmatti/matti/render/render.h"
#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/camera_render_state.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/matti/ui/bridge.h"
#include "libmatti/matti/ui/menu.h"
#include "libmatti/matti/ui/texture.h"
#include "libmatti/matti/ui/block_icon.h"
#include "libmatti/net/minecraft/world/item/CreativeModeTabs.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaItems.h"
#include "libmatti/com/mojang/blaze3d/platform/NativeImage.h"
#include "libmatti/net/minecraft/client/resources/model/SpriteGetter.h"
#include "libmatti/net/minecraft/server/packs/JarPackResources.h"
#include "libmatti/net/minecraft/server/packs/PackLocationInfo.h"

#include <glob.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libmatti/net/minecraft/client/EmbeddedFont.h"

#ifndef MATTI_SOURCE_DIR
#define MATTI_SOURCE_DIR "."
#endif




#ifndef MATTI_SOURCE_DIR
#define MATTI_SOURCE_DIR "."
#endif

// Java: private static final Logger LOGGER = LogUtils.getLogger();
#define LOG(...)                                                                                     \
    do                                                                                               \
    {                                                                                                \
        char msgbuf[512];                                                                            \
        snprintf(msgbuf, sizeof(msgbuf), __VA_ARGS__);                                               \
        LIBMATTI_ML_Logger_Info(LIBMATTI_ML_LogManager_GetLogger(), NULL, msgbuf);                   \
    } while (0)

#define CHAT_MAX_MESSAGES 100
#define CHAT_MAX_LENGTH 256
#define CHAT_HISTORY_SIZE 50
#define CHAT_LINE_MAX 512
#define CHAT_RENDER_MAX 200

typedef struct LIBMATTI_MC_ChatMessage
{
    char text[CHAT_MAX_LENGTH + 1];
    double addedAt;
    uint32_t color;
} LIBMATTI_MC_ChatMessage;

struct LIBMATTI_MC_Minecraft
{
// Java: private final GameConfig gameConfig values we keep
    LIBMATTI_MC_GameConfig config;
    char *launchVersion;
    char *versionType;

// Java: private final Window window (the native GLFW handle)
    long window;

// Java: private final DeltaTracker.Timer deltaTracker
    LIBMATTI_MC_DeltaTracker *deltaTracker;

// Java: private volatile boolean running / public boolean stopped / pause / noRender
    int running;
    int stopped;
    int pause;
    int noRender;
// Frames of the world-loading overlay drawn after the terrain is generated.
    int worldLoadingTicks;
// ---------------------------------------------------------------------
    // F3 debug screen state (Java: DebugScreenOverlay + the Options flags).
    // ---------------------------------------------------------------------
    int debugOpen;
    int debugHitboxes;
    int debugChunkBorders;
    int debugAdvancedTooltips;
    int debugHelp;
    int debugPauseOnLostFocus;
    int debugFocusPaused;
    int debugHadFocus;
    int debugChart;// 0 = off, 1 = frame time, 2 = tick time, 3 = memory
    int debugReportWritten;
    int debugActionsRun;
    unsigned char keyPrev[512];
    float debugFrameMs;
    float debugTickMs;
    long long debugMemoryBytes;
    double debugLastFrameAt;
    double debugMemoryAt;
    double debugStatusUntil;
    char debugStatus[192];
    float debugFrameHistory[240];
    float debugTickHistory[240];
    float debugMemoryHistory[240];
    int debugHistoryIndex;
    int debugHistoryCount;
    // Smoothed LoadingOverlay progress (Java: currentProgress * 0.95 + actual * 0.05).
    float loadingProgress;
    int chunkAuditDone;
    int gameMode;
// Wall-clock start of the initial chunk stream, reported once the overlay
    // hides (MATTI_LOG_WORLD_LOAD); useful for measuring loading regressions.
    long long worldLoadStartMs;
    int worldLoadReported;
    long long worldLoadStreamMs;
    long long worldLoadCompileMs;
    int worldLoadCompiledSections;

// Java: public int frames; private int fps (framerateLimitTracker keeps the
    // real one; the skeleton counts frames over one second)
    int frames;
    int fps;
    double fpsTimerStart;

// Java: private long frameTimeNs
    long long frameTimeNs;

// Java: private final TextureManager textureManager = new TextureManager(this.resourceManager)
    LIBMATTI_MC_TextureManager *textureManager;

// The earlydisplay Monocraft font (Java: MaterializedTheme.fonts["gui"]) the
    // skeleton draws the title line with. NULL when the TTF is unavailable.
    LIBMATTI_FML_SimpleFont *font;

// The font shader (Java: Theme.SHADER_FONT): screen-space quads tinted by
    // the GL_RED glyph texture.
    unsigned int fontProgram;
    int fontScreenSizeLocation;

// Java: private final EarlyFramebuffer framebuffer = new EarlyFramebuffer(
    // LAYOUT_WIDTH, LAYOUT_HEIGHT) - the loading-screen layout is rendered into
    // this offscreen buffer and blitted (vertically flipped) onto the window.
    LIBMATTI_FML_EarlyFramebuffer *framebuffer;



    void *level;

// Backend selection (MATTI_LAYER/MATTI_API): when Vulkan is chosen it owns the
    // visible window and the whole frame. The Vulkan path never creates a GL
    // context, a second window, or GL objects.
    LIBMATTI_Renderer *renderer;
    // The real player-skin arm texture decoded from the vanilla jar (NULL when
    // the procedural arm atlas is used).
    LIBMATTI_B3D_NativeImage *armSkin;
    long long worldMeshRevision;
    int worldAtlasUploaded;
    int worldSkyUploaded;
    int worldMoonPhase;
    int worldCloudRevision;
    int worldArmTextureUploaded;
    int worldBlockTextureUploaded;

// Java: LevelRenderer + ClientChunkCache - the streamed chunk source and the
    // section registry for the world around the player.
    LIBMATTI_MC_WorldRenderer *worldRenderer;

// Java: this.levelRenderer = new LevelRenderer - the section dispatcher the
    // chunk meshes go through (the P4.1 port).
    LIBMATTI_MC_SectionRenderDispatcher *sectionDispatcher;

// Java: this.modelManager - the baked block models (the P4.2 port); the
    // section compiler resolves the block model quads through it.
    LIBMATTI_MC_ModelManager *modelManager;

// Java: this.blockRenderer = new BlockRenderDispatcher(...) - the P4.4
    // facade (BlockColors + the AO ModelBlockRenderer) the section compiler's
    // renderBatched path runs through.
    LIBMATTI_MC_BlockRenderDispatcher *blockRenderer;

// Java: private final Camera camera (GameRenderer owns it in Java; the
    // skeleton keeps it on the Minecraft struct) + the culling frustum the
    // level renderer feeds per frame (the P4.3 port).
    LIBMATTI_MC_Camera camera;
    LIBMATTI_MC_Frustum frustum;
    int frustumInitialized;

// Java: private SkyRenderer skyRenderer (the P4.5 port) + the CELESTIALS
    // atlas the sun/moon quads ride.
    LIBMATTI_MC_SkyRenderer *skyRenderer;
// Java: private final CloudRenderer cloudRenderer (LevelRenderer)
    LIBMATTI_MC_CloudRenderer *cloudRenderer;
    LIBMATTI_MC_TextureAtlas *celestialsAtlas;
// The first-person arm texture is a small procedural skin sheet. Keeping it
    // separate from the block atlas lets the game use the real jar block atlas
    // without patching an extra sprite into Mojang's stitched page.
    LIBMATTI_MC_TextureAtlas *armAtlas;

// Java: the first-person hand/arm pass + the targeted block outline.
    LIBMATTI_MC_FirstPersonRenderer *firstPersonRenderer;

    // Java: private final BlockEntityRenderDispatcher blockEntityRenderDispatcher
    LIBMATTI_MC_BlockEntityRenderDispatcher *blockEntityRenderDispatcher;

    // Vulkan SubmitNodeCollector for BlockEntity rendering
    LIBMATTI_MC_SubmitNodeCollector *vulkanSubmitNodeCollector;
// Java: HitResult - the block the crosshair points at.
    int hasTargetBlock;
    int targetBlockX, targetBlockY, targetBlockZ;
    int targetBlockFace;
// Java: MouseHandler edge detection (place/break once per click).
    int leftMouseDown;
    int rightMouseDown;
// The walk cycle advances while the player is actually moving on the ground.
    float walkPhase;
// Java: ItemInHandRenderer's equip/swing progress. handSwing runs 0..1 over
    // six ticks after an attack/place and drives the one-shot arm swing.
    float handSwing;
// Distance walked since the last footstep, and the previous on-ground state
    // for the landing sound.
    float stepDistance;
    int wasOnGround;

// Java: public LocalPlayer player (the P5.2 port) - the camera rides its
    // entity position/rotation; the skeleton keeps the mouse-look state here
    // (Java: MouseHandler + the smooth-camera fields)
    LIBMATTI_MC_LocalPlayer *localPlayer;
    int mouseLookInitialized;
    int mouseLookEnabled;
    double lastCursorX;
    double lastCursorY;

    // Java: Gui.renderHotbar - the selected slot, the 9 stacks and the offhand
    // slot. A value of 1 means the slot holds the stone stack.
    int hotbarSelected;
    LIBMATTI_MC_Item *hotbarItems[9];
    LIBMATTI_MC_Item *offhandItem;
    int hotbarSwapHeld;
    // Java: CreativeModeInventoryScreen - the open creative tab and its scroll.
    int creativeOpen;
    int creativeTab;
    int creativeScroll;
    int creativeMouseDown;
    int creativeKeyHeld;
    int creativeSuppressEscape;

    // Java: ChatComponent + ChatScreen - the message history, the fading HUD,
    // the input field and the sent-message history for the arrow keys.
    LIBMATTI_MC_ChatMessage chatMessages[CHAT_MAX_MESSAGES];
    int chatMessageCount;
    int chatOpen;
    char chatInput[CHAT_MAX_LENGTH + 1];
    int chatScroll;
    char chatSent[CHAT_HISTORY_SIZE][CHAT_MAX_LENGTH + 1];
    int chatSentCount;
    int chatSentCursor;
    char chatDraft[CHAT_MAX_LENGTH + 1];
    unsigned char chatKeyPrev[512];
    double chatKeyNext[512];
    int chatSuppressEscape;
    int chatQaSent;

    // Java: PauseScreen / GameMenuScreen - Escape opens the game menu instead
    // of stopping the client; the world keeps rendering but stops ticking.
    int pauseMenu;
    unsigned char pauseKeyPrev;
    int pauseMouseDown;
    int quitToTitle;
};

static void chat_clear(LIBMATTI_MC_Minecraft *minecraft);
static int loading_gui_scale(int width, int height);

// Java: the chat history retains the newest 100 messages; the HUD fades them
// out after 10 s and ChatScreen keeps them scrollable.
static void chat_add(LIBMATTI_MC_Minecraft *minecraft, const char *text, uint32_t color)
{
    if (text == NULL)
        return;
    if (minecraft->chatMessageCount >= CHAT_MAX_MESSAGES)
    {
        memmove(&minecraft->chatMessages[0], &minecraft->chatMessages[1],
                sizeof(minecraft->chatMessages[0]) * (CHAT_MAX_MESSAGES - 1));
        minecraft->chatMessageCount = CHAT_MAX_MESSAGES - 1;
    }
    LIBMATTI_MC_ChatMessage *message =
        &minecraft->chatMessages[minecraft->chatMessageCount++];
    snprintf(message->text, sizeof(message->text), "%s", text);
    message->addedAt = LIBMATTI_GLFW_glfwGetTime();
    message->color = color & 0xFFFFFFu;
}

static void chat_clear(LIBMATTI_MC_Minecraft *minecraft)
{
    minecraft->chatMessageCount = 0;
    minecraft->chatScroll = 0;
}

static void chat_add_format(LIBMATTI_MC_Minecraft *minecraft, uint32_t color,
                            const char *format, ...)
{
    char text[CHAT_LINE_MAX];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    chat_add(minecraft, text, color);
}

static const char *chat_player_name(void)
{
    const char *name = getenv("MATTI_USERNAME");
    return name != NULL && name[0] != '\0' ? name : "Player";
}

static void chat_history_store(LIBMATTI_MC_Minecraft *minecraft, const char *text)
{
    if (minecraft->chatSentCount >= CHAT_HISTORY_SIZE)
    {
        memmove(&minecraft->chatSent[0], &minecraft->chatSent[1],
                sizeof(minecraft->chatSent[0]) * (CHAT_HISTORY_SIZE - 1));
        minecraft->chatSentCount = CHAT_HISTORY_SIZE - 1;
    }
    snprintf(minecraft->chatSent[minecraft->chatSentCount], CHAT_MAX_LENGTH + 1, "%s", text);
    minecraft->chatSentCount++;
    minecraft->chatSentCursor = minecraft->chatSentCount;
}

static void chat_execute_command(LIBMATTI_MC_Minecraft *minecraft, const char *command)
{
    char copy[CHAT_LINE_MAX];
    snprintf(copy, sizeof(copy), "%s", command);
    char *verb = strtok(copy, " ");
    if (verb == NULL)
        return;

    if (strcmp(verb, "help") == 0)
    {
        chat_add(minecraft, "Commands:", 0xAAAAAAu);
        chat_add(minecraft, "  /help - list the available commands", 0xAAAAAAu);
        chat_add(minecraft, "  /clear - clear the chat history", 0xAAAAAAu);
        chat_add(minecraft, "  /gamemode <creative|survival|spectator>", 0xAAAAAAu);
        chat_add(minecraft, "  /time set <day|noon|night|midnight|ticks>", 0xAAAAAAu);
        chat_add(minecraft, "  /tp <x> <y> <z>", 0xAAAAAAu);
        return;
    }
    if (strcmp(verb, "clear") == 0)
    {
        chat_clear(minecraft);
        return;
    }
    if (strcmp(verb, "gamemode") == 0)
    {
        char *mode = strtok(NULL, " ");
        int gameMode = -1;
        if (mode != NULL && strcmp(mode, "creative") == 0) gameMode = 1;
        else if (mode != NULL && strcmp(mode, "survival") == 0) gameMode = 0;
        else if (mode != NULL && strcmp(mode, "spectator") == 0) gameMode = 3;
        if (gameMode < 0)
        {
            chat_add(minecraft, "Usage: /gamemode <creative|survival|spectator>", 0xFF5555u);
            return;
        }
        minecraft->gameMode = gameMode;
        if (minecraft->localPlayer != NULL)
        {
            LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
            LIBMATTI_MC_Entity_SetNoPhysics(entity, gameMode == 3);
            LIBMATTI_MC_Abilities *abilities =
                LIBMATTI_MC_Player_GetAbilities(&minecraft->localPlayer->player);
            if (abilities != NULL)
            {
                abilities->invulnerable = 1;
                abilities->instabuild = gameMode == 1;
            }
        }
        chat_add_format(minecraft, 0xAAAAAAu, "Set own game mode to %s mode", mode);
        return;
    }
    if (strcmp(verb, "time") == 0)
    {
        char *set = strtok(NULL, " ");
        char *value = strtok(NULL, " ");
        if (set == NULL || strcmp(set, "set") != 0 || value == NULL)
        {
            chat_add(minecraft, "Usage: /time set <day|noon|night|midnight|ticks>", 0xFF5555u);
            return;
        }
        long time = 0;
        if (strcmp(value, "day") == 0) time = 1000;
        else if (strcmp(value, "noon") == 0) time = 6000;
        else if (strcmp(value, "night") == 0) time = 13000;
        else if (strcmp(value, "midnight") == 0) time = 18000;
        else time = atol(value);
        if (time < 0) time = 0;
        time %= 24000;
        if (minecraft->level != NULL)
            LIBMATTI_MC_Level_SetDayTime((LIBMATTI_MC_Level *) minecraft->level, time);
        chat_add_format(minecraft, 0xAAAAAAu, "Set the time to %ld", time);
        return;
    }
    if (strcmp(verb, "tp") == 0)
    {
        char *xs = strtok(NULL, " ");
        char *ys = strtok(NULL, " ");
        char *zs = strtok(NULL, " ");
        if (xs == NULL || ys == NULL || zs == NULL || minecraft->localPlayer == NULL)
        {
            chat_add(minecraft, "Usage: /tp <x> <y> <z>", 0xFF5555u);
            return;
        }
        LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
        LIBMATTI_MC_Entity_SetPos(entity, atof(xs), atof(ys), atof(zs));
        chat_add_format(minecraft, 0xAAAAAAu, "Teleported to %.2f, %.2f, %.2f", atof(xs),
                        atof(ys), atof(zs));
        return;
    }
    chat_add_format(minecraft, 0xFF5555u, "Unknown or incomplete command: /%s (try /help)",
                    command);
}

static void chat_send(LIBMATTI_MC_Minecraft *minecraft)
{
    char text[CHAT_MAX_LENGTH + 1];
    snprintf(text, sizeof(text), "%s", minecraft->chatInput);
    char *start = text;
    while (*start != '\0' && isspace((unsigned char) *start))
        start++;
    char *end = start + strlen(start);
    while (end > start && isspace((unsigned char) end[-1]))
        *--end = '\0';

    if (*start == '\0')
        return;
    chat_history_store(minecraft, start);
    if (start[0] == '/')
        chat_execute_command(minecraft, start + 1);
    else
        chat_add_format(minecraft, 0xFFFFFFu, "<%s> %s", chat_player_name(), start);
}

static void chat_key_reset(LIBMATTI_MC_Minecraft *minecraft)
{
    memset(minecraft->chatKeyPrev, 0, sizeof(minecraft->chatKeyPrev));
    memset(minecraft->chatKeyNext, 0, sizeof(minecraft->chatKeyNext));
}

static void chat_open_input(LIBMATTI_MC_Minecraft *minecraft, const char *initial)
{
    minecraft->chatOpen = 1;
    snprintf(minecraft->chatInput, sizeof(minecraft->chatInput), "%s",
             initial != NULL ? initial : "");
    minecraft->chatScroll = 0;
    minecraft->chatSentCursor = minecraft->chatSentCount;
    minecraft->chatDraft[0] = '\0';
    chat_key_reset(minecraft);

    // Keys still held from gameplay must not type their character into the
    // freshly opened field (T itself is the most obvious case).
    for (int key = 32; key <= 96; key++)
        minecraft->chatKeyPrev[key] =
            LIBMATTI_GLFW_glfwGetKey(minecraft->window, key) == LIBMATTI_GLFW_PRESS;

    minecraft->mouseLookEnabled = 0;
    LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                   LIBMATTI_GLFW_CURSOR_NORMAL);
    double cx = 0.0, cy = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
    minecraft->lastCursorX = cx;
    minecraft->lastCursorY = cy;
}

static void chat_close_input(LIBMATTI_MC_Minecraft *minecraft, int escape)
{
    minecraft->chatOpen = 0;
    minecraft->chatInput[0] = '\0';
    minecraft->chatScroll = 0;
    minecraft->chatSentCursor = minecraft->chatSentCount;
    minecraft->mouseLookEnabled = 0;
    minecraft->chatSuppressEscape = escape;
    chat_key_reset(minecraft);

    double cx = 0.0, cy = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
    minecraft->lastCursorX = cx;
    minecraft->lastCursorY = cy;
    LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                   LIBMATTI_GLFW_CURSOR_DISABLED);
}

static int chat_key_event(LIBMATTI_MC_Minecraft *minecraft, int key, double now, int repeat)
{
    if (key < 0 || key >= (int) (sizeof(minecraft->chatKeyPrev) / sizeof(minecraft->chatKeyPrev[0])))
        return 0;
    int down =
        LIBMATTI_GLFW_glfwGetKey(minecraft->window, key) == LIBMATTI_GLFW_PRESS;
    if (down && !minecraft->chatKeyPrev[key])
    {
        minecraft->chatKeyPrev[key] = 1;
        minecraft->chatKeyNext[key] = now + 0.40;
        return 1;
    }
    if (down && repeat && now >= minecraft->chatKeyNext[key])
    {
        minecraft->chatKeyNext[key] = now + 0.045;
        return 1;
    }
    if (!down)
        minecraft->chatKeyPrev[key] = 0;
    return 0;
}

static char chat_character_for_key(int key, int shift)
{
    if (key >= 'A' && key <= 'Z')
        return (char) (shift ? key : key + ('a' - 'A'));
    if (key >= '0' && key <= '9')
    {
        static const char shifted[] = ")!@#$%^&*(";
        return shift ? shifted[key - '0'] : (char) key;
    }
    switch (key)
    {
    case 32: return ' ';
    case 39: return shift ? '"' : '\'';
    case 44: return shift ? '<' : ',';
    case 45: return shift ? '_' : '-';
    case 46: return shift ? '>' : '.';
    case 47: return shift ? '?' : '/';
    case 59: return shift ? ':' : ';';
    case 61: return shift ? '+' : '=';
    case 91: return shift ? '{' : '[';
    case 92: return shift ? '|' : '\\';
    case 93: return shift ? '}' : ']';
    case 96: return shift ? '~' : '`';
    default: return 0;
    }
}

static void chat_history_previous(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->chatSentCount <= 0)
        return;
    if (minecraft->chatSentCursor == minecraft->chatSentCount)
        snprintf(minecraft->chatDraft, sizeof(minecraft->chatDraft), "%s",
                 minecraft->chatInput);
    if (minecraft->chatSentCursor > 0)
    {
        minecraft->chatSentCursor--;
        snprintf(minecraft->chatInput, sizeof(minecraft->chatInput), "%s",
                 minecraft->chatSent[minecraft->chatSentCursor]);
    }
}

static void chat_history_next(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->chatSentCursor < minecraft->chatSentCount)
    {
        minecraft->chatSentCursor++;
        snprintf(minecraft->chatInput, sizeof(minecraft->chatInput), "%s",
                 minecraft->chatSentCursor == minecraft->chatSentCount
                     ? minecraft->chatDraft
                     : minecraft->chatSent[minecraft->chatSentCursor]);
    }
}

static void chat_update_input(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->window == 0)
        return;
    double now = LIBMATTI_GLFW_glfwGetTime();

    if (!minecraft->chatOpen)
    {
        if (minecraft->worldLoadingTicks > 0 || minecraft->creativeOpen
            || minecraft->debugFocusPaused)
            return;
        if (LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_F3)
            == LIBMATTI_GLFW_PRESS)
            return;
        if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_T, now, 0))
            chat_open_input(minecraft, "");
        else if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_SLASH, now, 0))
            chat_open_input(minecraft, "/");
        return;
    }

    // Java: ChatScreen.mouseScrolled moves the scrolled line count; consume the
    // wheel before the hotbar sees it.
    double wheel = LIBMATTI_GLFW_glfwConsumeScroll();
    if (wheel > 0.0)
        minecraft->chatScroll += (int) wheel;
    else if (wheel < 0.0)
        minecraft->chatScroll += (int) wheel;
    if (minecraft->chatScroll < 0)
        minecraft->chatScroll = 0;

    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_ESCAPE, now, 0))
    {
        chat_close_input(minecraft, 1);
        return;
    }
    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_ENTER, now, 0)
        || chat_key_event(minecraft, LIBMATTI_GLFW_KEY_KP_ENTER, now, 0))
    {
        chat_send(minecraft);
        chat_close_input(minecraft, 0);
        return;
    }

    size_t length = strlen(minecraft->chatInput);
    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_BACKSPACE, now, 1)
        || chat_key_event(minecraft, LIBMATTI_GLFW_KEY_DELETE, now, 1))
    {
        if (length > 0)
            minecraft->chatInput[length - 1] = '\0';
    }

    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_UP, now, 1))
        chat_history_previous(minecraft);
    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_DOWN, now, 1))
        chat_history_next(minecraft);
    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_PAGE_UP, now, 1))
        minecraft->chatScroll += 5;
    if (chat_key_event(minecraft, LIBMATTI_GLFW_KEY_PAGE_DOWN, now, 1))
        minecraft->chatScroll -= 5;
    if (minecraft->chatScroll < 0)
        minecraft->chatScroll = 0;

    int shift = LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_LEFT_SHIFT)
                    == LIBMATTI_GLFW_PRESS
                || LIBMATTI_GLFW_glfwGetKey(minecraft->window, 344) == LIBMATTI_GLFW_PRESS;
    length = strlen(minecraft->chatInput);
    for (int key = 32; key <= 96 && length < CHAT_MAX_LENGTH; key++)
    {
        if (!chat_key_event(minecraft, key, now, 1))
            continue;
        char character = chat_character_for_key(key, shift);
        if (character == 0)
            continue;
        minecraft->chatInput[length++] = character;
        minecraft->chatInput[length] = '\0';
    }
}

// Java: ChatComponent.addMessage - wrap at the 320 px chat width and keep the
// last 20 lines. Returns the number of wrapped segments.
static int chat_wrap_text(const char *text, int max_width, int scale,
                          char out[][CHAT_LINE_MAX], int max_lines)
{
    int count = 0;
    char line[CHAT_LINE_MAX];
    int length = 0, width = 0, last_space = -1;
    line[0] = '\0';

    for (const char *p = text;; p++)
    {
        unsigned char character = (unsigned char) *p;
        if (character == '\n' || character == '\0')
        {
            if (count < max_lines)
                snprintf(out[count], CHAT_LINE_MAX, "%s", line);
            count++;
            length = 0;
            width = 0;
            last_space = -1;
            line[0] = '\0';
            if (character == '\0')
                break;
            continue;
        }

        char glyph[2] = {(char) character, '\0'};
        int glyph_width = LIBMATTI_UI_TextWidth(glyph, scale);
        if (width + glyph_width > max_width && length > 0)
        {
            if (last_space > 0)
            {
                char carry[CHAT_LINE_MAX];
                snprintf(carry, sizeof(carry), "%s", line + last_space + 1);
                line[last_space] = '\0';
                if (count < max_lines)
                    snprintf(out[count], CHAT_LINE_MAX, "%s", line);
                count++;
                snprintf(line, sizeof(line), "%s", carry);
                length = (int) strlen(line);
                width = LIBMATTI_UI_TextWidth(line, scale);
                last_space = -1;
                for (int i = 0; i < length; i++)
                    if (line[i] == ' ')
                        last_space = i;
            }
            else
            {
                if (count < max_lines)
                    snprintf(out[count], CHAT_LINE_MAX, "%s", line);
                count++;
                length = 0;
                width = 0;
                last_space = -1;
                line[0] = '\0';
            }
            if (count >= max_lines)
                break;
        }

        if (length < CHAT_LINE_MAX - 1)
        {
            line[length++] = (char) character;
            line[length] = '\0';
            width += glyph_width;
            if (character == ' ')
                last_space = length - 1;
        }
    }
    return count > max_lines ? max_lines : count;
}

static void hud_draw_chat(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                          int height)
{
    int gui = loading_gui_scale(width, height);
    int gui_width = width / gui;
    int gui_height = height / gui;
    int visible = (gui_height - 26) / 9;
    if (visible > 20)
        visible = 20;
    if (visible < 1)
        visible = 1;

    // Java: the chat width setting defaults to 320 GUI pixels; TextWidth works
    // in framebuffer pixels, so the limit needs the GUI scale applied.
    int max_width = 320 * gui;
    if ((gui_width - 8) * gui < max_width)
        max_width = (gui_width - 8) * gui;
    if (max_width < 40 * gui)
        max_width = 40 * gui;

    static char lines[CHAT_RENDER_MAX][CHAT_LINE_MAX];
    static uint32_t colors[CHAT_RENDER_MAX];
    static unsigned char alphas[CHAT_RENDER_MAX];
    static unsigned char backgrounds[CHAT_RENDER_MAX];
    int collected = 0;
    int skip = minecraft->chatOpen ? minecraft->chatScroll : 0;
    double now = LIBMATTI_GLFW_glfwGetTime();

    for (int i = minecraft->chatMessageCount - 1; i >= 0 && collected < visible; i--)
    {
        LIBMATTI_MC_ChatMessage *message = &minecraft->chatMessages[i];
        double age = now - message->addedAt;
        float fade = 1.0f;
        if (!minecraft->chatOpen)
        {
            if (age >= 11.0)
                continue;
            if (age > 10.0)
                fade = (float) (11.0 - age);
        }

        char segments[16][CHAT_LINE_MAX];
        int segment_count = chat_wrap_text(message->text, max_width, gui, segments, 16);
        // Newest-first collection: walking the segments backwards makes the
        // later global reverse restore the reading order again.
        for (int s = segment_count - 1; s >= 0; s--)
        {
            if (skip > 0)
            {
                skip--;
                continue;
            }
            if (collected >= visible)
                break;
            snprintf(lines[collected], CHAT_LINE_MAX, "%s", segments[s]);
            colors[collected] = message->color;
            float alpha = fade * 255.0f;
            if (alpha < 0.0f) alpha = 0.0f;
            if (alpha > 255.0f) alpha = 255.0f;
            alphas[collected] = (unsigned char) alpha;
            // Java: ChatComponent.getBackgroundColor - 30% black that fades
            // out over the ten seconds the message stays on screen.
            double background_fade = 1.0 - age / 10.0;
            if (minecraft->chatOpen)
                background_fade = 1.0;
            if (background_fade < 0.0) background_fade = 0.0;
            if (background_fade > 1.0) background_fade = 1.0;
            backgrounds[collected] = (unsigned char) (76.0 * background_fade);
            collected++;
        }
    }
    if (skip > 0 && minecraft->chatOpen)
    {
        minecraft->chatScroll -= skip;
        if (minecraft->chatScroll < 0)
            minecraft->chatScroll = 0;
    }

    // Vanilla ChatComponent anchors the newest line at height - 48 and walks
    // upwards; the old port drew the history at y=2 in the top-left corner.
    int text_x = 2 * gui;
    int y = gui_height - 48 - (collected - 1) * 9;
    for (int i = collected - 1; i >= 0; i--)
    {
        unsigned int alpha = alphas[i];
        uint32_t text_color = (alpha << 24) | colors[i];
        int text_width = LIBMATTI_UI_TextWidth(lines[i], gui);
        uint32_t background = (uint32_t) backgrounds[i] << 24;
        // Java: fill(-2, -2, width + 4, 9) relative to the text origin (2, y).
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, 0, (y - 1) * gui,
                                     text_width + 4 * gui, 9 * gui, background);
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, lines[i], text_x, y * gui,
                                     text_color, gui, 1);
        y += 9;
    }

    if (!minecraft->chatOpen)
        return;

    // Java: ChatScreen.render - a 14 px high strip across the full window,
    // with the EditBox text starting at x=4 and scrolling horizontally when
    // the draft is wider than the field. The old port drew a 12 px strip
    // inset by two pixels and let the text run past the right edge.
    int bar_y = gui_height - 14;
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, 0, bar_y * gui, width,
                                 14 * gui, 0x80000000u);
    char shown_input[CHAT_MAX_LENGTH + 1];
    snprintf(shown_input, sizeof(shown_input), "%s", minecraft->chatInput);
    const char *visible_input = shown_input;
    int input_pixel_width = (gui_width - 8) * gui;
    while (visible_input[0] != '\0'
           && LIBMATTI_UI_TextWidth(visible_input, gui) > input_pixel_width)
        visible_input++;
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, visible_input, 4 * gui,
                                 (bar_y + 2) * gui, 0xFFFFFFFFu, gui, 1);
    int caret_x = 4 * gui + LIBMATTI_UI_TextWidth(visible_input, gui);
    if (fmod(now, 1.0) < 0.5)
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, "_", caret_x, (bar_y + 2) * gui,
                                     0xFFFFFFFFu, gui, 1);
}

// Java: GameRenderer.renderLevel - "Matrix4f matrix4f1 = new Matrix4f()
// .rotation(quaternionf)" with quaternionf = camera.rotation().conjugate():
// the view ROTATION, and the camera position enters through the PoseStack
// translate(-camera) the level path applies. The port folds that translation
// into the view's translation column: the struct is JOML column-major
// (mCR = column C, row R), so the GL translation slots are m30/m31/m32 and
// the per-column constants are -dot(row, camPos) for the right/up rows and
// +dot(forward, camPos) for the -forward row (V * p = R^T * (p - camPos)).
// The rows are right/up/-forward with right = -left (the camera's left is
// screen-left); that 3x3 IS the inverse camera rotation.
void LIBMATTI_MC_GameRenderer_BuildRotationMatrix(const LIBMATTI_MC_Camera *camera, LIBMATTI_JOML_Matrix4f *view)
{
    const LIBMATTI_JOML_Vector3f *f = LIBMATTI_MC_Camera_ForwardVector(camera);
    const LIBMATTI_JOML_Vector3f *u = LIBMATTI_MC_Camera_UpVector(camera);
    const LIBMATTI_JOML_Vector3f *l = LIBMATTI_MC_Camera_LeftVector(camera);
    float rx = -l->x, ry = -l->y, rz = -l->z;
    float cx = (float) camera->x, cy = (float) camera->y, cz = (float) camera->z;


    view->m00 = rx; view->m01 = u->x; view->m02 = -f->x; view->m03 = 0.0f;
    view->m10 = ry; view->m11 = u->y; view->m12 = -f->y; view->m13 = 0.0f;
    view->m20 = rz; view->m21 = u->z; view->m22 = -f->z; view->m23 = 0.0f;


    view->m30 = -(rx * cx + ry * cy + rz * cz);
    view->m31 = -(u->x * cx + u->y * cy + u->z * cz);
    view->m32 = (f->x * cx + f->y * cy + f->z * cz);
    view->m33 = 1.0f;
}






// Java: the ModelManager model lookup the compiler consults per block - the
// block's registry key path maps onto the model id ("block/<path>").
static const LIBMATTI_MC_QuadCollection *model_for_block(void *userdata, const LIBMATTI_MC_Block *block)
{
    LIBMATTI_MC_ModelManager *manager = (LIBMATTI_MC_ModelManager *) userdata;
    LIBMATTI_MC_ResourceKey *key = LIBMATTI_MC_Block_GetKey(block);
    if (key == NULL)
        return NULL;
// Java: ResourceKey.location() - the identifier directly (no ToString parse).
    char modelId[160];
    // The baked registry stores fully qualified ids ("minecraft:block/stone").
    // A bare "block/stone" never matched, which sent every block through the
    // fallback cube and made the atlas appear as a debug texture.
    snprintf(modelId, sizeof(modelId), "minecraft:block/%s",
             LIBMATTI_MC_Identifier_GetPath(key->identifier));
    const LIBMATTI_MC_QuadCollection *model = LIBMATTI_MC_ModelManager_GetModel(manager, modelId);
    return model;
}

// Java: the sprite-rect resolver - the block's model sprite rect for the face
// UVs (the atlas texture "block/<path>").
static void sprite_rect_for_block(void *userdata, const LIBMATTI_MC_Block *block, float uv[4])
{
    LIBMATTI_MC_ModelManager *manager = (LIBMATTI_MC_ModelManager *) userdata;
    LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_ModelManager_GetAtlas(manager);
    if (atlas == NULL)
        return;

    LIBMATTI_MC_ResourceKey *key = LIBMATTI_MC_Block_GetKey(block);
    if (key == NULL)
        return;
// Java: ResourceKey.location() - the identifier directly (no ToString parse).
    char textureId[160];
    snprintf(textureId, sizeof(textureId), "minecraft:block/%s",
             LIBMATTI_MC_Identifier_GetPath(key->identifier));
    if (!LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, textureId, uv))
    {
        // An unknown model texture must not fall back to the whole 0..1 atlas
        // page (which shows transparent padding and random sprites). Use the
        // stone tile as the visible missing-texture stand-in instead.
        if (!LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "minecraft:block/stone", uv)
            && !LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/stone", uv))
        {
            uv[0] = 0.0f;
            uv[1] = 0.0f;
            uv[2] = 1.0f;
            uv[3] = 1.0f;
        }
    }
    return;
}

// Java: public static Minecraft getInstance()
static LIBMATTI_MC_Minecraft *instance = NULL;

LIBMATTI_MC_Minecraft *LIBMATTI_MC_Minecraft_GetInstance(void)
{
    return instance;
}

float LIBMATTI_MC_Minecraft_GetTickTargetMillis(float msPerTick)
{
// Java: getTickTargetMillis returns the mspt override when set; the default
    // run keeps 50 ms.
    (void) msPerTick;
    return msPerTick;
}

// Java: private String createTitle() - "Minecraft*" + version name; the
// modification check and server suffix are game-port content.
static char *createTitle(const LIBMATTI_MC_Minecraft *minecraft)
{
    const char *modified = "";
    const char *version = LIBMATTI_MC_VERSION_STRING;
    size_t size = strlen("Minecraft") + strlen(modified) + 2 + strlen(version);
    char *title = malloc(size);
    snprintf(title, size, "Minecraft%s %s", modified, version);
    return title;
}






static LIBMATTI_FML_SimpleFont *load_font(void);

static long take_over_window(LIBMATTI_FML_EarlyLoadingScreenController *earlyLoadingScreen, const char *title)
{
// Java: long window = earlyLoadingScreen.takeOverGlfwWindow();
    long window = LIBMATTI_FML_EarlyLoadingScreenController_TakeOverGlfwWindow(earlyLoadingScreen);




    if (window == 0)
        return 0;

// Java: GLFW.glfwSetWindowTitle(window, title);
    LIBMATTI_GLFW_glfwSetWindowTitle(window, title);

    int x = 0, y = 0;
    LIBMATTI_GLFW_glfwGetWindowPos(window, &x, &y);

    int width = 0, height = 0;
    LIBMATTI_GLFW_glfwGetWindowSize(window, &width, &height);
// Java: the window height and width can be 0 if minimized
    if (width < 1) width = 1;
    if (height < 1) height = 1;
    (void) x;
    (void) y;
    return window;
}

// The launcher hands the vanilla jar over in MATTI_VANILLA_JAR. A direct
// ./build/bin run finds it next to the binary or the working directory instead,
// so the game uses the real vanilla textures whenever a jar is present.
static char *first_glob_match(const char *pattern)
{
    glob_t matches;
    memset(&matches, 0, sizeof(matches));
    char *found = NULL;
    if (glob(pattern, 0, NULL, &matches) == 0 && matches.gl_pathc > 0)
        found = strdup(matches.gl_pathv[matches.gl_pathc - 1]);
    globfree(&matches);
    return found;
}

static char *discover_vanilla_jar(void)
{
    const char *configured = getenv("MATTI_VANILLA_JAR");
    if (configured != NULL && configured[0] != '\0')
        return strdup(configured);

    char binaryDirectory[4096];
    binaryDirectory[0] = '\0';
    ssize_t length = readlink("/proc/self/exe", binaryDirectory, sizeof(binaryDirectory) - 1);
    if (length > 0)
    {
        binaryDirectory[length] = '\0';
        char *slash = strrchr(binaryDirectory, '/');
        if (slash != NULL)
            *slash = '\0';
    }

    static const char *relative[] = {"versions/*/client.jar", "client.jar", "vanilla.jar"};
    for (size_t i = 0; i < sizeof(relative) / sizeof(relative[0]); i++)
    {
        char *found = first_glob_match(relative[i]);
        if (found != NULL)
            return found;
        if (binaryDirectory[0] != '\0')
        {
            char pattern[8192];
            snprintf(pattern, sizeof(pattern), "%s/%s", binaryDirectory, relative[i]);
            found = first_glob_match(pattern);
            if (found != NULL)
                return found;
        }
    }

    // The launcher instance layout is <instance>/game and the downloaded jar
    // lives in <root>/vanilla/client.jar. The game process starts in the
    // instance directory, so also probe the parent and the standard user
    // data location before falling back to the tiny procedural atlas.
    static const char *roots[] = {
        "../vanilla/client.jar",
        "vanilla/client.jar",
        ".local/share/matticraft/vanilla/client.jar",
        "../.local/share/matticraft/vanilla/client.jar",
        "vendor/MCP-Reborn/projects/mcp/build/mcp/downloadClient/client.jar",
        "../vendor/MCP-Reborn/projects/mcp/build/mcp/downloadClient/client.jar",
        "../../vendor/MCP-Reborn/projects/mcp/build/mcp/downloadClient/client.jar",
        "../../../vendor/MCP-Reborn/projects/mcp/build/mcp/downloadClient/client.jar",
        "../../../../vendor/MCP-Reborn/projects/mcp/build/mcp/downloadClient/client.jar",
        "minecraft.jar",
        "../minecraft.jar",
        "../../minecraft.jar",
        "build/bin/minecraft.jar",
        "../build/bin/minecraft.jar",
        "../../build/bin/minecraft.jar",
    };
    for (size_t i = 0; i < sizeof(roots) / sizeof(roots[0]); i++)
    {
        char *found = first_glob_match(roots[i]);
        if (found != NULL)
            return found;
        if (binaryDirectory[0] != '\0')
        {
            char pattern[8192];
            snprintf(pattern, sizeof(pattern), "%s/%s", binaryDirectory, roots[i]);
            found = first_glob_match(pattern);
            if (found != NULL)
                return found;
        }
    }
    const char *home = getenv("HOME");
    if (home != NULL && home[0] != '\0')
    {
        char pattern[8192];
        snprintf(pattern, sizeof(pattern), "%s/.local/share/matticraft/vanilla/client.jar", home);
        char *found = first_glob_match(pattern);
        if (found != NULL)
            return found;
    }
    return NULL;
}

// The vanilla player skin is a real texture, not a procedural stand-in. Crop
// the classic right-arm front face (44, 20 / 4x12) and stretch it to the 16x16
// rectangle the first-person arm box maps onto every face.
static LIBMATTI_B3D_NativeImage *load_player_arm_skin(const char *jarPath)
{
    if (jarPath == NULL || jarPath[0] == '\0')
        return NULL;
    LIBMATTI_MC_PackLocationInfo *location =
        LIBMATTI_MC_PackLocationInfo_New("vanilla", "Matticraft Vanilla",
                                         LIBMATTI_MC_PackSource_Vanilla());
    if (location == NULL)
        return NULL;
    LIBMATTI_MC_JarPackResources *pack = LIBMATTI_MC_JarPackResources_Open(location, jarPath);
    if (pack == NULL)
    {
        LIBMATTI_MC_PackLocationInfo_Free(location);
        return NULL;
    }

    static const char *skins[] = {
        "assets/minecraft/textures/entity/player/wide/steve.png",
        "assets/minecraft/textures/entity/steve.png",
        "assets/minecraft/textures/entity/player/slim/alex.png",
    };
    LIBMATTI_B3D_NativeImage *skin = NULL;
    for (size_t i = 0; i < sizeof(skins) / sizeof(skins[0]) && skin == NULL; i++)
    {
        size_t length = 0;
        const unsigned char *data = LIBMATTI_MC_JarPackResources_Data(pack, skins[i], &length);
        if (data != NULL)
            skin = LIBMATTI_B3D_NativeImage_Read(data, length);
    }
    // JarPackResources owns the location and frees it with the pack.
    LIBMATTI_MC_JarPackResources_Free(pack);

    if (skin == NULL || skin->width < 64 || skin->height < 64 || skin->pixels == NULL)
    {
        LIBMATTI_B3D_NativeImage_Free(skin);
        return NULL;
    }

    LIBMATTI_B3D_NativeImage *arm = LIBMATTI_B3D_NativeImage_New(16, 16, 1);
    if (arm == NULL)
    {
        LIBMATTI_B3D_NativeImage_Free(skin);
        return NULL;
    }
    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            int sourceX = 44 + x * 4 / 16;
            // The 4x12 arm sprite starts with the 4 px shirt sleeve. Crop the
            // skin + hand part (4x8) and flip it vertically: the hand mesh
            // maps v=0 to the far end of the arm, so the hand ends up at the
            // crosshair instead of at the shoulder.
            int sourceY = 31 - y * 8 / 16;
            LIBMATTI_B3D_NativeImage_SetPixel(
                arm, x, y, LIBMATTI_B3D_NativeImage_GetPixel(skin, sourceX, sourceY));
        }
    }
    LIBMATTI_B3D_NativeImage_Free(skin);
    return arm;
}

LIBMATTI_MC_Minecraft *LIBMATTI_MC_Minecraft_New(const LIBMATTI_MC_GameConfig *config)
{
    LIBMATTI_MC_Minecraft *minecraft = calloc(1, sizeof(LIBMATTI_MC_Minecraft));
// Java: private volatile boolean running = true (the field initializer).
    minecraft->running = 1;
    minecraft->config = *config;
    minecraft->launchVersion = strdup(config->game.launchVersion ? config->game.launchVersion : "");
    minecraft->versionType = strdup(config->game.versionType ? config->game.versionType : "release");
    minecraft->gameMode = config->gameMode;
    minecraft->debugPauseOnLostFocus = 1;
    minecraft->hotbarSelected = 0;
    minecraft->hotbarItems[0] = LIBMATTI_MC_VanillaItems_GetByName("STONE");
// QA hooks for the screenshot harness: open the debug screen/overlays
    // without synthesising key presses.
    minecraft->debugOpen = getenv("MATTI_F3") != NULL;
    minecraft->debugHitboxes = getenv("MATTI_F3_HITBOXES") != NULL;
    minecraft->debugChunkBorders = getenv("MATTI_F3_CHUNK_BORDERS") != NULL;
    minecraft->debugHelp = getenv("MATTI_F3_HELP") != NULL;
    if (getenv("MATTI_F3_CHART") != NULL)
    {
        int chart = atoi(getenv("MATTI_F3_CHART"));
        if (chart < 0)
            chart = 0;
        if (chart > 3)
            chart = 3;
        minecraft->debugChart = chart;
    }

// QA hooks for the chat screenshots: open the field and seed a short history.
    const char *chatDraft = getenv("MATTI_CHAT_DRAFT");
    if (getenv("MATTI_CHAT_OPEN") != NULL || chatDraft != NULL)
    {
        minecraft->chatOpen = 1;
        snprintf(minecraft->chatInput, sizeof(minecraft->chatInput), "%s",
                 chatDraft != NULL ? chatDraft : "");
    }
    if (getenv("MATTI_CHAT_DEMO") != NULL)
    {
        chat_add(minecraft, "<Steve> Welcome to Matticraft!", 0xFFFFFFu);
        chat_add(minecraft, "<Alex> The chat now fades and scrolls like vanilla.",
                 0xFFFFFFu);
        chat_add(minecraft, "<Steve> Press T to chat, / for commands.", 0xFFFFFFu);
    }
    minecraft->pauseMenu = getenv("MATTI_PAUSE_OPEN") != NULL;

// Java: this.deltaTracker = new DeltaTracker.Timer(20.0F, 0L, this::getTickTargetMillis);
    minecraft->deltaTracker = LIBMATTI_MC_DeltaTracker_Timer_New(20.0f, LIBMATTI_MC_Minecraft_GetTickTargetMillis);

// Java: the Camera field initializer (GameRenderer's camera).
    // The skeleton spawn: first-person on the platform (eye at feet 65 +
    // 1.62 eye height). Like the old skeleton camera: yaw 180 faces north
    // (-Z), the spawn eye at z=24 looks straight at the platform (z 0..16).
    LIBMATTI_MC_Camera_Init(&minecraft->camera);
    // Java: the default spawn yaw is 0 (south, +Z), slightly downhill.
    LIBMATTI_MC_Camera_SetRotation(&minecraft->camera, 0.0f, 10.0f);
    LIBMATTI_MC_Camera_SetPosition(&minecraft->camera, 8.0, 65.0 + 1.62, 8.0);
    minecraft->frustumInitialized = 0;
    int spawnX = 8;
    int spawnZ = 8;
    int spawnY = 65;
    float spawnYaw = 0.0f;

// ---- Window init (com.mojang.blaze3d.platform.Window) -----------------
    // Java: Window.init - glfwSetErrorCallback, checkGlfwError
    if (LIBMATTI_GLFW_glfwInit() != LIBMATTI_GLFW_TRUE)
    {
        const char *description = NULL;
        LIBMATTI_GLFW_glfwGetError(&description);
        fprintf(stderr, "[MINECRAFT] ERROR: GLFW init failed: %s\n",
                description ? description : "unknown error");
        free(minecraft->launchVersion);
        free(minecraft->versionType);
        LIBMATTI_MC_DeltaTracker_Free(minecraft->deltaTracker);
        free(minecraft);
        return NULL;
    }

// Java: Window.init picks the graphics API. MATTI_LAYER/MATTI_API mirror the
    // renderer selection (native:opengl / native:vulkan): Vulkan takes over the
    // window and the world pass, OpenGL keeps the legacy context path.
    const char *requestedLayer = getenv("MATTI_LAYER");
    const char *requestedApi = getenv("MATTI_API");
    int requestVulkan = requestedApi != NULL && strcmp(requestedApi, "vulkan") == 0
                        && (requestedLayer == NULL || strcmp(requestedLayer, "sdl") != 0);
    if (requestVulkan)
    {
        LIBMATTI_RenderConfig renderConfig = LIBMATTI_Render_DefaultConfig();
        renderConfig.width = config->display.width;
        renderConfig.height = config->display.height;
        renderConfig.fullscreen = config->display.isFullscreen;
        renderConfig.vsync = 1;
        minecraft->renderer = LIBMATTI_Render_InitVulkan(&renderConfig);
        if (minecraft->renderer != NULL)
        {
            minecraft->window = (long) LIBMATTI_Render_GetNativeWindow(minecraft->renderer);
            LOG("Render backend: %s (%s)", LIBMATTI_Render_GetBackendName(minecraft->renderer),
                LIBMATTI_Render_GetBackendDescription(minecraft->renderer));

            // Create Vulkan SubmitNodeCollector for BlockEntity rendering
            minecraft->vulkanSubmitNodeCollector = LIBMATTI_Render_VulkanCreateSubmitNodeCollector(minecraft->renderer);
            if (minecraft->vulkanSubmitNodeCollector == NULL)
            {
                LOG("Failed to create Vulkan SubmitNodeCollector; BlockEntity rendering will be disabled");
            }
        }
        else
        {
            fprintf(stderr, "[MINECRAFT] Vulkan backend unavailable (%s); using OpenGL\n",
                    LIBMATTI_Render_GetLastError());
        }
    }

    const LIBMATTI_MC_DisplayData *display = &config->display;
    char *title = createTitle(minecraft);

    if (minecraft->renderer != NULL)
    {
        // Vulkan owns the visible window. No OpenGL context and no hidden GL
        // window: the world, hand, lines and UI render through Vulkan, and the
        // atlas/model code is CPU-side.
        LIBMATTI_Render_SetTitle(minecraft->renderer, title);
    }
    else
    {
        // Java: glfwDefaultWindowHints(); Window: client API, context version,
        // forward compat, debug context from the options.
        LIBMATTI_GLFW_glfwDefaultWindowHints();
        LIBMATTI_GLFW_glfwWindowHint(LIBMATTI_GLFW_CLIENT_API, LIBMATTI_GLFW_OPENGL_API);
        LIBMATTI_GLFW_glfwWindowHint(LIBMATTI_GLFW_CONTEXT_VERSION_MAJOR, 3);
        LIBMATTI_GLFW_glfwWindowHint(LIBMATTI_GLFW_CONTEXT_VERSION_MINOR, 2);
        LIBMATTI_GLFW_glfwWindowHint(LIBMATTI_GLFW_OPENGL_PROFILE, LIBMATTI_GLFW_OPENGL_CORE_PROFILE);
        LIBMATTI_GLFW_glfwWindowHint(LIBMATTI_GLFW_OPENGL_FORWARD_COMPAT, LIBMATTI_GLFW_TRUE);
        LIBMATTI_GLFW_glfwWindowHint(LIBMATTI_GLFW_RESIZABLE,
                                     config->display.isFullscreen ? LIBMATTI_GLFW_FALSE
                                                                  : LIBMATTI_GLFW_TRUE);

// Java: this.window = this.virtualScreen.newWindow(displaydata, ..., this.createTitle());
        // (also the fallback when the early window came up headless)
        LIBMATTI_FML_EarlyLoadingScreenController *earlyLoadingScreen =
            LIBMATTI_FML_EarlyLoadingScreenController_Current();
        if (earlyLoadingScreen != NULL && earlyLoadingScreen->takeOverGlfwWindow != NULL)
            minecraft->window = take_over_window(earlyLoadingScreen, title);
        if (minecraft->window == 0)
            minecraft->window = LIBMATTI_GLFW_glfwCreateWindow(display->width, display->height,
                                                               title, 0, 0);
    }
    free(title);

    if (minecraft->window == 0)
    {
        const char *description = NULL;
        LIBMATTI_GLFW_glfwGetError(&description);
        fprintf(stderr, "[MINECRAFT] ERROR: Window creation failed: %s\n",
                description ? description : "unknown error");
        LIBMATTI_GLFW_glfwTerminate();
        free(minecraft->launchVersion);
        free(minecraft->versionType);
        LIBMATTI_MC_DeltaTracker_Free(minecraft->deltaTracker);
        free(minecraft);
        return NULL;
    }

    LIBMATTI_B3D_RenderSystem_InitRenderThread();
    if (minecraft->renderer == NULL)
    {
// Java: Window.init - the GL context + capabilities; RenderSystem.initRenderer
        // resolves the binding and stores the API description (GlDevice ctor path).
        LIBMATTI_GLFW_glfwMakeContextCurrent(minecraft->window);
        LIBMATTI_B3D_RenderSystem_InitRenderer(minecraft->window);
// Java: vsync on by default. On a headless runner the GLX swap with
        // interval 1 never returns (xvfb delivers no vblank), so CI gets interval 0
        // and the loop ticks like on a real display.
        LIBMATTI_GLFW_glfwSwapInterval(getenv("CI") != NULL ? 0 : 1);
    }
    // The Vulkan path has no GL context: only the CPU-side model-view stack
    // state is initialised here.
    LIBMATTI_B3D_RenderSystem_SetupDefaultState();
    LIBMATTI_GLFW_glfwFocusWindow(minecraft->window);
    LIBMATTI_GLFW_glfwShowWindow(minecraft->window);
    // QA hook: open the creative inventory without synthesising the E key.
    if (getenv("MATTI_CREATIVE") != NULL)
    {
        minecraft->creativeOpen = 1;
        if (getenv("MATTI_CREATIVE_TAB") != NULL)
        {
            int tab = atoi(getenv("MATTI_CREATIVE_TAB"));
            if (tab < 0) tab = 0;
            if (tab >= (int) LIBMATTI_MC_CreativeModeTabs_COUNT)
                tab = (int) LIBMATTI_MC_CreativeModeTabs_COUNT - 1;
            minecraft->creativeTab = tab;
        }
        if (getenv("MATTI_CREATIVE_SCROLL") != NULL)
            minecraft->creativeScroll = atoi(getenv("MATTI_CREATIVE_SCROLL"));
        LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                       LIBMATTI_GLFW_CURSOR_NORMAL);
    }

    // Entering a world shows the window before the model bootstrap and the
    // first chunk stream finish. Present one filled frame here so that gap is
    // a loading colour instead of a black window.
    if (minecraft->renderer != NULL)
    {
        // Dirt-brown loading frame instead of a black window during the model
        // and chunk bootstrap (the real loading overlay follows immediately).
        LIBMATTI_Render_Clear(minecraft->renderer, 0xFF2B2119u);
        LIBMATTI_Render_Present(minecraft->renderer);
    }

// Java: fullscreen handling - Window.setMode(displaydata.isFullscreen) calls
    // glfwSetWindowMonitor. Creating the window normally and switching it here
    // also covers the window handed over by the loading screen. This is the
    // path the singleplayer button takes after the Rust UI window closes: the
    // window used to come back at 854x480 even when the launcher asked for
    // fullscreen because the display flag never reached this code.
    if (display->isFullscreen)
    {
        long monitor = LIBMATTI_GLFW_glfwGetPrimaryMonitor();
        int width = display->fullscreenWidthPresent ? display->fullscreenWidth : display->width;
        int height = display->fullscreenHeightPresent ? display->fullscreenHeight : display->height;
        int redBits = 0, greenBits = 0, blueBits = 0, refreshRate = 0;
        if (monitor != 0
            && LIBMATTI_GLFW_glfwGetVideoMode(monitor, &width, &height, &redBits, &greenBits, &blueBits,
                                              &refreshRate))
        {
            LIBMATTI_GLFW_glfwSetWindowMonitor(minecraft->window, monitor, 0, 0, width, height,
                                               refreshRate);
            LOG("Fullscreen window: %dx%d @ %dHz", width, height, refreshRate);
        }
        else
        {
            LOG("Fullscreen requested, but no primary monitor video mode is available");
        }
    }

    if (minecraft->renderer != NULL)
        LOG("Backend library: LWJGL version (port), Vulkan device acquired (no OpenGL context)");
    else
        LOG("Backend library: LWJGL version (port), OpenGL context acquired");    minecraft->textureManager = LIBMATTI_MC_TextureManager_New(NULL);
    LIBMATTI_Sound_Init();

// The earlydisplay font + font shader (Java: MaterializedTheme loads the
    // theme fonts; RenderContext binds Theme.SHADER_FONT for text). Both are
    // optional: without them the skeleton still runs, just without the title.
    minecraft->font = minecraft->renderer == NULL ? load_font() : NULL;
    if (minecraft->font != NULL)
    {
        minecraft->fontProgram = LIBMATTI_FML_FontShader_Compile(&minecraft->fontScreenSizeLocation);
        if (minecraft->fontProgram == 0)
            LOG("Font shader compile failed; title rendering disabled");
// Java: LoadingScreenRenderer ctor - the fixed 854x480 layout buffer
        minecraft->framebuffer = LIBMATTI_FML_EarlyFramebuffer_New(854, 480);
    }

    instance = minecraft;

// Java: this.level = new ClientLevel(...) + levelRenderer.setLevel - the
    // streamed world source below fills the chunks around the player.
    {
        LIBMATTI_MC_Bootstrap_BootStrap();
        LIBMATTI_MC_Level *level = LIBMATTI_MC_Level_New(-64, 384, LIBMATTI_MC_Level_OVERWORLD, true);
        minecraft->level = level;
        minecraft->sectionDispatcher = LIBMATTI_MC_SectionRenderDispatcher_New();

// Java: the bootstrap order - MODEL_ATLAS (the block textures stitch
        // first) then ModelBakery (the models bake against it). The atlas is
        // procedural in the port (VanillaBlockTextures), the models embedded
        // (VanillaModels) - headless-safe, no resource pack on disk.
        LIBMATTI_MC_TextureAtlas *blockAtlas = NULL;
        LIBMATTI_MC_ModelManager *jarModels = NULL;
        char jarStatus[256] = "";
        char *jarPath = discover_vanilla_jar();
        int jarBaked = jarPath != NULL && jarPath[0] != '\0'
                       && LIBMATTI_MC_VanillaJarResources_Bootstrap(
                              jarPath, &blockAtlas, &jarModels, jarStatus, sizeof(jarStatus));
        if (jarBaked && blockAtlas != NULL && jarModels != NULL)
        {
            minecraft->modelManager = jarModels;
            minecraft->armSkin = load_player_arm_skin(jarPath);
            // Java: the HUD reads its widgets straight from the resource pack.
            // Extract the small GUI/font subset so the C texture loader can use
            // the real creative panel and tab sprites instead of flat boxes.
            char uiTextures[600];
            if (LIBMATTI_MC_VanillaJarResources_ExtractUi(jarPath, uiTextures,
                                                          sizeof(uiTextures)))
                setenv("MATTI_UI_ASSETS", uiTextures, 1);
            LOG("Vanilla jar resources: %s", jarStatus);
        }
        else
        {
            if (jarPath != NULL && jarPath[0] != '\0')
                LOG("Vanilla jar resources unavailable (%s); using procedural fallback",
                    jarStatus[0] != '\0' ? jarStatus : "no jar loaded");
            else
                LOG("No vanilla jar found (set MATTI_VANILLA_JAR); using procedural fallback");
            blockAtlas = LIBMATTI_MC_VanillaBlockTextures_Bootstrap(1024);
            minecraft->modelManager = LIBMATTI_MC_ModelManager_New(blockAtlas);
            if (!LIBMATTI_MC_VanillaBlockModels_Bootstrap(minecraft->modelManager))
                LOG("Procedural block models could not be baked");
        }
        free(jarPath);
        // The arm sheet is independent of the block atlas (the jar atlas has
        // no player_arm sprite and must stay untouched).
        minecraft->armAtlas = LIBMATTI_MC_VanillaBlockTextures_Bootstrap(1024);
// The GL hand pass resolves block/player_arm from this sheet. Replace the
        // procedural cell with the real skin crop so both backends render the
        // same arm texture.
        if (minecraft->armSkin != NULL && minecraft->armAtlas != NULL
            && minecraft->armAtlas->base.pixels != NULL)
        {
            float armUv[4];
            if (LIBMATTI_MC_SpriteGetter_SpriteRect(minecraft->armAtlas, "block/player_arm", armUv))
            {
                LIBMATTI_B3D_NativeImage *page = minecraft->armAtlas->base.pixels;
                int cellX = (int) (armUv[0] * (float) page->width + 0.5f);
                int cellY = (int) (armUv[1] * (float) page->height + 0.5f);
                for (int skinY = 0; skinY < minecraft->armSkin->height; skinY++)
                {
                    for (int skinX = 0; skinX < minecraft->armSkin->width; skinX++)
                    {
                        LIBMATTI_B3D_NativeImage_SetPixel(
                            page, cellX + skinX, cellY + skinY,
                            LIBMATTI_B3D_NativeImage_GetPixel(minecraft->armSkin, skinX, skinY));
                    }
                }
            }
        }

        if (minecraft->modelManager != NULL)
        {
            LIBMATTI_MC_SectionRenderDispatcher_SetModelResolver(
                minecraft->sectionDispatcher,
                (const LIBMATTI_MC_QuadCollection * (*)(void *, const LIBMATTI_MC_Block *))
                    model_for_block,
                minecraft->modelManager);
// Java: the sprite-rect resolver rides on the same atlas - the
            // compiler maps the block's model sprite for the face UVs.
            LIBMATTI_MC_SectionRenderDispatcher_SetSpriteResolver(
                minecraft->sectionDispatcher, sprite_rect_for_block, minecraft->modelManager);
        }

// Java: this.blockRenderer = new BlockRenderDispatcher(blockModelShaper,
        // materials, blockColors) - created with the model manager so the
        // compiler's renderBatched path carries AO + tint.
        LIBMATTI_UI_BlockIcon_SetModelManager(minecraft->modelManager);
        LIBMATTI_MC_CreativeModeTabs_Initialize();
        minecraft->blockRenderer = LIBMATTI_MC_BlockRenderDispatcher_New();
        minecraft->sectionDispatcher->compiler->blockRenderer = minecraft->blockRenderer;
        minecraft->blockRenderer->modelForBlock = model_for_block;
        minecraft->blockRenderer->modelUserdata = minecraft->modelManager;
        // QA probe for isolating the smooth-lighting contribution.
        if (getenv("MATTI_NO_AO") != NULL)
            minecraft->blockRenderer->ambientOcclusion = 0;

        // Java's default render distance is 12 chunks; five was so short that
        // the far rows were visibly missing at the edge. Eight keeps the
        // streamed ring wide enough without the memory of a full 12-radius
        // bake in the CPU mesher.
        minecraft->worldRenderer = LIBMATTI_MC_WorldRenderer_NewStreaming(
            level, minecraft->sectionDispatcher, 8, config->worldSeed, config->worldType);
        if (minecraft->worldRenderer != NULL)
        {
            // Vanilla searches for a valid spawn instead of taking the first
            // column. Prefer a dry, flat spot near the origin so the player
            // does not start in a ravine between newly generated mountains.
            int best_slope = 999999;
            int best_distance = 999999;
            int fallback_height = -1;
            for (int dz = -48; dz <= 48; dz += 4)
            {
                for (int dx = -48; dx <= 48; dx += 4)
                {
                    int sx = 8 + dx;
                    int sz = 8 + dz;
                    int sy = LIBMATTI_MC_WorldRenderer_GetSpawnY(minecraft->worldRenderer, sx, sz);
                    if (sy > fallback_height)
                        fallback_height = sy;
                    if (sy <= 65)
                        continue;
                    int low = sy;
                    int high = sy;
                    // Check the wider neighbourhood, not just the four blocks
                    // next to the candidate. The old four-block probe rated the
                    // foot of an 11-block hill as "flat" and spawned the player
                    // nose-first into a wall of terrain on every new world.
                    static const int offsets[16][2] = {
                        {-8, 0}, {8, 0}, {0, -8}, {0, 8},
                        {-4, 0}, {4, 0}, {0, -4}, {0, 4},
                        {-2, 0}, {2, 0}, {0, -2}, {0, 2},
                        {-1, 0}, {1, 0}, {0, -1}, {0, 1}};
                    for (int n = 0; n < 16; n++)
                    {
                        int ny = LIBMATTI_MC_WorldRenderer_GetSpawnY(
                            minecraft->worldRenderer, sx + offsets[n][0], sz + offsets[n][1]);
                        if (ny < low) low = ny;
                        if (ny > high) high = ny;
                    }
                    int slope = high - low;
                    // Prefer a broad, high spot. Slope alone picked the flat
                    // floor of a pit whose rim was eleven blocks high, which
                    // put the camera at the bottom of a crater.
                    int rise = high - sy;
                    if (rise < 0) rise = 0;
                    int dip = sy - low;
                    if (dip < 0) dip = 0;
                    // A high, broad shelf has an open first-person view; a low
                    // pocket is "flat" but looks straight into the surrounding
                    // terraces. Reward elevation and punish a rim above the eye.
                    int score = slope * 4 + rise * 6 + dip * 3 - (sy - 60) * 8;
                    int distance = dx * dx + dz * dz;
                    if (score < best_slope
                        || (score == best_slope && distance < best_distance))
                    {
                        best_slope = score;
                        best_distance = distance;
                        spawnX = sx;
                        spawnZ = sz;
                        spawnY = sy;
                    }
                }
            }
            if (fallback_height > spawnY && best_slope == 999999)
                spawnY = fallback_height;

            // The flatness score above can still put the player at the foot of
            // a one-block terrace: the wall is only two blocks away, so it
            // fills the whole first-person view even though the 8-block probe
            // looked flat. Pick the most open compass direction and make that
            // the spawn yaw. yaw 0 faces +Z; the camera's forward vector is
            // (-sin(yaw), 0, cos(yaw)).
            int best_blocked = 0x7FFFFFFF;
            for (int dir = 0; dir < 8; dir++)
            {
                float yaw = (float) dir * 45.0f;
                float rad = yaw * ((float) M_PI / 180.0f);
                float fx = -sinf(rad);
                float fz = cosf(rad);
                int blocked = 0;
                int highest = spawnY;
                static const int distances[6] = {1, 2, 3, 6, 10, 14};
                for (int n = 0; n < 6; n++)
                {
                    int d = distances[n];
                    int nx = spawnX + (int) lroundf(fx * (float) d);
                    int nz = spawnZ + (int) lroundf(fz * (float) d);
                    int ny = LIBMATTI_MC_WorldRenderer_GetSpawnY(minecraft->worldRenderer, nx, nz);
                    if (ny > highest) highest = ny;
                    int rise = ny - spawnY;
                    if (rise > 0) blocked += rise * rise;
                }
                // Prefer downhill/open ground, with a small bias toward the
                // vanilla south spawn when two directions are equally clear.
                int score = blocked * 8 + (highest - spawnY);
                if (score < best_blocked)
                {
                    best_blocked = score;
                    spawnYaw = yaw;
                }
            }

            // GetSpawnY is the first free block above the highest solid layer.
            // Put the feet there so the player spawns standing on the block
            // instead of falling in from the air.
            LIBMATTI_MC_Camera_SetRotation(&minecraft->camera, spawnYaw, 0.0f);
            LIBMATTI_MC_Camera_SetPosition(&minecraft->camera, (double) spawnX,
                                           (double) spawnY + 1.62, (double) spawnZ);
            LOG("World stream initialized (radius %d, spawn %d,%d,%d yaw %.0f); chunks stream with the loading screen",
                LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer), spawnX, spawnY,
                spawnZ, spawnYaw);
        }
        else
            LOG("World stream initialization failed");

// Java: the CELESTIALS atlas load + this.skyRenderer = new SkyRenderer(
        // textureManager, atlasManager) - the sun/moon quads ride the atlas,
        // the stars/sunrise/discs build once.
        minecraft->celestialsAtlas = LIBMATTI_MC_VanillaCelestialTextures_Bootstrap(1024);
        minecraft->skyRenderer = LIBMATTI_MC_SkyRenderer_New();
        LIBMATTI_MC_SkyRenderer_SetAtlas(minecraft->skyRenderer, minecraft->celestialsAtlas);
        LOG("SkyRenderer ready (atlas=%p)", (void *) minecraft->celestialsAtlas);
// Java: this.cloudRenderer = new CloudRenderer() (the reload listener
        // applies the texture cells once).
        minecraft->cloudRenderer = LIBMATTI_MC_CloudRenderer_New();
        LOG("CloudRenderer ready (%d cells)",
            minecraft->cloudRenderer != NULL ? 1 : 0);

// Java: the first-person hand pass + the block outline.
        minecraft->firstPersonRenderer = LIBMATTI_MC_FirstPersonRenderer_New();
        LOG("FirstPersonRenderer ready (%p)", (void *) minecraft->firstPersonRenderer);

        // Java: this.blockEntityRenderDispatcher = new BlockEntityRenderDispatcher(...)
        minecraft->blockEntityRenderDispatcher = LIBMATTI_MC_BlockEntityRenderDispatcher_New(
            NULL,  // font - will be set later
            NULL,  // entityModelSet
            NULL,  // blockRenderDispatcher
            NULL,  // itemModelResolver
            NULL,  // itemRenderer
            NULL,  // entityRenderer
            NULL,  // materials
            NULL   // playerSkinRenderCache
        );
        LOG("BlockEntityRenderDispatcher ready (%p)", (void *) minecraft->blockEntityRenderDispatcher);
    }

// Java: this.options = new Options(this, ...) - the Options constructor
    // creates the vanilla KeyMappings (key.forward/key.left/...) BEFORE the
    // LocalPlayer/KeyboardInput read them through the Options fields. Without
    // this the accessors return NULL and every IsDown() answers false - the
    // move vector stays (0, 0) and the player never walks (the mouse-look does
    // not touch the mappings, which is why turning still worked).
    LIBMATTI_MC_KeyMapping_CreateVanillaMappings();

// Java: this.player = new LocalPlayer(this, this.level, ...) - the session
    // profile name rides the GameConfig user. The spawn is the first free block
    // above the surface, so the player starts on top of that block; yaw 180
    // faces north and pitch 20 looks slightly down.
    minecraft->localPlayer = LIBMATTI_MC_LocalPlayer_New(minecraft->level,
                                                         config->user.name ? config->user.name : "Player", NULL);
    if (minecraft->localPlayer != NULL)
    {
        LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
        LIBMATTI_MC_Entity_SetPos(entity, (double) spawnX, (double) spawnY,
                                  (double) spawnZ);
        LIBMATTI_MC_Entity_SetRot(entity, spawnYaw, 0.0f);
        LIBMATTI_MC_Level_AddEntity(minecraft->level, entity);
    }

    // The world now streams after the window exists. Keep the overlay up until
    // every chunk of the window and every dirty section mesh is ready; the
    // tick loop lowers this flag once the stream and compile queue are empty.
    if ((getenv("MATTI_SCREENSHOT") == NULL && getenv("MATTI_SHOT_AFTER") == NULL)
        || getenv("MATTI_SHOW_LOADING") != NULL)
        minecraft->worldLoadingTicks = 1;
    minecraft->worldLoadStartMs = LIBMATTI_JL_System_CurrentTimeMillis();

    return minecraft;
}

// Java: public void tick() - the per-tick body; level/entity/screens updates are
// the game port. The body is the mixable function the example mods hook
// (MATTI_MIXIN on "matticraft::demo::tick"): the dispatch runs the mod chain,
// the body is the demo target and stays empty. A printf here wrote one line
// per tick into latest.log (tens of megabytes per session).
static void minecraft_demo_tick(void)
{
}

MATTI_MIXIN_TARGET("matticraft::demo::tick", minecraft_demo_tick)

static void apply_walk(LIBMATTI_MC_Minecraft *minecraft);

// Java: BlockStateBase.isAir()/isReplaceable() and the HitResult's block
// predicate. Fluids are not targetable and no longer collide.
static int state_is_air_or_replaceable(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    if (block == NULL || block->properties == NULL)
        return 1;
    return block->properties->isAir || block->properties->replaceable;
}

static int state_is_targetable(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    if (block == NULL || block->properties == NULL)
        return 0;
    return !block->properties->isAir && !block->properties->liquid;
}

static float player_friction(LIBMATTI_MC_Minecraft *minecraft, const LIBMATTI_MC_Entity *entity)
{
    LIBMATTI_MC_BlockPos pos = {{(int) floor(entity->x), (int) floor(entity->y - 0.05),
                                 (int) floor(entity->z)}};
    LIBMATTI_MC_BlockState *state = LIBMATTI_MC_Level_GetBlockState((LIBMATTI_MC_Level *) minecraft->level, &pos);
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    if (block != NULL && block->properties != NULL && block->properties->friction > 0.0f)
        return block->properties->friction;
    return 0.6f;
}

static void mark_block_dirty(LIBMATTI_MC_Minecraft *minecraft, int x, int y, int z)
{
    if (minecraft->sectionDispatcher != NULL)
        LIBMATTI_MC_SectionRenderDispatcher_MarkBlockDirty(minecraft->sectionDispatcher, x, y, z);
}

// Java: GameRenderer.pick -> LocalPlayer.raycastHitResult -> Entity.pick ->
// Level.clip(new ClipContext(eye, eye + view * blockInteractionRange,
// ClipContext.Block.OUTLINE, ClipContext.Fluid.NONE, this)). The DDA and the
// shape clipping live in the ported BlockGetter.clip; this only feeds it.
static int raycast_target_block(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->level == NULL || minecraft->localPlayer == NULL)
        return 0;
    LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
    LIBMATTI_MC_Vec3 eye = {entity->x,
                            entity->y + (double) LIBMATTI_MC_Entity_GetEyeHeight(entity),
                            entity->z};
    LIBMATTI_MC_Vec3 *view = LIBMATTI_MC_Vec3_DirectionFromRotation(entity->xRot, entity->yRot);
    // Java: Player.blockInteractionRange() - Attributes.BLOCK_INTERACTION_RANGE,
    // whose default is 4.5 (the port has no attribute map yet).
    double range = 4.5;
    LIBMATTI_MC_Vec3 reach = {eye.x + view->x * range, eye.y + view->y * range,
                              eye.z + view->z * range};
    LIBMATTI_MC_ClipContext context;
    LIBMATTI_MC_ClipContext_Init(&context, &eye, &reach, LIBMATTI_MC_ClipContext_Block_OUTLINE,
                                 LIBMATTI_MC_ClipContext_Fluid_NONE);
    LIBMATTI_MC_BlockHitResult hit;
    LIBMATTI_MC_BlockGetter_Clip((LIBMATTI_MC_Level *) minecraft->level, &context, &hit);

    LIBMATTI_MC_BlockPos pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&hit);
    minecraft->hasTargetBlock = LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK;
    if (minecraft->hasTargetBlock)
    {
        minecraft->targetBlockX = pos.base.x;
        minecraft->targetBlockY = pos.base.y;
        minecraft->targetBlockZ = pos.base.z;
        minecraft->targetBlockFace = (int) LIBMATTI_MC_BlockHitResult_GetDirection(&hit);
    }
    return minecraft->hasTargetBlock;
}

static int block_intersects_player(LIBMATTI_MC_Minecraft *minecraft, int x, int y, int z)
{
    const LIBMATTI_MC_AABB *playerBox =
        LIBMATTI_MC_Entity_GetBoundingBox(&minecraft->localPlayer->player.base.base);
    if (playerBox == NULL)
        return 0;
    return !(playerBox->maxX <= (double) x || playerBox->minX >= (double) (x + 1)
             || playerBox->maxY <= (double) y || playerBox->minY >= (double) (y + 1)
             || playerBox->maxZ <= (double) z || playerBox->minZ >= (double) (z + 1));
}

static void place_targeted_block(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->level == NULL || minecraft->localPlayer == NULL || !minecraft->hasTargetBlock)
        return;
    int face = minecraft->targetBlockFace;
    int placedX = minecraft->targetBlockX + LIBMATTI_MC_Direction_GetStepX((LIBMATTI_MC_Direction) face);
    int placedY = minecraft->targetBlockY + LIBMATTI_MC_Direction_GetStepY((LIBMATTI_MC_Direction) face);
    int placedZ = minecraft->targetBlockZ + LIBMATTI_MC_Direction_GetStepZ((LIBMATTI_MC_Direction) face);

    LIBMATTI_MC_BlockPos pos = {{placedX, placedY, placedZ}};
    LIBMATTI_MC_BlockState *existing =
        LIBMATTI_MC_Level_GetBlockState((LIBMATTI_MC_Level *) minecraft->level, &pos);
    if (!state_is_air_or_replaceable(existing) || block_intersects_player(minecraft, placedX, placedY, placedZ))
        return;

    LIBMATTI_MC_Block *stone = LIBMATTI_MC_VanillaBlocks_GetByName("STONE");
    LIBMATTI_MC_Item *held = minecraft->hotbarItems[minecraft->hotbarSelected];
    LIBMATTI_MC_Block *placed = held != NULL && held->block != NULL
                                    ? (LIBMATTI_MC_Block *) held->block
                                    : stone;
    if (placed == NULL)
        return;
    LIBMATTI_MC_Level_SetBlock((LIBMATTI_MC_Level *) minecraft->level, &pos,
                               LIBMATTI_MC_Block_DefaultBlockState(placed),
                               LIBMATTI_MC_Level_UPDATE_CLIENTS);
    mark_block_dirty(minecraft, placedX, placedY, placedZ);
    LIBMATTI_Sound_Play(LIBMATTI_SOUND_PLACE);
}

static void break_targeted_block(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->level == NULL || !minecraft->hasTargetBlock)
        return;
    LIBMATTI_MC_BlockPos pos = {{minecraft->targetBlockX, minecraft->targetBlockY,
                                 minecraft->targetBlockZ}};
    if (!state_is_targetable(LIBMATTI_MC_Level_GetBlockState((LIBMATTI_MC_Level *) minecraft->level, &pos)))
        return;
    LIBMATTI_MC_Level_RemoveBlock((LIBMATTI_MC_Level *) minecraft->level, &pos,
                                  LIBMATTI_MC_Level_UPDATE_CLIENTS);
    mark_block_dirty(minecraft, pos.base.x, pos.base.y, pos.base.z);
    LIBMATTI_Sound_Play(LIBMATTI_SOUND_BREAK);
}

static void update_block_interaction(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->window == 0 || minecraft->localPlayer == NULL)
        return;
    if (minecraft->chatOpen || minecraft->creativeOpen || minecraft->pauseMenu)
    {
        minecraft->leftMouseDown = 0;
        minecraft->rightMouseDown = 0;
        return;
    }
    raycast_target_block(minecraft);

    int leftDown = LIBMATTI_GLFW_glfwGetMouseButton(minecraft->window, LIBMATTI_GLFW_MOUSE_BUTTON_1)
                   == LIBMATTI_GLFW_PRESS;
    int rightDown = LIBMATTI_GLFW_glfwGetMouseButton(minecraft->window, LIBMATTI_GLFW_MOUSE_BUTTON_2)
                    == LIBMATTI_GLFW_PRESS;        if (leftDown && !minecraft->leftMouseDown)
        {
            minecraft->handSwing = 0.001f;
            LIBMATTI_Sound_Play(LIBMATTI_SOUND_ATTACK);
            break_targeted_block(minecraft);
        }
    if (rightDown && !minecraft->rightMouseDown)
    {
        minecraft->handSwing = 0.001f;
        place_targeted_block(minecraft);
    }
    minecraft->leftMouseDown = leftDown;
    minecraft->rightMouseDown = rightDown;

    raycast_target_block(minecraft);
}

// Java: ClientChunkCache.updateLoadDistance + LevelRenderer.setSectionDirty -
// load the new player neighbourhood and unload the far chunks. This runs once
// per frame (not once per tick): the delta tracker can replay up to ten ticks
// after a slow frame, and streaming per tick then multiplied the cost by ten.
// A wall-clock budget keeps the loading screen reactive while the terrain is
// generated and meshed.
static void update_world_pipeline(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->worldRenderer == NULL || minecraft->localPlayer == NULL)
        return;

    int loading = minecraft->worldLoadingTicks;
    LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
    int chunkX = LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->x));
    int chunkZ = LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->z));

    double now = LIBMATTI_GLFW_glfwGetTime();
    double streamDeadline = now + (loading ? 0.005 : 0.002);
    long long streamStartMs = LIBMATTI_JL_System_CurrentTimeMillis();
    do
    {
        LIBMATTI_MC_WorldRenderer_StreamAround(minecraft->worldRenderer, chunkX, chunkZ, 1);
        if (!LIBMATTI_MC_WorldRenderer_IsStreaming(minecraft->worldRenderer))
            break;
    } while (LIBMATTI_GLFW_glfwGetTime() < streamDeadline);
    if (loading)
        minecraft->worldLoadStreamMs += LIBMATTI_JL_System_CurrentTimeMillis() - streamStartMs;

// Java: LevelRenderer.renderLevel's compile pass. The worker pool rebuilds a
    // bounded batch; the loading screen shows the remaining queue instead of
    // freezing on the first frame. One section at a time lets the budget check
    // between expensive section rebuilds.
    // While the initial window is still streaming every new chunk dirties its
    // already-meshed neighbours. Meshing only after the window is complete
    // avoids rebuilding those sections and cuts the load time by roughly a
    // third.
    int streamStillRunning = LIBMATTI_MC_WorldRenderer_IsStreaming(minecraft->worldRenderer);
    int dirtySections = minecraft->sectionDispatcher != NULL
                            ? LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
                                  minecraft->sectionDispatcher)
                            : 0;
    if (loading && !streamStillRunning && dirtySections > 0
        && minecraft->sectionDispatcher != NULL && minecraft->level != NULL)
    {
        // The whole initial neighbourhood is already streamed. Bake its CPU
        // meshes in parallel, then upload them on this render thread. Doing
        // this once removes the per-frame freeze and the holes from sections
        // that are still waiting in the incremental queue.
        long long compileStartMs = LIBMATTI_JL_System_CurrentTimeMillis();
        int compiled = LIBMATTI_MC_SectionRenderDispatcher_BakeDirtyParallel(
            minecraft->sectionDispatcher, (LIBMATTI_MC_Level *) minecraft->level,
            (long long) (now * 1000.0), 0);
        minecraft->worldLoadCompiledSections += compiled;
        minecraft->worldLoadCompileMs += LIBMATTI_JL_System_CurrentTimeMillis() - compileStartMs;
    }
    else if (!loading && dirtySections > 0 && minecraft->sectionDispatcher != NULL
             && minecraft->level != NULL)
    {
        // Bake the whole dirty set of a freshly streamed chunk in one batch.
        // The old one-section-at-a-time loop uploaded partial chunks (only the
        // first, lowest layers were meshed) while the rest was still queued.
        long long compileStartMs = LIBMATTI_JL_System_CurrentTimeMillis();
        LIBMATTI_MC_SectionRenderDispatcher_BakeDirtyParallel(
            minecraft->sectionDispatcher, (LIBMATTI_MC_Level *) minecraft->level,
            (long long) (now * 1000.0), 0);
        minecraft->worldLoadCompileMs += LIBMATTI_JL_System_CurrentTimeMillis() - compileStartMs;
    }

    if (loading)
    {
        int stillLoading =
            LIBMATTI_MC_WorldRenderer_IsStreaming(minecraft->worldRenderer)
            || (minecraft->sectionDispatcher != NULL
                && LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
                       minecraft->sectionDispatcher) > 0);
        if (!stillLoading)
        {
            minecraft->worldLoadingTicks = 0;
            if (!minecraft->worldLoadReported)
            {
                minecraft->worldLoadReported = 1;
                long long elapsed =
                    LIBMATTI_JL_System_CurrentTimeMillis() - minecraft->worldLoadStartMs;
                fprintf(stderr,
                        "[WORLD] ready in %lld ms (chunks=%d sections=%d; streaming %lld ms, "
                        "compiling %lld ms for %d section compiles)\n",
                        elapsed,
                        minecraft->worldRenderer != NULL
                            ? LIBMATTI_MC_WorldRenderer_GetLoadedChunks(minecraft->worldRenderer)
                            : 0,
                        minecraft->sectionDispatcher != NULL
                            ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(
                                  minecraft->sectionDispatcher)
                            : 0,
                        minecraft->worldLoadStreamMs, minecraft->worldLoadCompileMs,
                        minecraft->worldLoadCompiledSections);
                if (getenv("MATTI_EXIT_AFTER_LOAD") != NULL)
                    LIBMATTI_MC_Minecraft_Stop(minecraft);
            }
        }
    }
}

static void tick(LIBMATTI_MC_Minecraft *minecraft)
{
    MattiMixinResult result = MATTI_MIXIN_PASS;
    void *args[1] = {NULL};
// Java: the woven call site runs the mod chain, then the body unless cancelled.
    if (LIBMATTI_MIXIN_Invoke(LIBMATTI_MIXIN_HookTable_Default(), "matticraft::demo::tick", NULL, args, 1, &result))
        minecraft_demo_tick();

// Java: this.tick() runs the player through LocalPlayer.tick -> aiStep ->
    // travel. Movement and interaction stay frozen while the spawn window is
    // still generating, so the player cannot fall through unloaded chunks.
    if (!minecraft->worldLoadingTicks && !minecraft->creativeOpen)
    {
        apply_walk(minecraft);
        update_block_interaction(minecraft);
    }
}

// Java: private void renderTitleLine(...) - the skeleton draws the game title
// with the earlydisplay Monocraft font (Java: MaterializedTheme fonts +
// RenderContext.renderTextWithShadow). White with the Java 0.25x shadow.
// MATTI_SHOT_AFTER: the phase-gated screenshot (clear|sky|terrain) - the
// readback runs right after the named phase and stops, so the pixel histogram
// names the pass that paints (or erases) the content.
static void shot_after(LIBMATTI_MC_Minecraft *minecraft, const char *phase)
{
    const char *want = getenv("MATTI_SHOT_AFTER");
    if (want == NULL || strcmp(want, phase) != 0)
        return;
    static int done = 0;
    if (done)
        return;
    done = 1;
    int fbw = 0, fbh = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &fbw, &fbh);
    unsigned char *pixels = malloc((size_t) fbw * fbh * 3);
    if (pixels == NULL)
        return;
    LIBMATTI_GL_glPixelStorei(LIBMATTI_GL_GL_PACK_ALIGNMENT, 1);
    LIBMATTI_GL_glReadPixels(0, 0, fbw, fbh, LIBMATTI_GL_GL_RGB, LIBMATTI_GL_GL_UNSIGNED_BYTE, pixels);
    LIBMATTI_GL_glPixelStorei(LIBMATTI_GL_GL_PACK_ALIGNMENT, 4);
    char path[128];
    snprintf(path, sizeof(path), "/tmp/phase_%s.ppm", phase);
    FILE *out = fopen(path, "wb");
    if (out != NULL)
    {
        fprintf(out, "P6\n%d %d\n255\n", fbw, fbh);
        for (int y = fbh - 1; y >= 0; y--)
            fwrite(pixels + (size_t) y * fbw * 3, 1, (size_t) fbw * 3, out);
        fclose(out);
    }
    free(pixels);
    fprintf(stderr, "[PHASE] wrote %s\n", path);
    LIBMATTI_MC_Minecraft_Stop(minecraft);
}

static void ensure_atlas_uploaded(LIBMATTI_MC_TextureAtlas *atlas, const char *label)
{
    if (atlas == NULL || atlas->base.texture != 0 || atlas->base.pixels == NULL)
        return;
    atlas->base.texture = LIBMATTI_B3D_GlStateManager_GenTexture();
    atlas->base.textureView = atlas->base.texture;
    LIBMATTI_GL_glActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
    LIBMATTI_GL_glBindTexture(LIBMATTI_GL_GL_TEXTURE_2D, atlas->base.texture);
    LIBMATTI_MC_Texture_WriteToTexture(atlas->base.texture, atlas->base.pixels);
    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_MIN_FILTER, LIBMATTI_GL_GL_NEAREST);
    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_MAG_FILTER, LIBMATTI_GL_GL_NEAREST);
    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_WRAP_S, LIBMATTI_GL_GL_CLAMP_TO_EDGE);
    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_WRAP_T, LIBMATTI_GL_GL_CLAMP_TO_EDGE);
    LIBMATTI_GL_glGenerateMipmap(LIBMATTI_GL_GL_TEXTURE_2D);
    fprintf(stderr, "[TERRAINTEX] uploaded %s atlas=%u page=%dx%d\n",
            label, atlas->base.texture, atlas->base.pixels->width, atlas->base.pixels->height);
}

static void draw_loading_rect(int x, int y, int width, int height, float r, float g, float b)
{
    LIBMATTI_GL_glEnable(LIBMATTI_GL_GL_SCISSOR_TEST);
    LIBMATTI_GL_glScissor(x, y, width, height);
    LIBMATTI_GL_glClearColor(r, g, b, 1.0f);
    LIBMATTI_GL_glClear(LIBMATTI_GL_GL_COLOR_BUFFER_BIT);
    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_SCISSOR_TEST);
}

// Both overlays are drawn *after* the world framebuffer is blitted to the
// window. The blit flips Y (the world FBO is bottom-up), so text rendered into
// the FBO ended up upside down and mirrored. Drawing in window coordinates
// after the blit keeps the glyphs upright and also lets the overlays use the
// real framebuffer size instead of the fixed 854x480 layout.
#define OVERLAY_LAYOUT_WIDTH 854
#define OVERLAY_LAYOUT_HEIGHT 480

static void overlay_layout(int width, int height, float *scale, int *offset_x, int *offset_y)
{
    float sx = (float) width / (float) OVERLAY_LAYOUT_WIDTH;
    float sy = (float) height / (float) OVERLAY_LAYOUT_HEIGHT;
    float fit = sx < sy ? sx : sy;
    *scale = fit;
    *offset_x = (width - (int) (OVERLAY_LAYOUT_WIDTH * fit)) / 2;
    *offset_y = (height - (int) (OVERLAY_LAYOUT_HEIGHT * fit)) / 2;
}

// x/y are top-left based design coordinates on the 854x480 layout; scissor
// rectangles use bottom-left GL window coordinates.
static void draw_layout_rect(int x, int y, int rect_width, int rect_height, float scale, int offset_x,
                             int offset_y, float r, float g, float b)
{
    int sx = offset_x + (int) (x * scale);
    int sy = offset_y + (int) ((OVERLAY_LAYOUT_HEIGHT - y - rect_height) * scale);
    int sw = (int) (rect_width * scale);
    int sh = (int) (rect_height * scale);
    if (sw < 1) sw = 1;
    if (sh < 1) sh = 1;
    draw_loading_rect(sx, sy, sw, sh, r, g, b);
}

static void render_loading_screen(LIBMATTI_MC_Minecraft *minecraft, int width, int height)
{
    if (width <= 0 || height <= 0)
        return;

    float scale = 1.0f;
    int offset_x = 0, offset_y = 0;
    overlay_layout(width, height, &scale, &offset_x, &offset_y);

    // The FBO blit only covers its letterboxed 854:480 rectangle; fill the
    // whole window so the bars do not show the theme red.
    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_SCISSOR_TEST);
    LIBMATTI_B3D_GlStateManager_ClearColor(0.22f, 0.14f, 0.08f, 1.0f);
    LIBMATTI_B3D_GlStateManager_Clear(LIBMATTI_GL_GL_COLOR_BUFFER_BIT);

    if (minecraft->font == NULL || minecraft->fontProgram == 0)
        return;

    int loadedChunks = minecraft->worldRenderer != NULL
                           ? LIBMATTI_MC_WorldRenderer_GetLoadedChunks(minecraft->worldRenderer)
                           : 0;
    int targetChunks = minecraft->worldRenderer != NULL
                           ? LIBMATTI_MC_WorldRenderer_GetTargetChunkCount(minecraft->worldRenderer)
                           : 0;
    int dirtySections = minecraft->sectionDispatcher != NULL
                            ? LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(minecraft->sectionDispatcher)
                            : 0;
    int sections = minecraft->sectionDispatcher != NULL
                       ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(minecraft->sectionDispatcher)
                       : 0;
    float stream = minecraft->worldRenderer != NULL
                       ? LIBMATTI_MC_WorldRenderer_GetStreamProgress(minecraft->worldRenderer)
                       : 1.0f;
    float meshes = sections > 0 ? (float) (sections - dirtySections) / (float) sections : 1.0f;
    if (meshes < 0.0f) meshes = 0.0f;
    float progress = 0.10f + stream * 0.35f + meshes * 0.55f;
    if (progress > 1.0f) progress = 1.0f;

    char subtitle[160];
    if (LIBMATTI_MC_WorldRenderer_IsStreaming(minecraft->worldRenderer))
        snprintf(subtitle, sizeof(subtitle), "Generating terrain  %d / %d chunks", loadedChunks, targetChunks);
    else if (dirtySections > 0)
        snprintf(subtitle, sizeof(subtitle), "Building chunk meshes  %d remaining", dirtySections);
    else
        snprintf(subtitle, sizeof(subtitle), "Uploading terrain");

    const char *title = "Loading world...";
    int titleWidth = LIBMATTI_FML_SimpleFont_StringWidth(minecraft->font, title);
    int subtitleWidth = LIBMATTI_FML_SimpleFont_StringWidth(minecraft->font, subtitle);
    LIBMATTI_FML_SimpleFont_DisplayText titleText[1] = {{title, 0xFFFFFFFFu}};
    LIBMATTI_FML_SimpleFont_DisplayText subtitleText[1] = {{subtitle, 0xFFD0D0D0u}};
    LIBMATTI_FML_SimpleFont_DisplayText titleShadow[1] = {{title, 0x40000000u}};
    LIBMATTI_FML_SimpleFont_DisplayText subtitleShadow[1] = {{subtitle, 0x40000000u}};

    // The chunk square from the vanilla world-loading screen: one cell per
    // chunk in the streaming window, filled as the generator reaches it.
    if (minecraft->worldRenderer != NULL)
    {
        int radius = LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer);
        int cell = 8;
        int gap = 1;
        int step = cell + gap;
        int span = (radius * 2 + 1) * step - gap;
        int originX = (OVERLAY_LAYOUT_WIDTH - span) / 2;
        int gridTop = 120;
        for (int dz = -radius; dz <= radius; dz++)
        {
            for (int dx = -radius; dx <= radius; dx++)
            {
                int chunkX = minecraft->worldRenderer->centerChunkX + dx;
                int chunkZ = minecraft->worldRenderer->centerChunkZ + dz;
                int loaded = LIBMATTI_MC_Level_HasChunk((LIBMATTI_MC_Level *) minecraft->level, chunkX, chunkZ);
                int x = originX + (dx + radius) * step;
                int y = gridTop + (dz + radius) * step;
                if (loaded)
                    draw_layout_rect(x, y, cell, cell, scale, offset_x, offset_y, 0.30f, 0.66f, 0.28f);
                else
                    draw_layout_rect(x, y, cell, cell, scale, offset_x, offset_y, 0.10f, 0.10f, 0.10f);
            }
        }
    }

    // Vanilla-style progress bar under the chunk square.
    int barX = (OVERLAY_LAYOUT_WIDTH - 320) / 2;
    int barTop = 300;
    draw_layout_rect(barX, barTop, 320, 6, scale, offset_x, offset_y, 0.10f, 0.10f, 0.10f);
    int filled = (int) (320.0f * progress);
    if (filled > 0)
        draw_layout_rect(barX, barTop, filled, 6, scale, offset_x, offset_y, 0.36f, 0.72f, 0.32f);

    char percent[32];
    snprintf(percent, sizeof(percent), "%d%%", (int) (progress * 100.0f));
    int percentWidth = LIBMATTI_FML_SimpleFont_StringWidth(minecraft->font, percent);
    LIBMATTI_FML_SimpleFont_DisplayText percentText[1] = {{percent, 0xFFFFFFFFu}};

    int viewport_width = (int) (OVERLAY_LAYOUT_WIDTH * scale);
    int viewport_height = (int) (OVERLAY_LAYOUT_HEIGHT * scale);
    LIBMATTI_B3D_GlStateManager_Viewport(offset_x, offset_y, viewport_width, viewport_height);

    LIBMATTI_B3D_GlStateManager_EnableBlend();
    LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(LIBMATTI_GL_GL_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE, LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA);
    LIBMATTI_B3D_GlStateManager_DisableDepthTest();
    LIBMATTI_GL_glUseProgram(minecraft->fontProgram);
    LIBMATTI_GL_glUniform2f(minecraft->fontScreenSizeLocation, (float) OVERLAY_LAYOUT_WIDTH,
                            (float) OVERLAY_LAYOUT_HEIGHT);
    LIBMATTI_B3D_GlStateManager_ActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
    LIBMATTI_B3D_GlStateManager_BindTexture((int) LIBMATTI_FML_SimpleFont_TextureId(minecraft->font));
    LIBMATTI_GL_glUniform1i(LIBMATTI_GL_glGetUniformLocation(minecraft->fontProgram, "tex"), 0);

    float titleX = (OVERLAY_LAYOUT_WIDTH - (float) titleWidth) * 0.5f;
    float subtitleX = (OVERLAY_LAYOUT_WIDTH - (float) subtitleWidth) * 0.5f;
    float percentX = (OVERLAY_LAYOUT_WIDTH - (float) percentWidth) * 0.5f;
    const float titleY = 60.0f;
    const float subtitleY = 88.0f;
    const float percentY = 316.0f;
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, titleX + 2.0f, titleY + 2.0f, titleShadow, 1);
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, titleX, titleY, titleText, 1);
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, subtitleX + 2.0f, subtitleY + 2.0f, subtitleShadow, 1);
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, subtitleX, subtitleY, subtitleText, 1);
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, percentX, percentY, percentText, 1);

    LIBMATTI_GL_glUseProgram(0);
    LIBMATTI_B3D_GlStateManager_EnableDepthTest();
    LIBMATTI_B3D_GlStateManager_DisableBlend();

    LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
}

static void render_title(LIBMATTI_MC_Minecraft *minecraft, int width, int height)
{
    if (minecraft->font == NULL || minecraft->fontProgram == 0)
        return;

    float scale = 1.0f;
    int offset_x = 0, offset_y = 0;
    overlay_layout(width, height, &scale, &offset_x, &offset_y);

    char text[128];
    snprintf(text, sizeof(text), "Matticraft %s", minecraft->launchVersion);
    LIBMATTI_FML_SimpleFont_DisplayText texts[1] = {{text, 0xFFFFFFFFu}};

// Java: RenderContext.renderText - bind the font texture + shader, draw
    // the batched glyph quads; GlStateManager routes the state (blend on for
    // the alpha-tested glyphs, like the font shader's premultiplied colour).
    int viewport_width = (int) (OVERLAY_LAYOUT_WIDTH * scale);
    int viewport_height = (int) (OVERLAY_LAYOUT_HEIGHT * scale);
    LIBMATTI_B3D_GlStateManager_Viewport(offset_x, offset_y, viewport_width, viewport_height);
    LIBMATTI_B3D_GlStateManager_EnableBlend();
    LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(LIBMATTI_GL_GL_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE, LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA);
    // The overlay owns the default framebuffer, whose depth buffer the world
    // pass never clears; glyphs at NDC z=0 can fail LEQUAL against stale
    // depth values.
    LIBMATTI_B3D_GlStateManager_DisableDepthTest();
    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_SCISSOR_TEST);
    LIBMATTI_GL_glUseProgram(minecraft->fontProgram);
// The design-space uniform keeps the line aligned with the blitted world at
// any window size; the viewport supplies the letterboxed scale.
    LIBMATTI_GL_glUniform2f(minecraft->fontScreenSizeLocation, (float) OVERLAY_LAYOUT_WIDTH,
                            (float) OVERLAY_LAYOUT_HEIGHT);
    LIBMATTI_B3D_GlStateManager_ActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
    LIBMATTI_B3D_GlStateManager_BindTexture((int) LIBMATTI_FML_SimpleFont_TextureId(minecraft->font));
    LIBMATTI_GL_glUniform1i(LIBMATTI_GL_glGetUniformLocation(minecraft->fontProgram, "tex"), 0);

// Java: renderTextWithShadow(x + 2, y + 2, shadow) then (x, y, text)
    LIBMATTI_FML_SimpleFont_DisplayText shadow[1] = {{text, 0x40000000u}};
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, 12.0f, 12.0f, shadow, 1);
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, 10.0f, 10.0f, texts, 1);

    LIBMATTI_GL_glUseProgram(0);
    LIBMATTI_B3D_GlStateManager_EnableDepthTest();
    LIBMATTI_B3D_GlStateManager_DisableBlend();
    LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
}

// ---------------------------------------------------------------------------
// F3 debug screen (Java: DebugScreenOverlay + the F3 key bindings)
// ---------------------------------------------------------------------------

#define DEBUG_TEXT_SCALE 0.70f
#define DEBUG_HISTORY_SIZE 240

static void debug_append(char *buffer, size_t capacity, size_t *length, const char *format, ...)
{
    if (*length >= capacity - 1)
        return;
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer + *length, capacity - *length, format, args);
    va_end(args);
    if (written < 0)
        return;
    if ((size_t) written >= capacity - *length)
        *length = capacity - 1;
    else
        *length += (size_t) written;
}

static long long process_memory_bytes(void)
{
#if defined(__linux__) || defined(__FreeBSD__)
    FILE *statm = fopen("/proc/self/statm", "r");
    if (statm != NULL)
    {
        long pages = 0;
        if (fscanf(statm, "%ld", &pages) == 1)
        {
            fclose(statm);
            long pageSize = sysconf(_SC_PAGESIZE);
            if (pageSize > 0)
                return (long long) pages * pageSize;
        }
        else
            fclose(statm);
    }
#endif
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0)
    {
#if defined(__APPLE__)
        return usage.ru_maxrss;// bytes on macOS
#else
        return (long long) usage.ru_maxrss * 1024;
#endif
    }
    return 0;
}

static void cpu_model_name(char *out, size_t capacity)
{
    out[0] = '\0';
#if defined(__linux__)
    FILE *cpuinfo = fopen("/proc/cpuinfo", "r");
    if (cpuinfo != NULL)
    {
        char line[256];
        while (fgets(line, sizeof(line), cpuinfo) != NULL)
        {
            if (strncmp(line, "model name", 10) == 0 || strncmp(line, "Hardware", 8) == 0)
            {
                char *colon = strchr(line, ':');
                if (colon != NULL)
                {
                    colon++;
                    while (*colon == ' ' || *colon == '\t')
                        colon++;
                    size_t length = strlen(colon);
                    while (length > 0 && (colon[length - 1] == '\n' || colon[length - 1] == '\r'))
                        colon[--length] = '\0';
                    snprintf(out, capacity, "%s", colon);
                    break;
                }
            }
        }
        fclose(cpuinfo);
    }
#endif
    if (out[0] == '\0')
    {
        struct utsname uts;
        if (uname(&uts) == 0)
            snprintf(out, capacity, "%s", uts.machine);
        else
            snprintf(out, capacity, "unknown");
    }
}

static void truncate_copy(char *out, size_t capacity, const char *source)
{
    if (source == NULL)
        source = "unknown";
    size_t length = strlen(source);
    if (length + 1 <= capacity)
    {
        memcpy(out, source, length + 1);
        return;
    }
    if (capacity < 5)
    {
        if (capacity > 0)
            out[0] = '\0';
        return;
    }
    memcpy(out, source, capacity - 4);
    memcpy(out + capacity - 4, "...", 4);
}

static const char *facing_name(float yaw)
{
    static const char *names[4] = {"south", "west", "north", "east"};
    int quadrant = ((int) floorf(yaw / 90.0f + 0.5f)) & 3;
    if (quadrant < 0)
        quadrant += 4;
    return names[quadrant];
}

static const char *facing_towards(float yaw)
{
    static const char *names[4] = {"positive Z", "negative X", "negative Z", "positive X"};
    int quadrant = ((int) floorf(yaw / 90.0f + 0.5f)) & 3;
    if (quadrant < 0)
        quadrant += 4;
    return names[quadrant];
}

static void block_name(const LIBMATTI_MC_BlockState *state, char *out, size_t capacity)
{
    snprintf(out, capacity, "minecraft:air");
    if (state == NULL)
        return;
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    LIBMATTI_MC_ResourceKey *key = LIBMATTI_MC_Block_GetKey(block);
    if (key == NULL)
        return;
    const LIBMATTI_MC_Identifier *identifier = LIBMATTI_MC_ResourceKey_Identifier(key);
    if (identifier == NULL)
        return;
    char *text = LIBMATTI_MC_Identifier_ToString(identifier);
    if (text != NULL)
    {
        snprintf(out, capacity, "%s", text);
        free(text);
    }
}

static void debug_status(LIBMATTI_MC_Minecraft *minecraft, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(minecraft->debugStatus, sizeof(minecraft->debugStatus), format, args);
    va_end(args);
    minecraft->debugStatusUntil = LIBMATTI_GLFW_glfwGetTime() + 4.0;
}

static int debug_key_edge(LIBMATTI_MC_Minecraft *minecraft, int key)
{
    if (key < 0 || key >= (int) (sizeof(minecraft->keyPrev) / sizeof(minecraft->keyPrev[0])))
        return 0;
    int down = LIBMATTI_GLFW_glfwGetKey(minecraft->window, key) == LIBMATTI_GLFW_PRESS;
    int edge = down && !minecraft->keyPrev[key];
    minecraft->keyPrev[key] = (unsigned char) down;
    return edge;
}

static void build_debug_texts(LIBMATTI_MC_Minecraft *minecraft, char *left, size_t leftCapacity,
                              char *right, size_t rightCapacity)
{
    size_t leftLength = 0;
    size_t rightLength = 0;
    left[0] = '\0';
    right[0] = '\0';

    LIBMATTI_MC_Entity *entity =
        minecraft->localPlayer != NULL ? &minecraft->localPlayer->player.base.base : NULL;
    double x = entity != NULL ? entity->x : 0.0;
    double y = entity != NULL ? entity->y : 0.0;
    double z = entity != NULL ? entity->z : 0.0;
    int blockX = (int) floor(x), blockY = (int) floor(y), blockZ = (int) floor(z);
    int chunkX = LIBMATTI_MC_SectionPos_BlockToSectionCoord(blockX);
    int chunkZ = LIBMATTI_MC_SectionPos_BlockToSectionCoord(blockZ);
    int sectionY = LIBMATTI_MC_SectionPos_BlockToSectionCoord(blockY);
    float yaw = entity != NULL ? entity->yRot : 0.0f;
    float pitch = entity != NULL ? entity->xRot : 0.0f;

    char dimension[160] = "minecraft:overworld";
    if (minecraft->level != NULL)
    {
        LIBMATTI_MC_ResourceKey *key =
            LIBMATTI_MC_Level_GetDimension((LIBMATTI_MC_Level *) minecraft->level);
        const LIBMATTI_MC_Identifier *identifier =
            key != NULL ? LIBMATTI_MC_ResourceKey_Identifier(key) : NULL;
        if (identifier != NULL)
        {
            char *text = LIBMATTI_MC_Identifier_ToString(identifier);
            if (text != NULL)
            {
                snprintf(dimension, sizeof(dimension), "%s", text);
                free(text);
            }
        }
    }

    int skyLight = 15;
    int blockLight = 0;
    if (minecraft->level != NULL)
    {
        LIBMATTI_MC_BlockPos pos = {{blockX, blockY, blockZ}};
        skyLight = LIBMATTI_MC_LevelReader_CanSeeSky((LIBMATTI_MC_Level *) minecraft->level, &pos)
                       ? 15
                       : 0;
        blockLight = LIBMATTI_MC_Level_GetLightEmission((LIBMATTI_MC_Level *) minecraft->level,
                                                        &pos);
        if (blockLight > 15)
            blockLight = 15;
    }

    long dayTime = minecraft->level != NULL
                       ? LIBMATTI_MC_Level_GetDayTime((LIBMATTI_MC_Level *) minecraft->level)
                       : 0;
    long timeOfDay = ((dayTime % 24000L) + 24000L) % 24000L;
    const char *phase = timeOfDay < 12000 ? "day" : (timeOfDay < 13800 ? "sunset" : "night");

    int loadedChunks = minecraft->worldRenderer != NULL
                           ? LIBMATTI_MC_WorldRenderer_GetLoadedChunks(minecraft->worldRenderer)
                           : 0;
    int targetChunks = minecraft->worldRenderer != NULL
                           ? LIBMATTI_MC_WorldRenderer_GetTargetChunkCount(minecraft->worldRenderer)
                           : 0;
    int sections = minecraft->sectionDispatcher != NULL
                       ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(
                             minecraft->sectionDispatcher)
                       : 0;
    int dirtySections = minecraft->sectionDispatcher != NULL
                            ? LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
                                  minecraft->sectionDispatcher)
                            : 0;
    int entities = minecraft->level != NULL
                       ? LIBMATTI_MC_Level_GetEntityCount((LIBMATTI_MC_Level *) minecraft->level)
                       : 0;

    debug_append(left, leftCapacity, &leftLength, "Matticraft %s (%s)\n",
                 minecraft->launchVersion != NULL ? minecraft->launchVersion : "unknown",
                 minecraft->versionType != NULL ? minecraft->versionType : "release");
    debug_append(left, leftCapacity, &leftLength, "XYZ: %.3f / %.3f / %.3f\n", x, y, z);
    debug_append(left, leftCapacity, &leftLength, "Block: %d %d %d\n", blockX, blockY, blockZ);
    debug_append(left, leftCapacity, &leftLength, "Chunk: %d %d %d in %s\n", chunkX, sectionY,
                 chunkZ, dimension);
    debug_append(left, leftCapacity, &leftLength, "Facing: %s (Towards %s) (%.1f / %.1f)\n",
                 facing_name(yaw), facing_towards(yaw), yaw, pitch);
    debug_append(left, leftCapacity, &leftLength, "Biome: minecraft:plains\n");
    debug_append(left, leftCapacity, &leftLength, "Light: %d (%d sky, %d block)\n",
                 skyLight > blockLight ? skyLight : blockLight, skyLight, blockLight);
    debug_append(left, leftCapacity, &leftLength, "Time: %ld (%s)\n", timeOfDay, phase);
    debug_append(left, leftCapacity, &leftLength, "Dimension: %s\n", dimension);
    debug_append(left, leftCapacity, &leftLength, "Seed: %lld\n", minecraft->config.worldSeed);
    debug_append(left, leftCapacity, &leftLength, "Chunk cache: %d / %d\n", loadedChunks,
                 targetChunks);
    debug_append(left, leftCapacity, &leftLength, "Section cache: %d (%d dirty)\n", sections,
                 dirtySections);
    debug_append(left, leftCapacity, &leftLength, "Entities: %d\n", entities);

    if (minecraft->hasTargetBlock)
    {
        LIBMATTI_MC_BlockPos pos = {
            {minecraft->targetBlockX, minecraft->targetBlockY, minecraft->targetBlockZ}};
        LIBMATTI_MC_BlockState *state =
            LIBMATTI_MC_Level_GetBlockState((LIBMATTI_MC_Level *) minecraft->level, &pos);
        char name[160];
        block_name(state, name, sizeof(name));
        debug_append(left, leftCapacity, &leftLength, "Targeted Block: %s (%d %d %d)\n", name,
                     minecraft->targetBlockX, minecraft->targetBlockY, minecraft->targetBlockZ);
    }
    else
        debug_append(left, leftCapacity, &leftLength, "Targeted Block: none\n");

    debug_append(left, leftCapacity, &leftLength, "Hitboxes: %s   Chunk borders: %s\n",
                 minecraft->debugHitboxes ? "shown" : "hidden",
                 minecraft->debugChunkBorders ? "shown" : "hidden");
    if (minecraft->debugOpen && !minecraft->debugHelp)
        debug_append(left, leftCapacity, &leftLength, "F3+Q: help\n");
    if (minecraft->debugChart > 0)
        debug_append(left, leftCapacity, &leftLength, "Chart: %s\n",
                     minecraft->debugChart == 1   ? "frame time"
                     : minecraft->debugChart == 2 ? "tick time"
                                                  : "memory");

    const char *renderer = LIBMATTI_GL_glGetString(LIBMATTI_GL_GL_RENDERER);
    const char *version = LIBMATTI_GL_glGetString(LIBMATTI_GL_GL_VERSION);
    char gpu[48];
    char glVersion[48];
    truncate_copy(gpu, sizeof(gpu), renderer != NULL ? renderer : "unknown");
    truncate_copy(glVersion, sizeof(glVersion), version != NULL ? version : "unknown");

    struct utsname uts;
    char osName[96] = "unknown";
    if (uname(&uts) == 0)
        snprintf(osName, sizeof(osName), "%s %s", uts.sysname, uts.release);
    char cpu[96];
    cpu_model_name(cpu, sizeof(cpu));
    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    if (cores < 1)
        cores = 1;

    int width = 0, height = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &width, &height);
    long long memoryMb = minecraft->debugMemoryBytes / (1024LL * 1024LL);

    debug_append(right, rightCapacity, &rightLength, "%d fps\n", minecraft->fps);
    debug_append(right, rightCapacity, &rightLength, "Frame: %.2f ms\n", minecraft->debugFrameMs);
    debug_append(right, rightCapacity, &rightLength, "Tick: %.2f ms\n", minecraft->debugTickMs);
    debug_append(right, rightCapacity, &rightLength, "C: %d/%d chunks\n", loadedChunks,
                 targetChunks);
    debug_append(right, rightCapacity, &rightLength, "S: %d sections (%d dirty)\n", sections,
                 dirtySections);
    debug_append(right, rightCapacity, &rightLength, "E: %d entities\n", entities);
    debug_append(right, rightCapacity, &rightLength, "GPU: %s\n", gpu);
    debug_append(right, rightCapacity, &rightLength, "OpenGL: %s\n", glVersion);
    debug_append(right, rightCapacity, &rightLength, "Display: %dx%d\n", width, height);
    debug_append(right, rightCapacity, &rightLength, "GUI scale: %.2f\n",
                 (double) DEBUG_TEXT_SCALE);
    debug_append(right, rightCapacity, &rightLength, "OS: %s\n", osName);
    debug_append(right, rightCapacity, &rightLength, "CPU: %s (%ld threads)\n", cpu, cores);
    debug_append(right, rightCapacity, &rightLength, "Memory: %lld MB RSS\n", memoryMb);
    debug_append(right, rightCapacity, &rightLength, "Game mode: %s\n",
                 minecraft->gameMode == 3   ? "spectator"
                 : minecraft->gameMode == 1 ? "creative"
                                            : "survival");
}

static void write_debug_report(LIBMATTI_MC_Minecraft *minecraft)
{
    char left[4096];
    char right[2048];
    build_debug_texts(minecraft, left, sizeof(left), right, sizeof(right));
    char path[160];
    snprintf(path, sizeof(path), "matticraft-debug-%lld.txt",
             (long long) LIBMATTI_JL_System_CurrentTimeMillis());

    FILE *file = fopen(path, "w");
    if (file == NULL)
    {
        debug_status(minecraft, "Could not write debug report");
        return;
    }
    fprintf(file, "Matticraft debug report\n");
    fprintf(file, "======================\n\n");
    fputs(left, file);
    fputs("\n", file);
    fputs(right, file);
    fprintf(file, "\nSeed: %lld\n", minecraft->config.worldSeed);
    fprintf(file, "Game mode: %d\n", minecraft->gameMode);
    fprintf(file, "Debug screen: %s\n", minecraft->debugOpen ? "open" : "closed");
    fclose(file);
    debug_status(minecraft, "Wrote %s", path);
    LOG("Debug report written to %s", path);
}

// The F3 shortcut bodies, shared by the keyboard handler and the QA hook
// (MATTI_F3_ACTION runs a list of these once the world is loaded).
static void debug_shortcut(LIBMATTI_MC_Minecraft *minecraft, int key)
{
    switch (key)
    {
    case 'A':
        if (minecraft->sectionDispatcher != NULL)
            LIBMATTI_MC_SectionRenderDispatcher_MarkAllDirty(minecraft->sectionDispatcher);
        minecraft->debugOpen = 1;
        debug_status(minecraft, "Chunks reloaded");
        break;
    case 'B':
        minecraft->debugHitboxes = !minecraft->debugHitboxes;
        debug_status(minecraft, "Hitboxes: %s", minecraft->debugHitboxes ? "shown" : "hidden");
        break;
    case 'C':
        if (minecraft->localPlayer != NULL)
        {
            LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
            char command[160];
            snprintf(command, sizeof(command), "/tp @s %.3f %.3f %.3f", entity->x, entity->y,
                     entity->z);
            LIBMATTI_GLFW_glfwSetClipboardString(minecraft->window, command);
            debug_status(minecraft, "Copied location: %s", command);
            fprintf(stderr, "[F3] clipboard: %s\n", command);
        }
        else
            debug_status(minecraft, "No player to copy");
        break;
    case 'D':
        chat_clear(minecraft);
        debug_status(minecraft, "Chat cleared");
        break;
    case 'F':
        if (minecraft->worldRenderer != NULL)
        {
            static const int distances[] = {2, 4, 6, 8, 10, 12};
            int current = LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer);
            int next = distances[0];
            for (size_t i = 0; i < sizeof(distances) / sizeof(distances[0]); i++)
            {
                if (distances[i] > current)
                {
                    next = distances[i];
                    break;
                }
            }
            LIBMATTI_MC_WorldRenderer_SetRadius(minecraft->worldRenderer, next);
            debug_status(minecraft, "Render distance: %d chunks", next);
            fprintf(stderr, "[F3] render distance: %d chunks\n", next);
        }
        break;
    case 'G':
        minecraft->debugChunkBorders = !minecraft->debugChunkBorders;
        debug_status(minecraft, "Chunk borders: %s",
                     minecraft->debugChunkBorders ? "shown" : "hidden");
        break;
    case 'H':
        minecraft->debugAdvancedTooltips = !minecraft->debugAdvancedTooltips;
        debug_status(minecraft, "Advanced tooltips: %s",
                     minecraft->debugAdvancedTooltips ? "shown" : "hidden");
        break;
    case 'I':
        if (minecraft->hasTargetBlock && minecraft->level != NULL)
        {
            LIBMATTI_MC_BlockPos pos = {
                {minecraft->targetBlockX, minecraft->targetBlockY, minecraft->targetBlockZ}};
            LIBMATTI_MC_BlockState *state =
                LIBMATTI_MC_Level_GetBlockState((LIBMATTI_MC_Level *) minecraft->level, &pos);
            char name[160];
            block_name(state, name, sizeof(name));
            char command[256];
            snprintf(command, sizeof(command), "/setblock %d %d %d %s", minecraft->targetBlockX,
                     minecraft->targetBlockY, minecraft->targetBlockZ, name);
            LIBMATTI_GLFW_glfwSetClipboardString(minecraft->window, command);
            debug_status(minecraft, "Copied block: %s", command);
            fprintf(stderr, "[F3] clipboard: %s\n", command);
        }
        else
            debug_status(minecraft, "No targeted block to copy");
        break;
    case 'L':
        write_debug_report(minecraft);
        break;
    case 'N':
    {
        minecraft->gameMode = minecraft->gameMode == 3 ? 1 : 3;
        int spectator = minecraft->gameMode == 3;
        LIBMATTI_MC_Entity *entity =
            minecraft->localPlayer != NULL ? &minecraft->localPlayer->player.base.base : NULL;
        if (entity != NULL)
            LIBMATTI_MC_Entity_SetNoPhysics(entity, spectator != 0);
        if (minecraft->localPlayer != NULL)
        {
            LIBMATTI_MC_Abilities *abilities =
                LIBMATTI_MC_Player_GetAbilities(&minecraft->localPlayer->player);
            if (abilities != NULL)
            {
                abilities->invulnerable = 1;
                abilities->instabuild = !spectator;
            }
        }
        debug_status(minecraft, "Game mode: %s", spectator ? "spectator" : "creative");
        break;
    }
    case 'P':
        minecraft->debugPauseOnLostFocus = !minecraft->debugPauseOnLostFocus;
        debug_status(minecraft, "Pause on lost focus: %s",
                     minecraft->debugPauseOnLostFocus ? "on" : "off");
        break;
    case 'Q':
        minecraft->debugHelp = !minecraft->debugHelp;
        minecraft->debugOpen = 1;
        break;
    case 'S':
        debug_status(minecraft, "Sound system reloaded (no audio backend yet)");
        break;
    case 'T':
        debug_status(minecraft, "Resources are embedded in this build; nothing to reload");
        break;
    case '1':
    case '2':
    case '3':
    {
        int chart = key == '1' ? 1 : (key == '2' ? 2 : 3);
        minecraft->debugChart = minecraft->debugChart == chart ? 0 : chart;
        minecraft->debugOpen = 1;
        debug_status(minecraft, "Chart: %s", minecraft->debugChart == 0   ? "off"
                                              : minecraft->debugChart == 1 ? "frame time"
                                              : minecraft->debugChart == 2 ? "tick time"
                                                                           : "memory");
        break;
    }
    default:
        break;
    }
}

static void handle_debug_keys(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->chatOpen)
        return;
    int f3Pressed = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_F3);
    int f3Held = LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_F3)
                 == LIBMATTI_GLFW_PRESS;

    if (f3Pressed)
        minecraft->debugOpen = !minecraft->debugOpen;

    int a = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_A);
    int b = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_B);
    int c = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_C);
    int d = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_D);
    int f = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_F);
    int g = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_G);
    int h = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_H);
    int i = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_I);
    int l = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_L);
    int n = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_N);
    int p = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_P);
    int q = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_Q);
    int s = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_S);
    int t = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_T);
    int one = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_1);
    int two = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_2);
    int three = debug_key_edge(minecraft, LIBMATTI_GLFW_KEY_3);

    if (!f3Held)
        return;

    if (a)
        debug_shortcut(minecraft, 'A');
    if (b)
        debug_shortcut(minecraft, 'B');
    if (c)
        debug_shortcut(minecraft, 'C');
    if (d)
        debug_shortcut(minecraft, 'D');
    if (f)
        debug_shortcut(minecraft, 'F');
    if (g)
        debug_shortcut(minecraft, 'G');
    if (h)
        debug_shortcut(minecraft, 'H');
    if (i)
        debug_shortcut(minecraft, 'I');
    if (l)
        debug_shortcut(minecraft, 'L');
    if (n)
        debug_shortcut(minecraft, 'N');
    if (p)
        debug_shortcut(minecraft, 'P');
    if (q)
        debug_shortcut(minecraft, 'Q');
    if (s)
        debug_shortcut(minecraft, 'S');
    if (t)
        debug_shortcut(minecraft, 'T');
    if (one)
        debug_shortcut(minecraft, '1');
    if (two)
        debug_shortcut(minecraft, '2');
    if (three)
        debug_shortcut(minecraft, '3');
}

static void debug_frame_sample(LIBMATTI_MC_Minecraft *minecraft)
{
    double now = LIBMATTI_GLFW_glfwGetTime();
    if (minecraft->debugLastFrameAt > 0.0)
    {
        float frameMs = (float) ((now - minecraft->debugLastFrameAt) * 1000.0);
        minecraft->debugFrameMs = minecraft->debugFrameMs <= 0.0f
                                      ? frameMs
                                      : minecraft->debugFrameMs * 0.90f + frameMs * 0.10f;
    }
    minecraft->debugLastFrameAt = now;
    if (now - minecraft->debugMemoryAt >= 1.0)
    {
        minecraft->debugMemoryBytes = process_memory_bytes();
        minecraft->debugMemoryAt = now;
    }

    int index = minecraft->debugHistoryIndex;
    minecraft->debugFrameHistory[index] = minecraft->debugFrameMs;
    minecraft->debugTickHistory[index] = minecraft->debugTickMs;
    minecraft->debugMemoryHistory[index] =
        (float) ((double) minecraft->debugMemoryBytes / (1024.0 * 1024.0));
    minecraft->debugHistoryIndex = (index + 1) % DEBUG_HISTORY_SIZE;
    if (minecraft->debugHistoryCount < DEBUG_HISTORY_SIZE)
        minecraft->debugHistoryCount++;
}

static void debug_text_begin(LIBMATTI_MC_Minecraft *minecraft, int width, int height, int *outWidth,
                             int *outHeight)
{
    int virtualWidth = (int) ((float) width / DEBUG_TEXT_SCALE);
    int virtualHeight = (int) ((float) height / DEBUG_TEXT_SCALE);
    if (virtualWidth < 1) virtualWidth = 1;
    if (virtualHeight < 1) virtualHeight = 1;
    *outWidth = virtualWidth;
    *outHeight = virtualHeight;

    LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_SCISSOR_TEST);
    LIBMATTI_B3D_GlStateManager_EnableBlend();
    LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(LIBMATTI_GL_GL_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE, LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA);
    LIBMATTI_B3D_GlStateManager_DisableDepthTest();
    LIBMATTI_GL_glUseProgram(minecraft->fontProgram);
    LIBMATTI_GL_glUniform2f(minecraft->fontScreenSizeLocation, (float) virtualWidth,
                            (float) virtualHeight);
    LIBMATTI_B3D_GlStateManager_ActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
    LIBMATTI_B3D_GlStateManager_BindTexture((int) LIBMATTI_FML_SimpleFont_TextureId(minecraft->font));
    LIBMATTI_GL_glUniform1i(LIBMATTI_GL_glGetUniformLocation(minecraft->fontProgram, "tex"), 0);
}

static void debug_text_end(int width, int height)
{
    LIBMATTI_GL_glUseProgram(0);
    LIBMATTI_B3D_GlStateManager_EnableDepthTest();
    LIBMATTI_B3D_GlStateManager_DisableBlend();
    LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
}

static void debug_draw_block(LIBMATTI_MC_Minecraft *minecraft, float x, float y, const char *text,
                             unsigned int colour)
{
    LIBMATTI_FML_SimpleFont_DisplayText shadow[1] = {{text, 0x80000000u}};
    LIBMATTI_FML_SimpleFont_DisplayText line[1] = {{text, colour}};
    if (x > 2.0f && y > 2.0f)
        LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, x + 2.0f, y + 2.0f, shadow, 1);
    LIBMATTI_FML_SimpleFont_DrawTexts(minecraft->font, x, y, line, 1);
}

static int text_block_width(LIBMATTI_FML_SimpleFont *font, const char *text)
{
    int widest = 0;
    const char *line = text;
    char buffer[512];
    while (line != NULL && *line != '\0')
    {
        const char *end = strchr(line, '\n');
        size_t length = end != NULL ? (size_t) (end - line) : strlen(line);
        if (length >= sizeof(buffer))
            length = sizeof(buffer) - 1;
        memcpy(buffer, line, length);
        buffer[length] = '\0';
        int width = LIBMATTI_FML_SimpleFont_StringWidth(font, buffer);
        if (width > widest)
            widest = width;
        if (end == NULL)
            break;
        line = end + 1;
    }
    return widest;
}

static void draw_debug_chart(LIBMATTI_MC_Minecraft *minecraft, int width, int height)
{
    if (minecraft->debugChart <= 0 || minecraft->debugHistoryCount <= 0)
        return;
    int chartHeight = 110;
// glScissor/glClear use bottom-left window coordinates (the loading layout
    // converts its top-down layout with OVERLAY_LAYOUT_HEIGHT - y). Keep the
    // chart 34 px above the window bottom.
    int chartTop = 34;
    if (chartTop + chartHeight > height - 4)
        chartHeight = height - chartTop - 4;
    if (chartHeight < 20)
        return;
    draw_loading_rect(4, chartTop, width - 8, chartHeight, 0.03f, 0.03f, 0.05f);

    const float *history = minecraft->debugChart == 1   ? minecraft->debugFrameHistory
                           : minecraft->debugChart == 2 ? minecraft->debugTickHistory
                                                        : minecraft->debugMemoryHistory;
    float maximum = 50.0f;
    if (minecraft->debugChart == 3)
    {
        maximum = 1.0f;
        for (int i = 0; i < minecraft->debugHistoryCount; i++)
        {
            if (history[i] > maximum)
                maximum = history[i];
        }
        maximum *= 1.2f;
    }

    int bars = minecraft->debugHistoryCount;
    int maxBars = width - 16;
    if (bars > maxBars)
        bars = maxBars;
    int barWidth = maxBars / DEBUG_HISTORY_SIZE;
    if (barWidth < 1)
        barWidth = 1;
    int start = (minecraft->debugHistoryIndex - bars + DEBUG_HISTORY_SIZE * 2) % DEBUG_HISTORY_SIZE;
    for (int i = 0; i < bars; i++)
    {
        float value = history[(start + i) % DEBUG_HISTORY_SIZE];
        int barHeight = (int) (value / maximum * (float) (chartHeight - 12));
        if (barHeight < 1)
            barHeight = 1;
        if (barHeight > chartHeight - 12)
            barHeight = chartHeight - 12;
        float r = 0.35f, g = 0.8f, b = 0.35f;
        if (minecraft->debugChart == 1)
        {
            if (value > 33.0f)
                r = 0.9f, g = 0.25f, b = 0.2f;
            else if (value > 16.7f)
                r = 0.9f, g = 0.75f, b = 0.2f;
        }
        else if (minecraft->debugChart == 3)
            r = 0.35f, g = 0.55f, b = 0.95f;
// Bars sit on the chart's bottom edge (chartTop) and grow upward.
        draw_loading_rect(8 + i * barWidth, chartTop + 4, barWidth > 1 ? barWidth - 1 : 1,
                          barHeight, r, g, b);
    }
}

static void draw_debug_help(LIBMATTI_MC_Minecraft *minecraft, int width, int height,
                            int virtualWidth, int virtualHeight)
{
    static const char *help =
        "F3 debug shortcuts\n"
        "\n"
        "F3          toggle this screen\n"
        "F3+A        reload chunk meshes\n"
        "F3+B        entity hitboxes\n"
        "F3+C        copy location (/tp)\n"
        "F3+D        clear chat\n"
        "F3+F        cycle render distance\n"
        "F3+G        chunk borders\n"
        "F3+H        advanced tooltips\n"
        "F3+I        copy targeted block\n"
        "F3+L        write debug report\n"
        "F3+N        creative / spectator\n"
        "F3+P        pause on lost focus\n"
        "F3+Q        this help\n"
        "F3+S        reload sound system\n"
        "F3+T        reload resources\n"
        "F3+1/2/3    frame/tick/memory chart";

    int textWidth = text_block_width(minecraft->font, help);
    int lineSpacing = LIBMATTI_FML_SimpleFont_LineSpacing(minecraft->font);
    int lines = 1;
    for (const char *p = help; *p != '\0'; p++)
        if (*p == '\n')
            lines++;
    float x = ((float) virtualWidth - (float) textWidth) * 0.5f;
    float y = ((float) virtualHeight - (float) (lines * lineSpacing)) * 0.5f;
    if (x < 12.0f)
        x = 12.0f;
    if (y < 12.0f)
        y = 12.0f;

// The panel is cleared in window pixels; the text below is positioned in
    // the virtual debug space (virtual * DEBUG_TEXT_SCALE = pixels).
    int panelX = (int) ((x - 14.0f) * DEBUG_TEXT_SCALE);
    int panelY = (int) ((y - 14.0f) * DEBUG_TEXT_SCALE);
    int panelWidth = (int) ((float) (textWidth + 28) * DEBUG_TEXT_SCALE);
    int panelHeight = (int) ((float) (lines * lineSpacing + 28) * DEBUG_TEXT_SCALE);
    if (panelX < 0)
        panelX = 0;
    if (panelY < 0)
        panelY = 0;
    if (panelX + panelWidth > width)
        panelWidth = width - panelX;
    if (panelY + panelHeight > height)
        panelHeight = height - panelY;
    draw_loading_rect(panelX, panelY, panelWidth, panelHeight, 0.03f, 0.03f, 0.05f);

// glClear does not touch the program/VAO bindings, but re-establishing the
    // font state keeps this helper independent of draw order.
    debug_text_begin(minecraft, width, height, &virtualWidth, &virtualHeight);
    debug_draw_block(minecraft, x, y, help, 0xFFFFFFFFu);
}

static void render_debug_overlay(LIBMATTI_MC_Minecraft *minecraft, int width, int height)
{
    if (!minecraft->debugOpen || minecraft->font == NULL || minecraft->fontProgram == 0
        || width <= 0 || height <= 0)
        return;

    if (minecraft->debugChart > 0 && !minecraft->debugHelp)
        draw_debug_chart(minecraft, width, height);

    char left[4096];
    char right[2048];
    build_debug_texts(minecraft, left, sizeof(left), right, sizeof(right));

    int virtualWidth = 0, virtualHeight = 0;
    debug_text_begin(minecraft, width, height, &virtualWidth, &virtualHeight);

// Java: the F3+Q help replaces the regular debug screen instead of
    // stacking on top of it.
    if (minecraft->debugHelp)
        draw_debug_help(minecraft, width, height, virtualWidth, virtualHeight);
    else
    {
        debug_draw_block(minecraft, 6.0f, 6.0f, left, 0xFFFFFFFFu);

        int rightWidth = text_block_width(minecraft->font, right);
        float rightX = (float) virtualWidth - (float) rightWidth - 6.0f;
        if (rightX < 6.0f)
            rightX = 6.0f;
        debug_draw_block(minecraft, rightX, 6.0f, right, 0xFFFFFFFFu);
    }

    double now = LIBMATTI_GLFW_glfwGetTime();
    if (now < minecraft->debugStatusUntil && minecraft->debugStatus[0] != '\0')
    {
        float y = (float) virtualHeight - 34.0f;
        if (minecraft->debugChart > 0)
            y -= 160.0f;
        debug_draw_block(minecraft, 6.0f, y, minecraft->debugStatus, 0xFFFFE080u);
    }

    if (minecraft->debugFocusPaused)
        debug_draw_block(minecraft, 6.0f, (float) virtualHeight * 0.5f,
                         "Game paused (window lost focus)", 0xFFFF7070u);

    debug_text_end(width, height);
}

static void render_debug_geometry(LIBMATTI_MC_Minecraft *minecraft, const float *mvp)
{
    if (minecraft->firstPersonRenderer == NULL || mvp == NULL)
        return;

// Java: DebugScreenOverlay.render3dCrosshair - the X/Y/Z axes drawn from
    // the hit point of the targeted block.
    if (minecraft->debugOpen && minecraft->hasTargetBlock)
    {
        LIBMATTI_MC_Direction face = (LIBMATTI_MC_Direction) minecraft->targetBlockFace;
        float cx = (float) minecraft->targetBlockX + 0.5f
                   + 0.5f * (float) LIBMATTI_MC_Direction_GetStepX(face);
        float cy = (float) minecraft->targetBlockY + 0.5f
                   + 0.5f * (float) LIBMATTI_MC_Direction_GetStepY(face);
        float cz = (float) minecraft->targetBlockZ + 0.5f
                   + 0.5f * (float) LIBMATTI_MC_Direction_GetStepZ(face);
        float axes[18] = {cx, cy, cz, cx + 1.0f, cy, cz, cx, cy, cz,
                          cx, cy + 1.0f, cz, cx, cy, cz, cx, cy, cz + 1.0f};
        LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(minecraft->firstPersonRenderer, mvp,
                                                         axes, 2, 1.0f, 0.25f, 0.25f, 0.9f, 2.0f);
        LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(minecraft->firstPersonRenderer, mvp,
                                                         axes + 6, 2, 0.25f, 1.0f, 0.25f, 0.9f,
                                                         2.0f);
        LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(minecraft->firstPersonRenderer, mvp,
                                                         axes + 12, 2, 0.3f, 0.4f, 1.0f, 0.9f,
                                                         2.0f);
    }

    if (minecraft->debugHitboxes && minecraft->level != NULL)
    {
        int count = LIBMATTI_MC_Level_GetEntityCount((LIBMATTI_MC_Level *) minecraft->level);
        for (int i = 0; i < count; i++)
        {
            LIBMATTI_MC_Entity *entity =
                LIBMATTI_MC_Level_GetEntity((LIBMATTI_MC_Level *) minecraft->level, i);
            if (entity == NULL)
                continue;
            const LIBMATTI_MC_AABB *box = LIBMATTI_MC_Entity_GetBoundingBox(entity);
            if (box == NULL)
                continue;
            LIBMATTI_MC_FirstPersonRenderer_RenderDebugBox(
                minecraft->firstPersonRenderer, mvp, box->minX - 0.002, box->minY - 0.002,
                box->minZ - 0.002, box->maxX + 0.002, box->maxY + 0.002, box->maxZ + 0.002,
                1.0f, 1.0f, 1.0f, 0.85f, 1.0f);
        }
    }

    if (minecraft->debugChunkBorders && minecraft->localPlayer != NULL && minecraft->level != NULL)
    {
        LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
        int centerX = LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->x));
        int centerZ = LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->z));
        int radius = 2;
        if (minecraft->worldRenderer != NULL)
            radius = LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer);
        if (radius > 4)
            radius = 4;
        int minX = (centerX - radius) * 16;
        int maxX = (centerX + radius + 1) * 16;
        int minZ = (centerZ - radius) * 16;
        int maxZ = (centerZ + radius + 1) * 16;
        int minY = ((LIBMATTI_MC_Level *) minecraft->level)->heightAccessor.minY;
        int maxY = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(
            &((LIBMATTI_MC_Level *) minecraft->level)->heightAccessor);
// Java: renderChunkBorders - one vertical edge at every chunk corner in
        // the square around the player. Radius is clamped to 4 above, so the
        // worst case is (2 * 4 + 2)^2 corners with two vertices each.
        float vertices[(2 * 4 + 2) * (2 * 4 + 2) * 2 * 3];
        int vertexCount = 0;
        for (int x = minX; x <= maxX; x += 16)
        {
            for (int z = minZ; z <= maxZ; z += 16)
            {
                float *v = &vertices[vertexCount * 3];
                v[0] = (float) x;
                v[1] = (float) minY;
                v[2] = (float) z;
                v[3] = (float) x;
                v[4] = (float) maxY;
                v[5] = (float) z;
                vertexCount += 2;
            }
        }
        LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(
            minecraft->firstPersonRenderer, mvp, vertices, vertexCount, 0.75f, 0.75f, 0.75f, 0.55f,
            1.0f);
    }
}

// Screenshot harness: MATTI_SCREENSHOT reads the bound read framebuffer by
// default (the world FBO) and MATTI_SCREENSHOT_WINDOW reads the swapped
// window content after the blit and overlays. The PPM writer flips the GL
// bottom-up rows so both paths produce a top-down image.
static int screenshot_due_for_frame(void)
{
    static int shot_frame = 0;
    if (getenv("MATTI_SCREENSHOT") == NULL)
        return 0;
    int target = 3;
    if (getenv("MATTI_SCREENSHOT_FRAME") != NULL)
        target = atoi(getenv("MATTI_SCREENSHOT_FRAME"));
    shot_frame++;
    return shot_frame >= target;
}

static void write_screenshot_ppm(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return;
    int fbw = 0, fbh = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(LIBMATTI_GLFW_glfwGetCurrentContext(), &fbw, &fbh);
    if (fbw <= 0 || fbh <= 0)
        return;
    unsigned char *pixels = malloc((size_t) fbw * (size_t) fbh * 3);
    if (pixels == NULL)
        return;
    LIBMATTI_GL_glPixelStorei(LIBMATTI_GL_GL_PACK_ALIGNMENT, 1);
    LIBMATTI_GL_glReadPixels(0, 0, fbw, fbh, LIBMATTI_GL_GL_RGB, LIBMATTI_GL_GL_UNSIGNED_BYTE, pixels);
    LIBMATTI_GL_glPixelStorei(LIBMATTI_GL_GL_PACK_ALIGNMENT, 4);

    int outFd = open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    FILE *out = outFd >= 0 ? fdopen(outFd, "wb") : NULL;
    if (out == NULL)
    {
        if (outFd >= 0)
            close(outFd);
    }
    else
    {
        fprintf(out, "P6\n%d %d\n255\n", fbw, fbh);
        for (int y = fbh - 1; y >= 0; y--)
            fwrite(pixels + (size_t) y * (size_t) fbw * 3, 1, (size_t) fbw * 3, out);
        fclose(out);
    }
    free(pixels);
}








static LIBMATTI_FML_SimpleFont *load_font(void)
{
    unsigned char *data = NULL;
    size_t length = 0;



    const char *base = MATTI_SOURCE_DIR;
    const char *relative =
        "/vendor/FancyModLoader/earlydisplay/src/main/resources/net/neoforged/fml/earlydisplay/theme/Monocraft.ttf";

    char path[1024];
    snprintf(path, sizeof(path), "%s%s", base, relative);

    FILE *file = fopen(path, "rb");
    if (file != NULL)
    {
        fseek(file, 0, SEEK_END);
        long size = ftell(file);
        fseek(file, 0, SEEK_SET);
        if (size > 0)
        {
            data = malloc((size_t) size);
            if (fread(data, 1, (size_t) size, file) != (size_t) size)
            {
                free(data);
                data = NULL;
            }
            else
            {
                length = (size_t) size;
            }
        }
        fclose(file);
    }



    if (data == NULL)
    {
        length = LIBMATTI_MC_EmbeddedFont_Monocraft_Size;
        data = malloc(length);
        if (data != NULL)
            memcpy(data, LIBMATTI_MC_EmbeddedFont_Monocraft, length);
    }

    if (data == NULL)
    {
        fprintf(stderr, "ERROR: theme font not available (repo path and embedded copy failed)\n");
        return NULL;
    }

    LIBMATTI_FML_SimpleFont *font = LIBMATTI_FML_SimpleFont_New(data, length);
    free(data);
    return font;
}

// Java: MouseHandler.onMove - the mouse-look. The cursor is captured
// (GLFW_CURSOR_DISABLED) and its per-frame delta turns the LOCAL PLAYER's
// entity rotation through Entity.turn (0.15 sensitivity, the +-90 pitch
// clamp) - the camera follows the entity. The enabled flag absorbs the first
// frame: the fresh grab reports the jump to the window centre as one huge
// delta that must not turn the camera.
static void updateMouseLook(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->window == 0 || minecraft->localPlayer == NULL) return;
    if (minecraft->creativeOpen || minecraft->chatOpen || minecraft->pauseMenu)
    {
        LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                       LIBMATTI_GLFW_CURSOR_NORMAL);
        double cx = 0.0, cy = 0.0;
        LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
        minecraft->lastCursorX = cx;
        minecraft->lastCursorY = cy;
        return;
    }

    if (!minecraft->mouseLookInitialized)
    {
        minecraft->mouseLookInitialized = 1;
        LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                       LIBMATTI_GLFW_CURSOR_DISABLED);
    }
    // Java: Escape is handled by the screen stack (GameMenuScreen); it no
    // longer stops the client directly.
    minecraft->creativeSuppressEscape = 0;
    minecraft->chatSuppressEscape = 0;

    double cx = 0.0, cy = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
    if (minecraft->mouseLookEnabled)
    {
        float dx = (float) (cx - minecraft->lastCursorX);
        float dy = (float) (cy - minecraft->lastCursorY);
// Java: MouseHandler.turnPlayer -> entity.turn(dx, dy). Moving the mouse
        // up sends a negative delta, which decreases xRot and looks up.
        // Java: MouseHandler.turnPlayer -> entity.turn(dx, dy). GLFW's
        // screen-space dy has the same sign as the vanilla mouse delta
        // (positive = down), and Entity.turn turns positive pitch downward.
        LIBMATTI_MC_Entity_Turn(&minecraft->localPlayer->player.base.base, (double) dx, (double) dy);
    }
    minecraft->lastCursorX = cx;
    minecraft->lastCursorY = cy;
    minecraft->mouseLookEnabled = 1;
}

// Java: LocalPlayer.aiStep -> the travel impulse - the input move vector turns
// into the walk acceleration in the entity's yaw plane (Java: xxa * cos(yawRad)
// - zza * sin(yawRad) over the movedRelative basis); the port folds the
// LivingEntity friction into a flat per-frame walk speed scaled by the abilities
// walking speed. The gravity rides Java's LivingEntity.aiStep default (-0.08
// per tick, * 0.98 the drag), the jump impulse below.
static void apply_walk(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->window == 0 || minecraft->localPlayer == NULL) return;
    LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
    int blocked = minecraft->chatOpen || minecraft->pauseMenu;

// Java: KeyMapping.set(key, glfwGetKey(window, key) == GLFW_PRESS) - the
    // skeleton polls the movement keys before the input tick (the real client
    // feeds the same pair through the key callbacks)
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 87,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_W) == LIBMATTI_GLFW_PRESS);
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 83,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_S) == LIBMATTI_GLFW_PRESS);
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 65,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_A) == LIBMATTI_GLFW_PRESS);
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 68,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_D) == LIBMATTI_GLFW_PRESS);
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 32,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_SPACE) == LIBMATTI_GLFW_PRESS);
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 340,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_LEFT_SHIFT) == LIBMATTI_GLFW_PRESS);
    LIBMATTI_MC_KeyMapping_Set(LIBMATTI_MC_InputConstants_KEYSYM, 341,
                               !blocked && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_LEFT_CONTROL) == LIBMATTI_GLFW_PRESS);

// Java: LocalPlayer.tick -> input.tick() - the Input record + move vector
    LIBMATTI_MC_LocalPlayer_TickInput(minecraft->localPlayer);
    const LIBMATTI_MC_Input *presses = LIBMATTI_MC_LocalPlayer_GetKeyPresses(minecraft->localPlayer);


    LIBMATTI_MC_Vec2 move = LIBMATTI_MC_LocalPlayer_GetMoveVector(minecraft->localPlayer);
    int hasInput = move.x != 0.0f || move.y != 0.0f;
    double walkStartX = entity->x;
    double walkStartY = entity->y;
    double walkStartZ = entity->z;
    float fallBeforeLanding = entity->fallDistance;
    float blockFriction =
        LIBMATTI_MC_Entity_OnGround(entity) ? player_friction(minecraft, entity) : 0.6f;
// Java: LocalPlayer.aiStep -> LivingEntity.travel. The walk itself lives in
    // LocalPlayer so a harness can drive it without the client loop.
    LIBMATTI_MC_LocalPlayer_Travel(minecraft->localPlayer, presses, blockFriction,
                                   minecraft->worldRenderer);
    int nowOnGround = LIBMATTI_MC_Entity_OnGround(entity);

// Java: the walk animation rides the horizontal position delta. Pressing into
    // a wall keeps the input down but moves nothing, so the hand bob freezes
    // instead of swinging against the wall; a deliberate stop resets it.
    double walkedX = entity->x - walkStartX;
    double walkedZ = entity->z - walkStartZ;
    int walked = walkedX * walkedX + walkedZ * walkedZ > 1.0e-8;
    if (!hasInput || !nowOnGround)
        minecraft->walkPhase = 0.0f;
    else if (walked)
        minecraft->walkPhase += 0.45f;

    if (!minecraft->wasOnGround && nowOnGround && fallBeforeLanding > 0.5f)
        LIBMATTI_Sound_Play(LIBMATTI_SOUND_LAND);
    minecraft->wasOnGround = nowOnGround;

    if (nowOnGround && walked)
    {
        minecraft->stepDistance +=
            sqrtf((float) (walkedX * walkedX + walkedZ * walkedZ));
        if (minecraft->stepDistance >= 1.6f)
        {
            minecraft->stepDistance = 0.0f;
            LIBMATTI_Sound_Play(LIBMATTI_SOUND_STEP);
        }
    }
    else if (!hasInput)
        minecraft->stepDistance = 0.0f;

    if (minecraft->handSwing > 0.0f)
    {
        minecraft->handSwing += 0.18f;
        if (minecraft->handSwing >= 1.0f)
            minecraft->handSwing = 0.0f;
    }




    static int debugPos = -1;
    if (debugPos < 0)
        debugPos = getenv("MATTI_DEBUG_POS") != NULL;
    if (debugPos)
    {
        static int posFrame = 0;
        if (posFrame++ % 20 == 0)
            fprintf(stderr, "[POS] x=%.2f y=%.2f z=%.2f onGround=%d move=(%.2f,%.2f) fwdMap=%d rawW=%d\n",
                    entity->x, entity->y, entity->z,
                    LIBMATTI_MC_Entity_OnGround(entity), move.x, move.y,
                    LIBMATTI_MC_KeyMapping_Forward() != NULL,
                    LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_W));
    }
}

// ---------------------------------------------------------------------------
// Vulkan world path (MATTI_API=vulkan). Section meshes stay on the CPU
// (CompiledSectionMesh keeps its CpuSectionMesh), so the renderer can combine
// every compiled section into one vertex/index buffer without a GL context.
// ---------------------------------------------------------------------------
#define VULKAN_BLOCK_STRIDE 32

static void vulkan_upload_atlas(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->worldAtlasUploaded || minecraft->modelManager == NULL)
        return;
    LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_ModelManager_GetAtlas(minecraft->modelManager);
    if (atlas == NULL || atlas->base.pixels == NULL || atlas->base.pixels->width <= 0
        || atlas->base.pixels->height <= 0)
        return;
    const LIBMATTI_B3D_NativeImage *pixels = atlas->base.pixels;
    if (LIBMATTI_Render_WorldUploadAtlas(minecraft->renderer, pixels->pixels, pixels->width,
                                         pixels->height))
    {
        minecraft->worldAtlasUploaded = 1;
        fprintf(stderr, "[TERRAINTEX] uploaded Vulkan atlas=%dx%d\n", pixels->width,
                pixels->height);
    }
}

// The concatenated world mesh is rebuilt from every loaded section, so each
// rebuild copies the whole streamed world into one buffer and stalls the
// device. Chunks finish baking in bursts, and rebuilding per burst throttled
// the frame rate to single digits, so coalesce them: upload once the stream
// has been quiet for a moment, and at the latest after the maximum wait so a
// walking player still sees new terrain promptly.
#define WORLD_MESH_SETTLE_MS 120
#define WORLD_MESH_MAX_WAIT_MS 600

static void vulkan_upload_world_mesh(LIBMATTI_MC_Minecraft *minecraft)
{
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher = minecraft->sectionDispatcher;
    if (dispatcher == NULL)
        return;
    long long revision = LIBMATTI_MC_SectionRenderDispatcher_GetRevision(dispatcher);
    if (revision == minecraft->worldMeshRevision)
        return;
    // A streamed chunk registers all of its sections at once, but the CPU
    // bake still leaves some of them dirty. Uploading then drew the chunk's
    // bottom sections only (a flat stone/bedrock top with nothing above it).
    // Keep the previous complete mesh until every section has its CPU mesh.
    if (LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(dispatcher) > 0)
        return;

    static long long pendingRevision = -1;
    static long long pendingSince = 0;
    static long long uploadedAt = 0;
    long long nowMs = LIBMATTI_JL_System_CurrentTimeMillis();
    if (pendingRevision != revision)
    {
        pendingRevision = revision;
        pendingSince = nowMs;
    }
    if (nowMs - pendingSince < WORLD_MESH_SETTLE_MS
        && nowMs - uploadedAt < WORLD_MESH_MAX_WAIT_MS)
        return;

    long vertexBytes = 0;
    long indexCount = 0;
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        const LIBMATTI_MC_CompiledSectionMesh *compiled =
            LIBMATTI_MC_RenderSection_GetCompiled(dispatcher->sections[i]);
        const LIBMATTI_MC_CpuSectionMesh *cpu = LIBMATTI_MC_CompiledSectionMesh_GetCpuMesh(compiled);
        if (cpu == NULL)
            continue;
        for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
        {
            const LIBMATTI_MC_CpuSectionLayer *source = &cpu->layers[layer];
            if (source->vertexData == NULL || source->vertexSize <= 0 || source->indexCount <= 0)
                continue;
            vertexBytes += source->vertexSize;
            indexCount += source->indexCount;
        }
    }
    if (vertexBytes <= 0 || indexCount <= 0)
        return;

    unsigned char *vertices = malloc((size_t) vertexBytes);
    uint32_t *indices = malloc((size_t) indexCount * sizeof(uint32_t));
    if (vertices == NULL || indices == NULL)
    {
        free(vertices);
        free(indices);
        return;
    }

    long vertexUsed = 0;
    int indexUsed = 0;
    int opaqueCount = 0;
// Opaque layers first (solid + cutout), translucent last so it can be blended
    // in a second draw with the depth writes off.
    const LIBMATTI_MC_ChunkSectionLayer order[] = {
        LIBMATTI_MC_ChunkSectionLayer_SOLID,
        LIBMATTI_MC_ChunkSectionLayer_CUTOUT,
        LIBMATTI_MC_ChunkSectionLayer_TRANSLUCENT,
    };
    for (size_t pass = 0; pass < sizeof(order) / sizeof(order[0]); pass++)
    {
        LIBMATTI_MC_ChunkSectionLayer layer = order[pass];
        for (int i = 0; i < dispatcher->sectionCount; i++)
        {
            const LIBMATTI_MC_CompiledSectionMesh *compiled =
                LIBMATTI_MC_RenderSection_GetCompiled(dispatcher->sections[i]);
            const LIBMATTI_MC_CpuSectionMesh *cpu =
                LIBMATTI_MC_CompiledSectionMesh_GetCpuMesh(compiled);
            if (cpu == NULL)
                continue;
            const LIBMATTI_MC_CpuSectionLayer *source = &cpu->layers[layer];
            if (source->vertexData == NULL || source->vertexSize <= 0 || source->indexCount <= 0)
                continue;
            memcpy(vertices + vertexUsed, source->vertexData, (size_t) source->vertexSize);
            uint32_t baseVertex = (uint32_t) (vertexUsed / VULKAN_BLOCK_STRIDE);
            int indexBytes = LIBMATTI_B3D_VertexFormat_IndexType_Bytes(source->indexType);
            for (int index = 0; index < source->indexCount; index++)
            {
                uint32_t value = indexBytes == 4
                                     ? ((const uint32_t *) source->indexData)[index]
                                     : ((const uint16_t *) source->indexData)[index];
                indices[indexUsed++] = value + baseVertex;
            }
            vertexUsed += source->vertexSize;
        }
        if (layer != LIBMATTI_MC_ChunkSectionLayer_TRANSLUCENT)
            opaqueCount = indexUsed;
    }

    if (LIBMATTI_Render_WorldUploadMesh(minecraft->renderer, vertices, vertexUsed, indices,
                                        indexUsed, opaqueCount))
    {
        minecraft->worldMeshRevision = revision;
        uploadedAt = nowMs;
        if (getenv("MATTI_LOG_UPLOADS") != NULL)
            fprintf(stderr, "[VULKAN] uploaded terrain: %ld bytes, %d indices (%d opaque)\n",
                    vertexUsed, indexUsed, opaqueCount);
    }
    free(vertices);
    free(indices);
}

static void vulkan_build_camera_mvp(LIBMATTI_MC_Minecraft *minecraft, LIBMATTI_JOML_Matrix4f *out,
                                    LIBMATTI_JOML_Matrix4f *outProjection,
                                    LIBMATTI_JOML_Matrix4f *outView,
                                    LIBMATTI_JOML_Matrix4f *outViewRotOnly)
{
    int width = 0, height = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &width, &height);
    if (width <= 0) width = 854;
    if (height <= 0) height = 480;

// Java: the GameRenderer camera rotation, with the same env overrides the GL
    // path keeps for deterministic captures.
    float camYaw = minecraft->camera.yRot;
    float camPitch = minecraft->camera.xRot;
    if (getenv("MATTI_CAM_YAW") != NULL)
        camYaw = (float) atof(getenv("MATTI_CAM_YAW"));
    if (getenv("MATTI_CAM_PITCH") != NULL)
        camPitch = (float) atof(getenv("MATTI_CAM_PITCH"));
    LIBMATTI_MC_Camera_SetRotation(&minecraft->camera, camYaw, camPitch);

    LIBMATTI_JOML_Matrix4f proj, view;
    LIBMATTI_JOML_Matrix4f_SetPerspective(&proj, 1.2217f, (float) width / (float) height,
                                          0.05f, 1000.0f);
    proj.m11 = -proj.m11;
    LIBMATTI_MC_GameRenderer_BuildRotationMatrix(&minecraft->camera, &view);
    LIBMATTI_JOML_Matrix4f_Mul(&proj, &view, out);
    if (outProjection != NULL)
        memcpy(outProjection, &proj, sizeof(proj));
    if (outView != NULL)
        memcpy(outView, &view, sizeof(view));
    if (outViewRotOnly != NULL)
    {
        memcpy(outViewRotOnly, &view, sizeof(view));
        outViewRotOnly->m30 = 0.0f;
        outViewRotOnly->m31 = 0.0f;
        outViewRotOnly->m32 = 0.0f;
    }
}

// ---------------------------------------------------------------------------
// Vulkan sky/cloud layers (render.h: LIBMATTI_Render_WorldUploadLayer). The
// SkyRenderer/CloudRenderer keep CPU copies, so the meshes upload without a GL
// context; per-frame transforms are the same matrices the GL pass builds.
// ---------------------------------------------------------------------------
#define VULKAN_LAYER_STRIDE 24

typedef struct VulkanLayerVertex
{
    float position[3];
    float uv[2];
    unsigned char color[4];
} VulkanLayerVertex;

static void vulkan_layer_white(VulkanLayerVertex *vertex)
{
    vertex->color[0] = 255;
    vertex->color[1] = 255;
    vertex->color[2] = 255;
    vertex->color[3] = 255;
}

static int vulkan_upload_layer_geometry(LIBMATTI_MC_Minecraft *minecraft, int layer,
                                        const VulkanLayerVertex *vertices, int vertexCount,
                                        const uint32_t *indices, int indexCount,
                                        const void *pixels, int width, int height, int repeat)
{
    if (vertices == NULL || indices == NULL || vertexCount <= 0 || indexCount <= 0)
        return 0;
    return LIBMATTI_Render_WorldUploadLayer(minecraft->renderer, layer, vertices,
                                            (long) vertexCount * VULKAN_LAYER_STRIDE, indices,
                                            indexCount, pixels, width, height, repeat);
}

static uint32_t *vulkan_sequential_indices(int vertexCount)
{
    if (vertexCount <= 0)
        return NULL;
    uint32_t *indices = malloc(sizeof(uint32_t) * (size_t) vertexCount);
    if (indices == NULL)
        return NULL;
    for (int i = 0; i < vertexCount; i++)
        indices[i] = (uint32_t) i;
    return indices;
}

static uint32_t *vulkan_quad_indices(int quadCount)
{
    if (quadCount <= 0)
        return NULL;
    uint32_t *indices = malloc(sizeof(uint32_t) * 6 * (size_t) quadCount);
    if (indices == NULL)
        return NULL;
    for (int q = 0; q < quadCount; q++)
    {
        uint32_t base = (uint32_t) (q * 4);
        indices[q * 6 + 0] = base;
        indices[q * 6 + 1] = base + 1;
        indices[q * 6 + 2] = base + 2;
        indices[q * 6 + 3] = base + 2;
        indices[q * 6 + 4] = base + 3;
        indices[q * 6 + 5] = base;
    }
    return indices;
}

static int vulkan_upload_sky_layer(LIBMATTI_MC_Minecraft *minecraft, int layer,
                                   const float *source, int floats, int stride, int colorAlpha,
                                   int quads, const void *pixels, int width, int height)
{
    int vertexCount = floats / stride;
    if (source == NULL || vertexCount <= 0)
        return 0;
    if (quads && (vertexCount % 4) != 0)
        quads = 0;
    VulkanLayerVertex *vertices = calloc((size_t) vertexCount, sizeof(*vertices));
    uint32_t *indices = quads ? vulkan_quad_indices(vertexCount / 4)
                              : vulkan_sequential_indices(vertexCount);
    if (vertices == NULL || indices == NULL)
    {
        free(vertices);
        free(indices);
        return 0;
    }
// POSITION_TEX layers carry their sprite UVs; POSITION_COLOR carries the
    // sunrise alpha in the fifth float.
    int hasUv = stride >= 5 && colorAlpha < 0;
    for (int i = 0; i < vertexCount; i++)
    {
        const float *v = source + (size_t) i * (size_t) stride;
        vertices[i].position[0] = v[0];
        vertices[i].position[1] = v[1];
        vertices[i].position[2] = v[2];
        if (hasUv)
        {
            vertices[i].uv[0] = v[3];
            vertices[i].uv[1] = v[4];
        }
        vulkan_layer_white(&vertices[i]);
        if (colorAlpha >= 0 && colorAlpha < stride)
            vertices[i].color[3] = (unsigned char) (v[colorAlpha] * 255.0f);
    }
    int indexCount = quads ? vertexCount / 4 * 6 : vertexCount;
    int uploaded = vulkan_upload_layer_geometry(minecraft, layer, vertices, vertexCount, indices,
                                                indexCount, pixels, width, height, 0);
    free(vertices);
    free(indices);
    return uploaded;
}

// The moon buffer holds one quad per phase; the layer only carries the active
// phase (re-uploaded when the day advances), like the GL draw's index offset.
static void vulkan_upload_moon_phase(LIBMATTI_MC_Minecraft *minecraft, int phase)
{
    LIBMATTI_MC_SkyGeometry geometry;
    if (!LIBMATTI_MC_SkyRenderer_GetGeometry(minecraft->skyRenderer, &geometry))
        return;
    if (phase < 0 || phase >= LIBMATTI_MC_MoonPhase_COUNT
        || geometry.moonFloats < LIBMATTI_MC_MoonPhase_COUNT * 4 * 5)
        return;
    if (minecraft->celestialsAtlas == NULL || minecraft->celestialsAtlas->base.pixels == NULL)
        return;
    const LIBMATTI_B3D_NativeImage *pixels = minecraft->celestialsAtlas->base.pixels;
    if (vulkan_upload_sky_layer(minecraft, LIBMATTI_WORLD_LAYER_SKY_MOON,
                                geometry.moon + (size_t) phase * 4 * 5, 4 * 5, 5, -1, 1,
                                pixels->pixels, pixels->width, pixels->height))
        minecraft->worldMoonPhase = phase;
}

static void vulkan_upload_sky(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->worldSkyUploaded || minecraft->skyRenderer == NULL)
        return;
    LIBMATTI_MC_SkyGeometry geometry;
    if (!LIBMATTI_MC_SkyRenderer_GetGeometry(minecraft->skyRenderer, &geometry))
        return;

    const void *atlasPixels = NULL;
    int atlasWidth = 0, atlasHeight = 0;
    if (minecraft->celestialsAtlas != NULL && minecraft->celestialsAtlas->base.pixels != NULL)
    {
        atlasPixels = minecraft->celestialsAtlas->base.pixels->pixels;
        atlasWidth = minecraft->celestialsAtlas->base.pixels->width;
        atlasHeight = minecraft->celestialsAtlas->base.pixels->height;
    }

    int uploaded = 1;
    if (!vulkan_upload_sky_layer(minecraft, LIBMATTI_WORLD_LAYER_SKY_DISC, geometry.topDisc,
                                 geometry.topDiscFloats, 3, -1, 0, NULL, 0, 0))
        uploaded = 0;
    if (!vulkan_upload_sky_layer(minecraft, LIBMATTI_WORLD_LAYER_SKY_SUNRISE, geometry.sunrise,
                                 geometry.sunriseFloats, 5, 4, 0, NULL, 0, 0))
        uploaded = 0;
    if (atlasPixels != NULL)
    {
        if (!vulkan_upload_sky_layer(minecraft, LIBMATTI_WORLD_LAYER_SKY_SUN, geometry.sun,
                                     geometry.sunFloats, 5, -1, 1, atlasPixels, atlasWidth,
                                     atlasHeight))
            uploaded = 0;
        vulkan_upload_moon_phase(minecraft, 0);
    }
    if (!vulkan_upload_sky_layer(minecraft, LIBMATTI_WORLD_LAYER_SKY_STARS, geometry.stars,
                                 geometry.starFloats, 3, -1, 1, NULL, 0, 0))
        uploaded = 0;

    minecraft->worldSkyUploaded = uploaded;
    if (uploaded)
        fprintf(stderr, "[VULKAN] uploaded sky layers (disc, sunrise, sun, moon, stars)\n");
}

static void vulkan_upload_clouds(LIBMATTI_MC_Minecraft *minecraft)
{
    LIBMATTI_MC_CloudRenderer *clouds = minecraft->cloudRenderer;
    if (clouds == NULL)
        return;
    int revision = LIBMATTI_MC_CloudRenderer_GetRevision(clouds);
    if (revision == minecraft->worldCloudRevision)
        return;

    int sourceCount = 0;
    const float *mesh = LIBMATTI_MC_CloudRenderer_GetMesh(clouds, &sourceCount);
    int vertexCount = sourceCount / 3 * 3;
    if (mesh == NULL || vertexCount <= 0)
        return;

    VulkanLayerVertex *vertices = malloc(sizeof(*vertices) * (size_t) vertexCount);
    uint32_t *indices = vulkan_sequential_indices(vertexCount);
    int cloudWidth = 0, cloudHeight = 0;
    unsigned char *pixels = LIBMATTI_MC_CloudRenderer_CreateTextureRGBA(clouds, &cloudWidth,
                                                                        &cloudHeight);
    if (vertices == NULL || indices == NULL)
    {
        free(vertices);
        free(indices);
        free(pixels);
        return;
    }
    for (int i = 0; i < vertexCount; i++)
    {
        const float *v = mesh + (size_t) i * 5;
        vertices[i].position[0] = v[0];
        vertices[i].position[1] = v[1];
        vertices[i].position[2] = v[2];
        vertices[i].uv[0] = v[3];
        vertices[i].uv[1] = v[4];
        vulkan_layer_white(&vertices[i]);
    }
    if (vulkan_upload_layer_geometry(minecraft, LIBMATTI_WORLD_LAYER_CLOUDS, vertices,
                                     vertexCount, indices, vertexCount, pixels, cloudWidth,
                                     cloudHeight, 1))
    {
        minecraft->worldCloudRevision = revision;
        if (getenv("MATTI_LOG_UPLOADS") != NULL)
            fprintf(stderr, "[VULKAN] uploaded clouds: %d vertices\n", vertexCount);
    }
    free(vertices);
    free(indices);
    free(pixels);
}

static void vulkan_draw_sky(LIBMATTI_MC_Minecraft *minecraft,
                            const LIBMATTI_JOML_Matrix4f *projection,
                            const LIBMATTI_JOML_Matrix4f *viewRotOnly, long dayTime,
                            float dayFraction, float skyR, float skyG, float skyB)
{
    if (minecraft->skyRenderer == NULL || getenv("MATTI_NO_SKY") != NULL)
        return;
    const float origin[3] = {0.0f, 0.0f, 0.0f};
    LIBMATTI_JOML_Matrix4f mvp;

// Java: renderSkyDisc - the disc tinted by the sky colour.
    LIBMATTI_JOML_Matrix4f_Mul(projection, viewRotOnly, &mvp);
    LIBMATTI_Render_WorldDrawLayer(minecraft->renderer, LIBMATTI_WORLD_LAYER_SKY_DISC,
                                   (const float *) &mvp, origin, skyR, skyG, skyB, 1.0f);

    // Java: time 0 is 06:00, so the sun starts on the eastern horizon and
    // reaches the zenith at noon. Without the -0.25 turn the sun sat straight
    // overhead at world start and was never visible in the forward view.
    float sunAngle = (dayFraction - 0.25f) * (float) (2.0 * M_PI);
    float moonAngle = sunAngle + (float) M_PI;
    float starAngle = sunAngle;
    LIBMATTI_MC_MoonPhase phase = LIBMATTI_MC_MoonPhase_ByIndex(
        (int) (((dayTime % (24000L * LIBMATTI_MC_MoonPhase_COUNT)) / 24000L)));
    int phaseIndex = LIBMATTI_MC_MoonPhase_Index(phase);
    if (phaseIndex != minecraft->worldMoonPhase)
        vulkan_upload_moon_phase(minecraft, phaseIndex);
    float rainBrightness = 1.0f;
    // Stars only between sunset and sunrise. The old OR condition included
    // dayFraction 0 (06:00), so the daylight blue sky was covered in stars.
    float starBrightness = 0.0f;
    if (dayFraction > 13000.0f / 24000.0f && dayFraction < 23000.0f / 24000.0f)
        starBrightness = 0.5f;

// Java: renderSunriseAndSunset - alpha only around the dawn/dusk edges.
    float sunriseAlpha = 0.0f;
    if ((dayFraction > 71.0f / 24000.0f && dayFraction < 730.0f / 24000.0f)
        || (dayFraction > 21807.0f / 24000.0f && dayFraction < 23757.0f / 24000.0f))
        sunriseAlpha = 0.6f;
    if (sunriseAlpha > 0.001f)
    {
        LIBMATTI_JOML_Matrix4f m;
        memcpy(&m, viewRotOnly, sizeof(m));
        LIBMATTI_JOML_Matrix4f_Rotate(&m, (float) (M_PI / 2.0), 1.0f, 0.0f, 0.0f);
        float flip = LIBMATTI_MC_Mth_Sin(sunAngle) < 0.0f ? 180.0f : 0.0f;
        LIBMATTI_JOML_Matrix4f_Rotate(&m, (float) ((flip + 90.0f) * (M_PI / 180.0)), 0.0f, 0.0f,
                                      1.0f);
        LIBMATTI_JOML_Matrix4f_Scale(&m, 1.0f, 1.0f, sunriseAlpha);
        LIBMATTI_JOML_Matrix4f_Mul(projection, &m, &mvp);
        LIBMATTI_Render_WorldDrawLayer(minecraft->renderer, LIBMATTI_WORLD_LAYER_SKY_SUNRISE,
                                       (const float *) &mvp, origin, 1.0f, 1.0f, 1.0f, 1.0f);
    }

// Java: the Y -90 spin wraps the sun/moon/star X rotations.
    LIBMATTI_JOML_Matrix4f base, m;
    memcpy(&base, viewRotOnly, sizeof(base));
    LIBMATTI_JOML_Matrix4f_Rotate(&base, (float) (-90.0 * (M_PI / 180.0)), 0.0f, 1.0f, 0.0f);

    memcpy(&m, &base, sizeof(m));
    LIBMATTI_JOML_Matrix4f_Rotate(&m, sunAngle, 1.0f, 0.0f, 0.0f);
    LIBMATTI_JOML_Matrix4f_Translate(&m, 0.0f, 100.0f, 0.0f);
    LIBMATTI_JOML_Matrix4f_Scale(&m, 30.0f, 1.0f, 30.0f);
    LIBMATTI_JOML_Matrix4f_Mul(projection, &m, &mvp);
    LIBMATTI_Render_WorldDrawLayer(minecraft->renderer, LIBMATTI_WORLD_LAYER_SKY_SUN,
                                   (const float *) &mvp, origin, 1.0f, 1.0f, 1.0f,
                                   rainBrightness);

    memcpy(&m, &base, sizeof(m));
    LIBMATTI_JOML_Matrix4f_Rotate(&m, moonAngle, 1.0f, 0.0f, 0.0f);
    LIBMATTI_JOML_Matrix4f_Translate(&m, 0.0f, 100.0f, 0.0f);
    LIBMATTI_JOML_Matrix4f_Scale(&m, 20.0f, 1.0f, 20.0f);
    LIBMATTI_JOML_Matrix4f_Mul(projection, &m, &mvp);
    LIBMATTI_Render_WorldDrawLayer(minecraft->renderer, LIBMATTI_WORLD_LAYER_SKY_MOON,
                                   (const float *) &mvp, origin, 1.0f, 1.0f, 1.0f,
                                   rainBrightness);

    if (starBrightness > 0.0f)
    {
        memcpy(&m, &base, sizeof(m));
        LIBMATTI_JOML_Matrix4f_Rotate(&m, starAngle, 1.0f, 0.0f, 0.0f);
        LIBMATTI_JOML_Matrix4f_Mul(projection, &m, &mvp);
        LIBMATTI_Render_WorldDrawLayer(minecraft->renderer, LIBMATTI_WORLD_LAYER_SKY_STARS,
                                       (const float *) &mvp, origin, starBrightness,
                                       starBrightness, starBrightness, starBrightness);
    }
}

static void vulkan_draw_clouds(LIBMATTI_MC_Minecraft *minecraft,
                               const LIBMATTI_JOML_Matrix4f *projection,
                               const LIBMATTI_JOML_Matrix4f *view, long dayTime,
                               float dayFraction)
{
    LIBMATTI_MC_CloudRenderer *clouds = minecraft->cloudRenderer;
    if (clouds == NULL || minecraft->level == NULL || getenv("MATTI_NO_CLOUDS") != NULL)
        return;
    long gameTime = LIBMATTI_MC_Level_GetGameTime((LIBMATTI_MC_Level *) minecraft->level);
    (void) dayTime;
    if (!LIBMATTI_MC_CloudRenderer_Prepare(clouds, LIBMATTI_MC_CloudStatus_FANCY, 192.0f,
                                           minecraft->camera.x, minecraft->camera.y,
                                           minecraft->camera.z, gameTime, 0.0f, 12))
        return;

    vulkan_upload_clouds(minecraft);

    float dim = 1.0f;
    if (dayFraction > 13670.0f / 24000.0f && dayFraction < 22330.0f / 24000.0f)
        dim = 0.35f;
    LIBMATTI_JOML_Matrix4f mvp;
    LIBMATTI_JOML_Matrix4f_Mul(projection, view, &mvp);
    float origin[3];
    LIBMATTI_MC_CloudRenderer_GetOrigin(clouds, origin);
    LIBMATTI_Render_WorldDrawLayer(minecraft->renderer, LIBMATTI_WORLD_LAYER_CLOUDS,
                                   (const float *) &mvp, origin, 1.0f, 1.0f, 1.0f, dim);
}

// ---------------------------------------------------------------------------
// Vulkan overlays: the first-person hand, world-space lines (block outline +
// F3 debug geometry) and the CPU-composited 2D UI frame.
// ---------------------------------------------------------------------------
typedef struct VulkanLineVertex
{
    float x, y, z;
    float u, v;
    unsigned char r, g, b, a;
} VulkanLineVertex;

static void vulkan_line_push(VulkanLineVertex **vertices, int *count, int *capacity,
                             float x0, float y0, float z0, float x1, float y1, float z1,
                             float red, float green, float blue, float alpha)
{
    if (*count + 2 > *capacity)
    {
        int grown = *capacity > 0 ? *capacity * 2 : 128;
        VulkanLineVertex *next = realloc(*vertices, (size_t) grown * sizeof(**vertices));
        if (next == NULL)
            return;
        *vertices = next;
        *capacity = grown;
    }
    unsigned char r = (unsigned char) (red * 255.0f);
    unsigned char g = (unsigned char) (green * 255.0f);
    unsigned char b = (unsigned char) (blue * 255.0f);
    unsigned char a = (unsigned char) (alpha * 255.0f);
    VulkanLineVertex *first = &(*vertices)[*count];
    first->x = x0;
    first->y = y0;
    first->z = z0;
    first->u = 0.0f;
    first->v = 0.0f;
    first->r = r;
    first->g = g;
    first->b = b;
    first->a = a;
    VulkanLineVertex *second = first + 1;
    *second = *first;
    second->x = x1;
    second->y = y1;
    second->z = z1;
    *count += 2;
}

static void vulkan_line_box(VulkanLineVertex **vertices, int *count, int *capacity,
                            double minX, double minY, double minZ, double maxX, double maxY,
                            double maxZ, float red, float green, float blue, float alpha)
{
    float corners[8][3] = {
        {(float) minX, (float) minY, (float) minZ}, {(float) maxX, (float) minY, (float) minZ},
        {(float) maxX, (float) minY, (float) maxZ}, {(float) minX, (float) minY, (float) maxZ},
        {(float) minX, (float) maxY, (float) minZ}, {(float) maxX, (float) maxY, (float) minZ},
        {(float) maxX, (float) maxY, (float) maxZ}, {(float) minX, (float) maxY, (float) maxZ},
    };
    static const int edges[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6,
                                  6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
    for (int i = 0; i < 24; i += 2)
    {
        const float *a = corners[edges[i]];
        const float *b = corners[edges[i + 1]];
        vulkan_line_push(vertices, count, capacity, a[0], a[1], a[2], b[0], b[1], b[2], red,
                         green, blue, alpha);
    }
}

static void vulkan_draw_world_lines(LIBMATTI_MC_Minecraft *minecraft, const float *mvp)
{
    if (minecraft->renderer == NULL || mvp == NULL)
        return;
    VulkanLineVertex *vertices = NULL;
    int count = 0, capacity = 0;

    // The target-block wireframe is intentionally not drawn: it put a black
    // box around the block under the crosshair (the "Hitbox" in the middle of
    // the screen). The block interaction itself is unchanged.

    // Java: DebugScreenOverlay.render3dCrosshair - the X/Y/Z axes.
    if (minecraft->debugOpen && minecraft->hasTargetBlock)
    {
        LIBMATTI_MC_Direction face = (LIBMATTI_MC_Direction) minecraft->targetBlockFace;
        float cx = (float) minecraft->targetBlockX + 0.5f
                   + 0.5f * (float) LIBMATTI_MC_Direction_GetStepX(face);
        float cy = (float) minecraft->targetBlockY + 0.5f
                   + 0.5f * (float) LIBMATTI_MC_Direction_GetStepY(face);
        float cz = (float) minecraft->targetBlockZ + 0.5f
                   + 0.5f * (float) LIBMATTI_MC_Direction_GetStepZ(face);
        vulkan_line_push(&vertices, &count, &capacity, cx, cy, cz, cx + 1.0f, cy, cz, 1.0f,
                         0.25f, 0.25f, 0.9f);
        vulkan_line_push(&vertices, &count, &capacity, cx, cy, cz, cx, cy + 1.0f, cz, 0.25f,
                         1.0f, 0.25f, 0.9f);
        vulkan_line_push(&vertices, &count, &capacity, cx, cy, cz, cx, cy, cz + 1.0f, 0.3f,
                         0.4f, 1.0f, 0.9f);
    }

    // Java: renderHitboxes.
    if (minecraft->debugHitboxes && minecraft->level != NULL)
    {
        int entityCount = LIBMATTI_MC_Level_GetEntityCount((LIBMATTI_MC_Level *) minecraft->level);
        for (int i = 0; i < entityCount; i++)
        {
            LIBMATTI_MC_Entity *entity =
                LIBMATTI_MC_Level_GetEntity((LIBMATTI_MC_Level *) minecraft->level, i);
            if (entity == NULL)
                continue;
            const LIBMATTI_MC_AABB *box = LIBMATTI_MC_Entity_GetBoundingBox(entity);
            if (box == NULL)
                continue;
            vulkan_line_box(&vertices, &count, &capacity, box->minX - 0.002, box->minY - 0.002,
                            box->minZ - 0.002, box->maxX + 0.002, box->maxY + 0.002,
                            box->maxZ + 0.002, 1.0f, 1.0f, 1.0f, 0.85f);
        }
    }

    // Java: renderChunkBorders.
    if (minecraft->debugChunkBorders && minecraft->localPlayer != NULL
        && minecraft->level != NULL)
    {
        LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
        int centerX = LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->x));
        int centerZ = LIBMATTI_MC_SectionPos_BlockToSectionCoord((int) floor(entity->z));
        int radius = 2;
        if (minecraft->worldRenderer != NULL)
            radius = LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer);
        if (radius > 4)
            radius = 4;
        int minX = (centerX - radius) * 16;
        int maxX = (centerX + radius + 1) * 16;
        int minZ = (centerZ - radius) * 16;
        int maxZ = (centerZ + radius + 1) * 16;
        int minY = ((LIBMATTI_MC_Level *) minecraft->level)->heightAccessor.minY;
        int maxY = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(
            &((LIBMATTI_MC_Level *) minecraft->level)->heightAccessor);
        for (int x = minX; x <= maxX; x += 16)
            for (int z = minZ; z <= maxZ; z += 16)
                vulkan_line_push(&vertices, &count, &capacity, (float) x, (float) minY,
                                 (float) z, (float) x, (float) maxY, (float) z, 0.75f, 0.75f,
                                 0.75f, 0.55f);
    }

    if (count > 0 && vertices != NULL)
    {
        if (LIBMATTI_Render_WorldUploadOverlay(minecraft->renderer, LIBMATTI_OVERLAY_LINES,
                                               vertices, (long) count * 24, NULL, 0, 0))
            LIBMATTI_Render_WorldDrawOverlay(minecraft->renderer, LIBMATTI_OVERLAY_LINES, mvp,
                                             1.0f, 1.0f, 1.0f, 1.0f);
    }
    free(vertices);
}

static uint32_t *vulkan_rgba_texture(const LIBMATTI_B3D_NativeImage *image, int force_opaque)
{
    if (image == NULL || image->pixels == NULL || image->width <= 0 || image->height <= 0)
        return NULL;
    size_t count = (size_t) image->width * (size_t) image->height;
    uint32_t *rgba = malloc(count * sizeof(uint32_t));
    if (rgba == NULL)
        return NULL;
    for (size_t i = 0; i < count; i++)
    {
        uint32_t pixel = image->pixels[i];
        uint32_t alpha = force_opaque ? 255u : (pixel >> 24) & 0xFFu;
        rgba[i] = (alpha << 24) | ((pixel & 0x000000FFu) << 16) | (pixel & 0x0000FF00u)
                  | ((pixel & 0x00FF0000u) >> 16);
    }
    return rgba;
}

static void vulkan_draw_hands(LIBMATTI_MC_Minecraft *minecraft, const float *mvp)
{
    if (minecraft->renderer == NULL || minecraft->firstPersonRenderer == NULL || mvp == NULL)
        return;
    LIBMATTI_MC_TextureAtlas *blockAtlas =
        minecraft->modelManager != NULL ? LIBMATTI_MC_ModelManager_GetAtlas(minecraft->modelManager)
                                        : NULL;

    // The arm texture is the real player skin when the vanilla jar provided
    // one; the procedural arm sheet is only the no-jar fallback.
    const LIBMATTI_B3D_NativeImage *armImage = minecraft->armSkin;
    float armUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    if (armImage == NULL)
    {
        if (minecraft->armAtlas == NULL || minecraft->armAtlas->base.pixels == NULL)
            return;
        if (!LIBMATTI_MC_SpriteGetter_SpriteRect(minecraft->armAtlas, "block/player_arm", armUv))
            return;
        armImage = minecraft->armAtlas->base.pixels;
    }

    // Java: ItemInHandRenderer uses the held stack's baked block model; the
    // port uses that block's sprite for the six cube faces.
    LIBMATTI_MC_Item *heldItem = minecraft->hotbarItems[minecraft->hotbarSelected];
    const char *blockSprite = "block/stone";
    static char heldSprite[192];
    int holdingBlock = 0;
    if (heldItem != NULL && heldItem->block != NULL)
    {
        const char *blockId = LIBMATTI_MC_VanillaBlocks_IdOf(
            (LIBMATTI_MC_Block *) heldItem->block);
        const char *path = blockId != NULL ? strrchr(blockId, ':') : NULL;
        path = path != NULL ? path + 1 : blockId;
        if (path != NULL && path[0] != '\0')
        {
            snprintf(heldSprite, sizeof(heldSprite), "block/%s", path);
            blockSprite = heldSprite;
            holdingBlock = 1;
        }
    }

    LIBMATTI_MC_FirstPersonOverlayVertex *arms = NULL;
    LIBMATTI_MC_FirstPersonOverlayVertex *block = NULL;
    int armCount = 0, blockCount = 0;
    if (!LIBMATTI_MC_FirstPersonRenderer_BuildHandMeshUv(
            &minecraft->camera, armUv, blockAtlas, blockSprite, holdingBlock,
            minecraft->walkPhase, minecraft->handSwing, &arms, &armCount, &block,
            &blockCount))
        return;

    if (armCount > 0)
    {
        uint32_t *rgba = NULL;
        if (!minecraft->worldArmTextureUploaded)
            rgba = vulkan_rgba_texture(armImage, 1);
        if ((minecraft->worldArmTextureUploaded || rgba != NULL)
            && LIBMATTI_Render_WorldUploadOverlay(
                minecraft->renderer, LIBMATTI_OVERLAY_HANDS_ARMS, arms,
                (long) armCount * (long) sizeof(*arms), rgba, armImage->width,
                armImage->height))
        {
            if (rgba != NULL)
            {
                minecraft->worldArmTextureUploaded = 1;
                fprintf(stderr, "[VULKAN] uploaded hand arm texture %dx%d (skin=%s)\n",
                        armImage->width, armImage->height,
                        minecraft->armSkin != NULL ? "vanilla" : "procedural");
            }
            LIBMATTI_Render_WorldDrawOverlay(minecraft->renderer,
                                             LIBMATTI_OVERLAY_HANDS_ARMS, mvp, 1.0f, 1.0f,
                                             1.0f, 1.0f);
        }
        free(rgba);
    }

    if (blockCount > 0 && blockAtlas != NULL && blockAtlas->base.pixels != NULL)
    {
        const LIBMATTI_B3D_NativeImage *image = blockAtlas->base.pixels;
        uint32_t *rgba = NULL;
        if (!minecraft->worldBlockTextureUploaded)
            rgba = vulkan_rgba_texture(image, 0);
        if ((minecraft->worldBlockTextureUploaded || rgba != NULL)
            && LIBMATTI_Render_WorldUploadOverlay(
                minecraft->renderer, LIBMATTI_OVERLAY_HANDS_BLOCK, block,
                (long) blockCount * (long) sizeof(*block), rgba, image->width, image->height))
        {
            if (rgba != NULL)
            {
                minecraft->worldBlockTextureUploaded = 1;
                fprintf(stderr, "[VULKAN] uploaded hand block texture %dx%d\n", image->width,
                        image->height);
            }
            LIBMATTI_Render_WorldDrawOverlay(minecraft->renderer,
                                             LIBMATTI_OVERLAY_HANDS_BLOCK, mvp, 1.0f, 1.0f,
                                             1.0f, 1.0f);
        }
        free(rgba);
    }

    free(arms);
    free(block);
}

static uint32_t ui_argb(float red, float green, float blue)
{
    return 0xFF000000u | ((uint32_t) (red * 255.0f) << 16)
           | ((uint32_t) (green * 255.0f) << 8) | (uint32_t) (blue * 255.0f);
}

static int ui_multiline_width(const char *text, int scale)
{
    int widest = 0;
    char line[512];
    while (text != NULL && *text != '\0')
    {
        const char *end = strchr(text, '\n');
        size_t length = end != NULL ? (size_t) (end - text) : strlen(text);
        if (length >= sizeof(line))
            length = sizeof(line) - 1;
        memcpy(line, text, length);
        line[length] = '\0';
        int width = LIBMATTI_UI_TextWidth(line, scale);
        if (width > widest)
            widest = width;
        if (end == NULL)
            break;
        text = end + 1;
    }
    return widest;
}

// Java: LevelLoadingScreen (Reason.OTHER) - the dirt menu background, the
// 2 px-per-chunk status grid centred on screen, "Downloading terrain" above it
// and the 200x2 progress bar below the text. Vanilla draws no percentage.
// Java: Screen.renderMenuBackground - the 16x16 dirt sprite tiled at 32 GUI
// pixels. The menu path caches this, but the world renderer owns a separate
// pixel buffer, so the loading overlay fills its own copy.
static void loading_fill_dirt(uint32_t *pixels, int width, int height, int gui)
{
    static LIBMATTI_UI_Texture *dirt = NULL;
    if (dirt == NULL)
        dirt = LIBMATTI_UI_Texture_Load("gui/options_background.png");
    if (dirt == NULL || dirt->pixels == NULL)
    {
        for (int i = 0; i < width * height; i++)
            pixels[i] = 0xFF2B2119u;
        return;
    }

    int tile = 32 * (gui > 0 ? gui : 1);
    int texture_width = dirt->width;
    int texture_height = dirt->height;
    for (int y = 0; y < height; y++)
    {
        int source_y = (y % tile) * texture_height / tile;
        if (source_y >= texture_height)
            source_y = texture_height - 1;
        const uint32_t *source_row = dirt->pixels + (size_t) source_y * (size_t) texture_width;
        uint32_t *dest_row = pixels + (size_t) y * (size_t) width;
        for (int x = 0; x < width; x++)
        {
            int source_x = (x % tile) * texture_width / tile;
            if (source_x >= texture_width)
                source_x = texture_width - 1;
            dest_row[x] = source_row[source_x] | 0xFF000000u;
        }
    }
}

// Java: the window's GUI scale (Window.calculateScale), derived from the world
// renderer size. The C menu's scale belongs to the menu window, not this one.
static int loading_gui_scale(int width, int height)
{
    int scale = 1;
    while (scale < 4 && width / (scale + 1) >= 320 && height / (scale + 1) >= 240)
        scale++;
    return scale;
}

static void vulkan_ui_loading_screen(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels,
                                     int width, int height)
{
    int gui = loading_gui_scale(width, height);
    loading_fill_dirt(pixels, width, height, gui);

    int gui_width = width / gui;
    int gui_height = height / gui;

    int radius = minecraft->worldRenderer != NULL
                     ? LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer)
                     : 0;
    int diameter = radius * 2 + 1;
    int total_width = diameter * 2;
    int x_start = gui_width / 2 - total_width / 2;
    int y_start = gui_height / 2 - total_width / 2;
    for (int dz = 0; dz < diameter; dz++)
    {
        for (int dx = 0; dx < diameter; dx++)
        {
            int chunk_x = minecraft->worldRenderer != NULL
                              ? minecraft->worldRenderer->centerChunkX + dx - radius
                              : 0;
            int chunk_z = minecraft->worldRenderer != NULL
                              ? minecraft->worldRenderer->centerChunkZ + dz - radius
                              : 0;
            // Java: ChunkStatus.FULL is white, EMPTY is 0x545454.
            int loaded = minecraft->level != NULL
                             && LIBMATTI_MC_Level_HasChunk(
                                    (LIBMATTI_MC_Level *) minecraft->level, chunk_x, chunk_z);
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, (x_start + dx * 2) * gui,
                                         (y_start + dz * 2) * gui, 2 * gui, 2 * gui,
                                         loaded ? 0xFFFFFFFFu : 0xFF545454u);
        }
    }

    int dirty = minecraft->sectionDispatcher != NULL
                    ? LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
                          minecraft->sectionDispatcher)
                    : 0;
    int sections = minecraft->sectionDispatcher != NULL
                       ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(
                             minecraft->sectionDispatcher)
                       : 0;
    float stream = minecraft->worldRenderer != NULL
                       ? LIBMATTI_MC_WorldRenderer_GetStreamProgress(minecraft->worldRenderer)
                       : 1.0f;
    float meshes = sections > 0 ? (float) (sections - dirty) / (float) sections : 1.0f;
    if (meshes < 0.0f)
        meshes = 0.0f;
    float progress = 0.6f * stream + 0.4f * meshes;
    if (progress > 1.0f)
        progress = 1.0f;

    // Java: translate("multiplayer.downloadingTerrain"), centred at
    // yCenter - radius * 2 - 9 * 3.
    const char *title = "Downloading terrain";
    int text_width = LIBMATTI_UI_TextWidth(title, gui);
    int text_y = gui_height / 2 - radius * 2 - 27;
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, title, (width - text_width) / 2,
                                 text_y * gui, 0xFFFFFFFFu, gui, 0);

    // Java: drawProgressBar(xCenter - 100, textTop + 12, 200, 2) - black
    // background, 0xFF00FF00 fill.
    int bar_x = gui_width / 2 - 100;
    int bar_y = text_y + 12;
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, bar_x * gui, bar_y * gui, 200 * gui,
                                 2 * gui, 0xFF000000u);
    int filled = (int) lroundf(progress * 200.0f);
    if (filled > 0)
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, bar_x * gui, bar_y * gui,
                                     filled * gui, 2 * gui, 0xFF00FF00u);
}

// Java: LoadingOverlay.render - the 1.21 world loading screen is the
// Mojang Studios logo on the brand-red background with the white progress bar
// at 83.25% of the GUI height. The old dirt/chunk-grid screen was the pre-1.20
// level loading screen and is not used in 1.21.11.
static LIBMATTI_UI_Texture *loading_logo_texture;
static int loading_logo_loaded;

static uint32_t loading_blend(uint32_t destination, uint32_t source)
{
    unsigned int alpha = source >> 24;
    if (alpha == 0)
        return destination;
    if (alpha == 255)
        return source;
    unsigned int inverse = 255u - alpha;
    unsigned int red = (((source >> 16) & 0xFFu) * alpha + ((destination >> 16) & 0xFFu) * inverse) / 255u;
    unsigned int green = (((source >> 8) & 0xFFu) * alpha + ((destination >> 8) & 0xFFu) * inverse) / 255u;
    unsigned int blue = ((source & 0xFFu) * alpha + (destination & 0xFFu) * inverse) / 255u;
    return 0xFF000000u | red << 16 | green << 8 | blue;
}

static void loading_blit_half(const LIBMATTI_UI_Texture *texture, uint32_t *pixels, int width,
                              int height, int dstX, int dstY, int dstWidth, int dstHeight,
                              int sourceY, int sourceHeight)
{
    if (texture == NULL || texture->pixels == NULL || dstWidth <= 0 || dstHeight <= 0
        || sourceHeight <= 0)
        return;
    for (int y = 0; y < dstHeight; y++)
    {
        int py = dstY + y;
        if (py < 0 || py >= height)
            continue;
        int sy = sourceY + y * sourceHeight / dstHeight;
        if (sy < 0 || sy >= texture->height)
            continue;
        for (int x = 0; x < dstWidth; x++)
        {
            int px = dstX + x;
            if (px < 0 || px >= width)
                continue;
            int sx = x * texture->width / dstWidth;
            uint32_t source = texture->pixels[sy * texture->width + sx];
            uint32_t *destination = &pixels[py * width + px];
            *destination = loading_blend(*destination, source);
        }
    }
}

static void vulkan_ui_loading_vanilla(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels,
                                      int width, int height)
{
    int gui = loading_gui_scale(width, height);
    int gui_width = width / gui;
    int gui_height = height / gui;

    // Java: LOGO_BACKGROUND_COLOR = ARGB(255, 239, 50, 61).
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, 0, 0, width, height, 0xFFEF323Du);

    if (!loading_logo_loaded)
    {
        loading_logo_loaded = 1;
        loading_logo_texture = LIBMATTI_UI_Texture_Load("gui/title/mojangstudios.png");
    }

    double logoHeight = fmin((double) gui_width * 0.75, (double) gui_height) * 0.25;
    int logo_height = (int) logoHeight;
    int half_width = (int) (logoHeight * 2.0);
    int logo_x = gui_width / 2 - half_width;
    int logo_y = gui_height / 2 - logo_height / 2;

    if (loading_logo_texture != NULL && loading_logo_texture->pixels != NULL)
    {
        // The logo file is folded: the left wordmark half is the top half of
        // the texture, the right half is the bottom half (Java's two blits
        // with v=0 and v=60 against the 120x120 sprite).
        loading_blit_half(loading_logo_texture, pixels, width, height, logo_x * gui,
                          logo_y * gui, half_width * gui, logo_height * gui, 0,
                          loading_logo_texture->height / 2);
        loading_blit_half(loading_logo_texture, pixels, width, height,
                          (logo_x + half_width) * gui, logo_y * gui, half_width * gui,
                          logo_height * gui, loading_logo_texture->height / 2,
                          loading_logo_texture->height / 2);
    }

    int dirty = minecraft->sectionDispatcher != NULL
                    ? LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
                          minecraft->sectionDispatcher)
                    : 0;
    int sections = minecraft->sectionDispatcher != NULL
                       ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(
                             minecraft->sectionDispatcher)
                       : 0;
    float stream = minecraft->worldRenderer != NULL
                       ? LIBMATTI_MC_WorldRenderer_GetStreamProgress(minecraft->worldRenderer)
                       : 1.0f;
    float meshes = sections > 0 ? (float) (sections - dirty) / (float) sections : 1.0f;
    if (meshes < 0.0f)
        meshes = 0.0f;
    float progress = 0.6f * stream + 0.4f * meshes;
    if (progress > 1.0f)
        progress = 1.0f;
    minecraft->loadingProgress =
        minecraft->loadingProgress * 0.95f + progress * 0.050000012f;
    if (minecraft->loadingProgress < 0.0f)
        minecraft->loadingProgress = 0.0f;
    if (minecraft->loadingProgress > 1.0f)
        minecraft->loadingProgress = 1.0f;

    // Java: barY = guiHeight * 0.8325, x0/x1 = centre -/+ logoWidthHalf.
    // LoadingOverlay.drawProgressBar: the white fill starts at x0+2 and ends at
    // x0 + ceil((x1-x0-2)*progress); the 1 px border sits inside x0..x1/y0..y1.
    int bar_y = (int) ((double) gui_height * 0.8325);
    int x0 = gui_width / 2 - half_width;
    int x1 = gui_width / 2 + half_width;
    int y0 = bar_y - 5;
    int y1 = bar_y + 5;
    int progress_width = (int) ceilf((float) (x1 - x0 - 2) * minecraft->loadingProgress);
    int fill_left = x0 + 2;
    int fill_right = x0 + progress_width;
    if (fill_right > fill_left)
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, fill_left * gui, (y0 + 2) * gui,
                                     (fill_right - fill_left) * gui,
                                     ((y1 - 2) - (y0 + 2)) * gui, 0xFFFFFFFFu);
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, (x0 + 1) * gui, y0 * gui,
                                 ((x1 - 1) - (x0 + 1)) * gui, gui, 0xFFFFFFFFu);
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, (x0 + 1) * gui, (y1 - 1) * gui,
                                 ((x1 - 1) - (x0 + 1)) * gui, gui, 0xFFFFFFFFu);
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x0 * gui, y0 * gui, gui,
                                 (y1 - y0) * gui, 0xFFFFFFFFu);
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, (x1 - 1) * gui, y0 * gui, gui,
                                 (y1 - y0) * gui, 0xFFFFFFFFu);
}

// The in-world loading screen the user enters from "Play Selected World".
// It is the old chunk-display builder, not the Mojang Studios startup overlay:
// a map of the streaming chunk window, "Building terrain" and a progress bar.
static void vulkan_ui_world_loading(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                                    int height)
{
    int gui = loading_gui_scale(width, height);
    int gui_width = width / gui;
    int gui_height = height / gui;

    // Vanilla's world-loading screen tiled the dirt background at 32 GUI px.
    loading_fill_dirt(pixels, width, height, gui);

    int dirty_sections = minecraft->sectionDispatcher != NULL
                             ? LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(minecraft->sectionDispatcher)
                             : 0;
    int sections = minecraft->sectionDispatcher != NULL
                       ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(minecraft->sectionDispatcher)
                       : 0;
    float stream = minecraft->worldRenderer != NULL
                       ? LIBMATTI_MC_WorldRenderer_GetStreamProgress(minecraft->worldRenderer)
                       : 1.0f;
    float meshes = sections > 0 ? (float) (sections - dirty_sections) / (float) sections : 1.0f;
    if (meshes < 0.0f) meshes = 0.0f;
    float progress = 0.62f * stream + 0.38f * meshes;
    if (progress > 1.0f) progress = 1.0f;

    int radius = minecraft->worldRenderer != NULL
                     ? LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer)
                     : 0;
    // Vanilla's LevelLoadingScreen draws a 2 px map of the chunk window, a
    // 200x2 progress bar and the title at normal GUI scale. It does not draw
    // a chunk counter or a percentage.
    int cell = 2;
    int gap = 1;
    int step = cell + gap;
    int span = (radius * 2 + 1) * step - gap;
    int origin_x = (gui_width - span) / 2;
    int grid_top = (gui_height - span) / 2;

    for (int dz = -radius; dz <= radius; dz++)
    {
        for (int dx = -radius; dx <= radius; dx++)
        {
            int chunk_x = minecraft->worldRenderer != NULL
                              ? minecraft->worldRenderer->centerChunkX + dx
                              : dx;
            int chunk_z = minecraft->worldRenderer != NULL
                              ? minecraft->worldRenderer->centerChunkZ + dz
                              : dz;
            int loaded = minecraft->level != NULL
                             && LIBMATTI_MC_Level_HasChunk((LIBMATTI_MC_Level *) minecraft->level,
                                                           chunk_x, chunk_z);
            int x = origin_x + (dx + radius) * step;
            int y = grid_top + (dz + radius) * step;
            uint32_t fill = loaded ? 0xFF7FB238u : 0xFF3B2A1Cu;
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui, cell * gui,
                                         cell * gui, fill);
            if (dx == 0 && dz == 0)
                LIBMATTI_UI_FillRectToBuffer(pixels, width, height, (x + 1) * gui,
                                             (y + 1) * gui, gui, gui, 0xFFFFFFFFu);
        }
    }

    // Vanilla centers the map on the screen, puts the title 76 GUI px above
    // the center and the 200x2 progress bar 50 GUI px below it.
    const char *title = "Building terrain";
    int title_width = LIBMATTI_UI_TextWidth(title, gui);
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, title, (width - title_width) / 2,
                                 (gui_height / 2 - 76) * gui, 0xFFFFFFFFu, gui, 1);

    int bar_width = 200;
    int bar_x = (gui_width - bar_width) / 2;
    int bar_y = gui_height / 2 + 50;
    LIBMATTI_UI_FillRectToBuffer(pixels, width, height, bar_x * gui, bar_y * gui,
                                 bar_width * gui, 2 * gui, 0xFF1A120Bu);
    int filled = (int) lroundf((float) bar_width * progress);
    if (filled > 0)
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, bar_x * gui, bar_y * gui,
                                     filled * gui, 2 * gui, 0xFF7BC24Du);
}

static void vulkan_ui_title(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                            int height)
{
    char text[128];
    snprintf(text, sizeof(text), "Matticraft %s", minecraft->launchVersion);
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, text, 12, 12, 0x40000000u, 1, 0);
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, text, 10, 10, 0xFFFFFFFFu, 1, 0);
}

static void vulkan_ui_debug(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                            int height)
{
    const int text_scale = 1;

    if (minecraft->debugChart > 0 && !minecraft->debugHelp && minecraft->debugHistoryCount > 0)
    {
        int chartHeight = 110;
        int chartBottom = 34;
        if (chartBottom + chartHeight > height - 4)
            chartHeight = height - chartBottom - 4;
        if (chartHeight >= 20)
        {
            int top = height - chartBottom - chartHeight;
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, 4, top, width - 8, chartHeight,
                                         0xFF08080Du);

            const float *history = minecraft->debugChart == 1 ? minecraft->debugFrameHistory
                                   : minecraft->debugChart == 2
                                       ? minecraft->debugTickHistory
                                       : minecraft->debugMemoryHistory;
            float maximum = 50.0f;
            if (minecraft->debugChart == 3)
            {
                maximum = 1.0f;
                for (int i = 0; i < minecraft->debugHistoryCount; i++)
                    if (history[i] > maximum)
                        maximum = history[i];
                maximum *= 1.2f;
            }

            int bars = minecraft->debugHistoryCount;
            int maxBars = width - 16;
            if (bars > maxBars)
                bars = maxBars;
            int barWidth = maxBars / DEBUG_HISTORY_SIZE;
            if (barWidth < 1)
                barWidth = 1;
            int start = (minecraft->debugHistoryIndex - bars + DEBUG_HISTORY_SIZE * 2)
                        % DEBUG_HISTORY_SIZE;
            for (int i = 0; i < bars; i++)
            {
                float value = history[(start + i) % DEBUG_HISTORY_SIZE];
                int barHeight = (int) (value / maximum * (float) (chartHeight - 12));
                if (barHeight < 1)
                    barHeight = 1;
                if (barHeight > chartHeight - 12)
                    barHeight = chartHeight - 12;
                float r = 0.35f, g = 0.8f, b = 0.35f;
                if (minecraft->debugChart == 1)
                {
                    if (value > 33.0f)
                        r = 0.9f, g = 0.25f, b = 0.2f;
                    else if (value > 16.7f)
                        r = 0.9f, g = 0.75f, b = 0.2f;
                }
                else if (minecraft->debugChart == 3)
                    r = 0.35f, g = 0.55f, b = 0.95f;
                int barTop = height - (chartBottom + 4) - barHeight;
                LIBMATTI_UI_FillRectToBuffer(pixels, width, height, 8 + i * barWidth, barTop,
                                             barWidth > 1 ? barWidth - 1 : 1, barHeight,
                                             ui_argb(r, g, b));
            }
        }
    }

    if (minecraft->debugHelp)
    {
        static const char *help =
            "F3 debug shortcuts\n"
            "\n"
            "F3          toggle this screen\n"
            "F3+A        reload chunk meshes\n"
            "F3+B        entity hitboxes\n"
            "F3+C        copy location (/tp)\n"
            "F3+D        clear chat\n"
            "F3+F        cycle render distance\n"
            "F3+G        chunk borders\n"
            "F3+H        advanced tooltips\n"
            "F3+I        copy targeted block\n"
            "F3+L        write debug report\n"
            "F3+N        creative / spectator\n"
            "F3+P        pause on lost focus\n"
            "F3+Q        this help\n"
            "F3+S        reload sound system\n"
            "F3+T        reload resources\n"
            "F3+1/2/3    frame/tick/memory chart";

        int textWidth = ui_multiline_width(help, text_scale);
        int lineHeight = LIBMATTI_UI_TextHeight(text_scale);
        int lines = 1;
        for (const char *p = help; *p != '\0'; p++)
            if (*p == '\n')
                lines++;
        int x = (width - textWidth) / 2;
        int y = (height - lines * lineHeight) / 2;
        if (x < 12)
            x = 12;
        if (y < 12)
            y = 12;
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x - 14, y - 14, textWidth + 28,
                                     lines * lineHeight + 28, 0xE008080Cu);
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, help, x, y, 0xFFFFFFFFu, text_scale,
                                     1);
    }
    else
    {
        char left[4096];
        char right[2048];
        build_debug_texts(minecraft, left, sizeof(left), right, sizeof(right));
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, left, 4, 4, 0xFFFFFFFFu, text_scale,
                                     1);
        int rightWidth = ui_multiline_width(right, text_scale);
        int rightX = width - rightWidth - 4;
        if (rightX < 4)
            rightX = 4;
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, right, rightX, 4, 0xFFFFFFFFu,
                                     text_scale, 1);
    }

    double now = LIBMATTI_GLFW_glfwGetTime();
    if (now < minecraft->debugStatusUntil && minecraft->debugStatus[0] != '\0')
    {
        int y = height - 24;
        if (minecraft->debugChart > 0)
            y -= 112;
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, minecraft->debugStatus, 4, y,
                                     0xFFFFE080u, text_scale, 1);
    }

    if (minecraft->debugFocusPaused)
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height,
                                     "Game paused (window lost focus)", 4, height / 2,
                                     0xFFFF7070u, text_scale, 1);
}

// ---------------------------------------------------------------------------
// HUD: the vanilla hotbar (182x22 sprite), its 24x23 selection sprite, the
// 16x16 item icons and the 29x24 offhand slot to the left of the bar.
// ---------------------------------------------------------------------------
static LIBMATTI_UI_Texture *hud_hotbar_texture;
static LIBMATTI_UI_Texture *hud_selection_texture;
static LIBMATTI_UI_Texture *hud_offhand_texture;
static LIBMATTI_UI_Texture *hud_stone_texture;
static int hud_textures_loaded;
static uint32_t hud_stone_pixels[16 * 16];
static int hud_stone_built;

static void hud_load_textures(void)
{
    if (hud_textures_loaded)
        return;
    hud_textures_loaded = 1;
    hud_hotbar_texture = LIBMATTI_UI_Texture_Load("gui/sprites/hud/hotbar.png");
    hud_selection_texture = LIBMATTI_UI_Texture_Load("gui/sprites/hud/hotbar_selection.png");
    hud_offhand_texture = LIBMATTI_UI_Texture_Load("gui/sprites/hud/hotbar_offhand_left.png");
    hud_stone_texture = LIBMATTI_UI_Texture_Load("block/stone.png");
}

static uint32_t hud_blend(uint32_t dst, uint32_t src)
{
    unsigned int sa = src >> 24;
    if (sa == 0)
        return dst;
    if (sa == 255)
        return src;
    unsigned int da = dst >> 24;
    unsigned int inverse = 255 - sa;
    unsigned int out_a = sa + da * inverse / 255;
    if (out_a == 0)
        return 0;
    unsigned int r = (((src >> 16) & 255u) * sa * 255u + ((dst >> 16) & 255u) * da * inverse)
                     / (out_a * 255u);
    unsigned int g = (((src >> 8) & 255u) * sa * 255u + ((dst >> 8) & 255u) * da * inverse)
                     / (out_a * 255u);
    unsigned int b = ((src & 255u) * sa * 255u + (dst & 255u) * da * inverse) / (out_a * 255u);
    return out_a << 24 | r << 16 | g << 8 | b;
}

static void hud_blit(const uint32_t *source, int source_width, int source_height, uint32_t *dest,
                     int dest_width, int dest_height, int x, int y, int width, int height,
                     int scale)
{
    if (source == NULL || scale <= 0)
        return;
    int left = x * scale, top = y * scale;
    int pixel_width = width * scale, pixel_height = height * scale;
    for (int py = 0; py < pixel_height; py++)
    {
        int dy = top + py;
        if (dy < 0 || dy >= dest_height)
            continue;
        int sy = py * source_height / pixel_height;
        if (sy >= source_height) sy = source_height - 1;
        for (int px = 0; px < pixel_width; px++)
        {
            int dx = left + px;
            if (dx < 0 || dx >= dest_width)
                continue;
            int sx = px * source_width / pixel_width;
            if (sx >= source_width) sx = source_width - 1;
            uint32_t pixel = source[(size_t) sy * (size_t) source_width + (size_t) sx];
            if ((pixel >> 24) == 0)
                continue;
            dest[(size_t) dy * (size_t) dest_width + (size_t) dx]
                = hud_blend(dest[(size_t) dy * (size_t) dest_width + (size_t) dx], pixel);
        }
    }
}

static int hud_barycentric(float px, float py, float ax, float ay, float bx, float by, float cx,
                           float cy, float *u, float *v)
{
    float divisor = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
    if (fabsf(divisor) < 1.0e-6f)
        return 0;
    float l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / divisor;
    float l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / divisor;
    float l3 = 1.0f - l1 - l2;
    if (l1 < -0.001f || l2 < -0.001f || l3 < -0.001f)
        return 0;
    *u = l2;
    *v = l3;
    return 1;
}

// One triangle of the isometric block icon. A=(0,0), B=(1,0), C=(1,1) in the
// face's texture space, so the stone sprite lands on the cube faces.
static void hud_stone_triangle(float ax, float ay, float bx, float by, float cx, float cy,
                               int shade)
{
    const uint32_t *texture = hud_stone_texture != NULL ? hud_stone_texture->pixels : NULL;
    for (int py = 0; py < 16; py++)
    {
        for (int px = 0; px < 16; px++)
        {
            float u, v;
            if (!hud_barycentric(px + 0.5f, py + 0.5f, ax, ay, bx, by, cx, cy, &u, &v))
                continue;
            int tx = (int) (u * 16.0f);
            int ty = (int) (v * 16.0f);
            if (tx < 0) tx = 0;
            if (tx > 15) tx = 15;
            if (ty < 0) ty = 0;
            if (ty > 15) ty = 15;
            uint32_t pixel = texture != NULL ? texture[ty * 16 + tx] : 0xFF7F7F7Fu;
            unsigned int r = ((pixel >> 16) & 255u) * (unsigned int) shade / 255u;
            unsigned int g = ((pixel >> 8) & 255u) * (unsigned int) shade / 255u;
            unsigned int b = (pixel & 255u) * (unsigned int) shade / 255u;
            hud_stone_pixels[py * 16 + px] = 0xFF000000u | r << 16 | g << 8 | b;
        }
    }
}

static void hud_build_stone_icon(void)
{
    if (hud_stone_built)
        return;
    hud_stone_built = 1;
    memset(hud_stone_pixels, 0, sizeof(hud_stone_pixels));
    hud_stone_triangle(8.0f, 0.5f, 15.5f, 4.5f, 8.0f, 8.5f, 255);
    hud_stone_triangle(8.0f, 0.5f, 8.0f, 8.5f, 0.5f, 4.5f, 255);
    hud_stone_triangle(0.5f, 4.5f, 8.0f, 8.5f, 8.0f, 15.5f, 200);
    hud_stone_triangle(0.5f, 4.5f, 8.0f, 15.5f, 0.5f, 11.5f, 200);
    hud_stone_triangle(8.0f, 8.5f, 15.5f, 4.5f, 15.5f, 11.5f, 145);
    hud_stone_triangle(8.0f, 8.5f, 15.5f, 11.5f, 8.0f, 15.5f, 145);
}

static void hud_draw_stone(uint32_t *pixels, int width, int height, int x, int y, int scale)
{
    hud_build_stone_icon();
    hud_blit(hud_stone_pixels, 16, 16, pixels, width, height, x, y, 16, 16, scale);
}

static void hud_draw_item(const LIBMATTI_MC_Item *item, uint32_t *pixels, int width, int height,
                          int x, int y, int scale)
{
    const uint32_t *icon = LIBMATTI_UI_BlockIcon_ForItem(item);
    if (icon != NULL)
        hud_blit(icon, 16, 16, pixels, width, height, x, y, 16, 16, scale);
}

// Java: CreativeModeInventoryScreen - panel 195x136, 9x5 item grid, the tab
// strip above it and the hotbar row at the bottom.
static const int CREATIVE_MAX_TABS = LIBMATTI_MC_CreativeModeTabs_COUNT;

static void creative_rects(int gui, int width, int height, int *px, int *py, int *gw)
{
    if (gui < 1) gui = 1;
    *gw = width / gui;
    int gh = height / gui;
    *px = (*gw - 195) / 2;
    *py = (gh - 136) / 2;
}

static uint32_t creative_blend_pixel(uint32_t dst, uint32_t src);

static int creative_gui_scale(int width, int height)
{
    int gui = loading_gui_scale(width, height);
    // The panel plus its tab strip needs 160 GUI pixels of height; vanilla's
    // auto scale can pick a scale that clips the tabs on a short window.
    while (gui > 1 && (height / gui < 168 || width / gui < 203))
        gui--;
    return gui;
}

static void creative_blit_region(uint32_t *pixels, int frameWidth, int frameHeight,
                                 const LIBMATTI_UI_Texture *texture, int srcX, int srcY,
                                 int srcWidth, int srcHeight, int dstX, int dstY, int dstWidth,
                                 int dstHeight)
{
    if (pixels == NULL || texture == NULL || texture->pixels == NULL || srcWidth <= 0
        || srcHeight <= 0 || dstWidth <= 0 || dstHeight <= 0)
        return;
    for (int y = 0; y < dstHeight; y++)
    {
        int py = dstY + y;
        if (py < 0 || py >= frameHeight) continue;
        int ty = srcY + y * srcHeight / dstHeight;
        for (int x = 0; x < dstWidth; x++)
        {
            int px = dstX + x;
            if (px < 0 || px >= frameWidth) continue;
            int tx = srcX + x * srcWidth / dstWidth;
            uint32_t src = texture->pixels[ty * texture->width + tx];
            if ((src >> 24) == 0) continue;
            uint32_t *dst = &pixels[py * frameWidth + px];
            *dst = (src >> 24) == 255 ? src : creative_blend_pixel(*dst, src);
        }
    }
}

static void creative_tab_rect(int tab, int gui, int width, int height, int *x, int *y)
{
    int px, py, gw;
    creative_rects(gui, width, height, &px, &py, &gw);
    // One row of 11 compact tabs above the panel so nothing runs off-screen.
    *x = px + (195 - CREATIVE_MAX_TABS * 17) / 2 + tab * 17;
    *y = py - 24;
}

static void creative_ensure_assets(void)
{
    static int loaded;
    if (loaded)
        return;
    loaded = 1;
    LIBMATTI_UI_Texture_Load("gui/container/creative_inventory/tab_items.png");
    for (int i = 1; i <= 7; i++)
    {
        char name[128];
        snprintf(name, sizeof(name), "gui/sprites/container/creative_inventory/tab_top_selected_%d.png", i);
        LIBMATTI_UI_Texture_Load(name);
        snprintf(name, sizeof(name), "gui/sprites/container/creative_inventory/tab_top_unselected_%d.png", i);
        LIBMATTI_UI_Texture_Load(name);
    }
}

static uint32_t creative_blend_pixel(uint32_t dst, uint32_t src)
{
    return hud_blend(dst, src);
}

static void creative_draw_tabs(uint32_t *pixels, int width, int height, int gui, int selected)
{
    for (int i = 0; i < CREATIVE_MAX_TABS; i++)
    {
        int x, y;
        creative_tab_rect(i, gui, width, height, &x, &y);
        char name[160];
        snprintf(name, sizeof(name),
                 "gui/sprites/container/creative_inventory/tab_top_%s_%d.png",
                 i == selected ? "selected" : "unselected", i % 7 + 1);
        LIBMATTI_UI_Texture *tab = LIBMATTI_UI_Texture_Load(name);
        if (tab != NULL && tab->pixels != NULL)
            creative_blit_region(pixels, width, height, tab, 0, 0, tab->width, tab->height,
                                 x * gui, y * gui, 17 * gui, 24 * gui);
        else
        {
            uint32_t fill = i == selected ? 0xFFE0E0E0u : 0xFF9A9A9Au;
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui, 17 * gui,
                                         24 * gui, fill);
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, (y + 23) * gui,
                                         17 * gui, gui, 0xFF5A5A5Au);
        }
        LIBMATTI_MC_CreativeModeTab *ct = LIBMATTI_MC_CreativeModeTabs_Get(i);
        if (ct != NULL && ct->itemCount > 0)
            hud_draw_item(ct->items[0], pixels, width, height, x + 1, y + 4, gui);
    }
}

static void creative_item_name(const LIBMATTI_MC_Item *item, char *out, size_t size)
{
    const char *id = LIBMATTI_MC_VanillaItems_IdOf((LIBMATTI_MC_Item *) item);
    if (id == NULL) { out[0] = '\0'; return; }
    const char *colon = strrchr(id, ':');
    const char *path = colon != NULL ? colon + 1 : id;
    size_t n = 0;
    int upper = 1;
    for (const char *p = path; *p != '\0' && n + 1 < size; p++)
    {
        char c = *p == '_' ? ' ' : *p;
        if (upper && c >= 'a' && c <= 'z') c -= 'a' - 'A';
        upper = c == ' ';
        out[n++] = c;
    }
    out[n] = '\0';
}

static void hud_draw_creative(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                              int height)
{
    creative_ensure_assets();
    int gui = creative_gui_scale(width, height);
    int px, py, gw;
    creative_rects(gui, width, height, &px, &py, &gw);
    LIBMATTI_UI_Texture *panel =
        LIBMATTI_UI_Texture_Load("gui/container/creative_inventory/tab_items.png");
    if (panel == NULL || panel->pixels == NULL)
        panel = LIBMATTI_UI_Texture_Load(
            "gui/sprites/container/creative_inventory/tab_items.png");
    if (panel != NULL && panel->pixels != NULL)
        creative_blit_region(pixels, width, height, panel, 0, 0,
                             panel->width < 195 ? panel->width : 195,
                             panel->height < 136 ? panel->height : 136, px * gui, py * gui,
                             195 * gui, 136 * gui);
    else
    {
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, px * gui, py * gui, 195 * gui,
                                     136 * gui, 0xF0C6C6C6u);
        for (int slot = 0; slot < 45; slot++)
        {
            int sx = px + 9 + (slot % 9) * 18;
            int sy = py + 18 + (slot / 9) * 18;
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, sx * gui, sy * gui, 16 * gui,
                                         16 * gui, 0xFF8B8B8Bu);
        }
    }

    creative_draw_tabs(pixels, width, height, gui, minecraft->creativeTab);

    LIBMATTI_MC_CreativeModeTab *tab = LIBMATTI_MC_CreativeModeTabs_Get(minecraft->creativeTab);
    if (tab == NULL)
        return;
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, tab->label, (px + 8) * gui, (py + 6) * gui,
                                 0xFF404040u, gui, 0);

    int max_rows = (int) ((tab->itemCount + 8) / 9) - 5;
    if (max_rows < 0) max_rows = 0;
    if (minecraft->creativeScroll > max_rows) minecraft->creativeScroll = max_rows;
    if (minecraft->creativeScroll < 0) minecraft->creativeScroll = 0;
    int first = minecraft->creativeScroll * 9;
    for (int slot = 0; slot < 45; slot++)
    {
        int index = first + slot;
        if (index >= (int) tab->itemCount) break;
        int x = px + 9 + (slot % 9) * 18;
        int y = py + 18 + (slot / 9) * 18;
        if (minecraft->hotbarItems[minecraft->hotbarSelected] == tab->items[index])
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui, 16 * gui, 16 * gui,
                                         0x60FFFFFFu);
        hud_draw_item(tab->items[index], pixels, width, height, x, y, gui);
    }

    // Java: the creative hotbar row under the grid.
    for (int slot = 0; slot < 9; slot++)
    {
        int x = px + 9 + slot * 18;
        int y = py + 112;
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui, 16 * gui, 16 * gui,
                                     0x50000000u);
        if (minecraft->hotbarItems[slot] != NULL)
            hud_draw_item(minecraft->hotbarItems[slot], pixels, width, height, x, y, gui);
        if (slot == minecraft->hotbarSelected)
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui, 16 * gui, 16 * gui,
                                         0x50FFFFFFu);
    }

    // Hover tooltip (vanilla's item name label).
    double mx = 0.0, my = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &mx, &my);
    int gx = (int) mx / gui, gy = (int) my / gui;
    int hover = -1;
    for (int slot = 0; slot < 45; slot++)
    {
        int index = first + slot;
        if (index >= (int) tab->itemCount) break;
        int x = px + 9 + (slot % 9) * 18;
        int y = py + 18 + (slot / 9) * 18;
        if (gx >= x && gx < x + 16 && gy >= y && gy < y + 16) hover = index;
    }
    if (hover >= 0)
    {
        char name[128];
        creative_item_name(tab->items[hover], name, sizeof(name));
        int tw = LIBMATTI_UI_TextWidth(name, gui);
        int tx = (gx + 8) * gui, ty = (gy - 10) * gui;
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, tx - 3, ty - 3, tw + 6, gui * 12 + 6,
                                     0xF0100010u);
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, name, tx, ty, 0xFFFFFFFFu, gui, 0);
    }
}

// Java: E opens/closes the creative inventory, Escape closes it, the wheel
// scrolls the tab and a click moves the stack into the selected hotbar slot.
static void creative_update_input(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->chatOpen)
    {
        minecraft->creativeKeyHeld =
            LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_E)
            == LIBMATTI_GLFW_PRESS;
        return;
    }
    int e = LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_E) == LIBMATTI_GLFW_PRESS;
    if (e && !minecraft->creativeKeyHeld && minecraft->worldLoadingTicks == 0)
    {
        minecraft->creativeOpen = !minecraft->creativeOpen;
        minecraft->creativeScroll = 0;
        double cx = 0.0, cy = 0.0;
        LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
        minecraft->lastCursorX = cx;
        minecraft->lastCursorY = cy;
        minecraft->mouseLookEnabled = 0;
        LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                       minecraft->creativeOpen ? LIBMATTI_GLFW_CURSOR_NORMAL
                                                               : LIBMATTI_GLFW_CURSOR_DISABLED);
    }
    minecraft->creativeKeyHeld = e;
    if (!minecraft->creativeOpen)
        return;

    int escape = LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_ESCAPE)
                 == LIBMATTI_GLFW_PRESS;
    static int escape_held;
    if (escape && !escape_held)
    {
        minecraft->creativeOpen = 0;
        minecraft->creativeSuppressEscape = 1;
        LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                       LIBMATTI_GLFW_CURSOR_DISABLED);
    }
    escape_held = escape;
    if (!minecraft->creativeOpen)
        return;

    int fw = 0, fh = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &fw, &fh);
    int gui = creative_gui_scale(fw, fh);
    int px, py, gw;
    creative_rects(gui, fw, fh, &px, &py, &gw);
    double mx = 0.0, my = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &mx, &my);
    int gx = (int) mx / gui, gy = (int) my / gui;

    double wheel = LIBMATTI_GLFW_glfwConsumeScroll();
    if ((int) wheel != 0)
    {
        minecraft->creativeScroll -= (int) wheel;
        if (minecraft->creativeScroll < 0) minecraft->creativeScroll = 0;
    }

    int down = LIBMATTI_GLFW_glfwGetMouseButton(minecraft->window, LIBMATTI_GLFW_MOUSE_BUTTON_1)
               == LIBMATTI_GLFW_PRESS;
    int clicked = down && !minecraft->creativeMouseDown;
    minecraft->creativeMouseDown = down;
    if (!clicked)
        return;

    for (int i = 0; i < CREATIVE_MAX_TABS; i++)
    {
        int x, y;
        creative_tab_rect(i, gui, fw, fh, &x, &y);
        if (gx >= x && gx < x + 17 && gy >= y && gy < y + 24)
        {
            minecraft->creativeTab = i;
            minecraft->creativeScroll = 0;
            return;
        }
    }

    LIBMATTI_MC_CreativeModeTab *tab = LIBMATTI_MC_CreativeModeTabs_Get(minecraft->creativeTab);
    if (tab == NULL) return;
    int first = minecraft->creativeScroll * 9;
    for (int slot = 0; slot < 45; slot++)
    {
        int index = first + slot;
        if (index >= (int) tab->itemCount) break;
        int x = px + 9 + (slot % 9) * 18;
        int y = py + 18 + (slot / 9) * 18;
        if (gx >= x && gx < x + 16 && gy >= y && gy < y + 16)
        {
            minecraft->hotbarItems[minecraft->hotbarSelected] = tab->items[index];
            return;
        }
    }
    for (int slot = 0; slot < 9; slot++)
    {
        int x = px + 9 + slot * 18;
        int y = py + 112;
        if (gx >= x && gx < x + 16 && gy >= y && gy < y + 16)
        {
            minecraft->hotbarSelected = slot;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Java: GameMenuScreen (PauseScreen) - Escape opens the in-world game menu.
// The world stays visible but the client stops ticking and the cursor is freed.
// ---------------------------------------------------------------------------
static LIBMATTI_UI_Texture *pause_button_texture;
static LIBMATTI_UI_Texture *pause_button_highlighted_texture;
static int pause_assets_loaded;

static void pause_load_assets(void)
{
    if (pause_assets_loaded)
        return;
    pause_assets_loaded = 1;
    pause_button_texture = LIBMATTI_UI_Texture_Load("gui/sprites/widget/button.png");
    pause_button_highlighted_texture =
        LIBMATTI_UI_Texture_Load("gui/sprites/widget/button_highlighted.png");
}

// Java: PauseScreen.createPauseMenu - a 2-column GridLayout with 4 px cell
// padding, 204 px full-width buttons and 98 px half-width buttons. The
// layout is 212x190 and FrameLayout.alignInRectangle places it at (0.5, 0.25).
// NeoForge appends one full-width Mods button before Save and Quit.
typedef enum PauseAction
{
    PAUSE_ACTION_RESUME = 0,
    PAUSE_ACTION_ADVANCEMENTS,
    PAUSE_ACTION_STATISTICS,
    PAUSE_ACTION_FEEDBACK,
    PAUSE_ACTION_REPORT,
    PAUSE_ACTION_OPTIONS,
    PAUSE_ACTION_LAN,
    PAUSE_ACTION_MODS,
    PAUSE_ACTION_QUIT
} PauseAction;

typedef struct PauseButtonDef
{
    const char *label;
    int x, y, width, height;
    PauseAction action;
} PauseButtonDef;

static const PauseButtonDef PAUSE_BUTTONS[] = {
    {"Back to Game", 4, 50, 204, 20, PAUSE_ACTION_RESUME},
    {"Advancements", 4, 74, 98, 20, PAUSE_ACTION_ADVANCEMENTS},
    {"Statistics", 110, 74, 98, 20, PAUSE_ACTION_STATISTICS},
    {"Send Feedback...", 4, 98, 98, 20, PAUSE_ACTION_FEEDBACK},
    {"Report Bugs", 110, 98, 98, 20, PAUSE_ACTION_REPORT},
    {"Options...", 4, 122, 98, 20, PAUSE_ACTION_OPTIONS},
    {"Open to LAN", 110, 122, 98, 20, PAUSE_ACTION_LAN},
    {"Mods", 4, 146, 204, 20, PAUSE_ACTION_MODS},
    {"Save and Quit to Title", 4, 170, 204, 20, PAUSE_ACTION_QUIT},
};

#define PAUSE_BUTTON_COUNT ((int) (sizeof(PAUSE_BUTTONS) / sizeof(PAUSE_BUTTONS[0])))
#define PAUSE_GRID_WIDTH 212
#define PAUSE_GRID_HEIGHT 190

static void pause_grid_origin(int gui_width, int gui_height, int *origin_x, int *origin_y)
{
    // Java: FrameLayout.alignInDimension uses (int) lerp(align, 0, length - widget).
    *origin_x = (int) ((float) (gui_width - PAUSE_GRID_WIDTH) * 0.5f);
    *origin_y = (int) ((float) (gui_height - PAUSE_GRID_HEIGHT) * 0.25f);
}

static void pause_button_rect(int index, int gui_width, int gui_height, int *x, int *y,
                              int *width, int *height)
{
    int origin_x = 0, origin_y = 0;
    pause_grid_origin(gui_width, gui_height, &origin_x, &origin_y);
    if (index < 0 || index >= PAUSE_BUTTON_COUNT)
    {
        if (x != NULL) *x = 0;
        if (y != NULL) *y = 0;
        if (width != NULL) *width = 0;
        if (height != NULL) *height = 0;
        return;
    }
    const PauseButtonDef *button = &PAUSE_BUTTONS[index];
    if (x != NULL) *x = origin_x + button->x;
    if (y != NULL) *y = origin_y + button->y;
    if (width != NULL) *width = button->width;
    if (height != NULL) *height = button->height;
}

static void pause_resume(LIBMATTI_MC_Minecraft *minecraft)
{
    minecraft->pauseMenu = 0;
    minecraft->mouseLookEnabled = 0;
    double cx = 0.0, cy = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
    minecraft->lastCursorX = cx;
    minecraft->lastCursorY = cy;
    LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                   LIBMATTI_GLFW_CURSOR_DISABLED);
}

static void pause_save_and_quit(LIBMATTI_MC_Minecraft *minecraft)
{
    minecraft->quitToTitle = 1;
    LIBMATTI_MC_Minecraft_Stop(minecraft);
}

static void pause_open(LIBMATTI_MC_Minecraft *minecraft)
{
    minecraft->pauseMenu = 1;
    minecraft->pauseKeyPrev = 1;
    minecraft->pauseMouseDown = 1;
    minecraft->mouseLookEnabled = 0;
    LIBMATTI_GLFW_glfwConsumeScroll();
    LIBMATTI_GLFW_glfwSetInputMode(minecraft->window, LIBMATTI_GLFW_CURSOR,
                                   LIBMATTI_GLFW_CURSOR_NORMAL);
    double cx = 0.0, cy = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &cx, &cy);
    minecraft->lastCursorX = cx;
    minecraft->lastCursorY = cy;
}

static void pause_update_input(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->window == 0)
        return;
    int escape = LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_ESCAPE)
                 == LIBMATTI_GLFW_PRESS;
    int mouse = LIBMATTI_GLFW_glfwGetMouseButton(minecraft->window,
                                                 LIBMATTI_GLFW_MOUSE_BUTTON_1)
                == LIBMATTI_GLFW_PRESS;

    if (!minecraft->pauseMenu)
    {
        if (minecraft->worldLoadingTicks > 0 || minecraft->chatOpen
            || minecraft->creativeOpen || minecraft->debugFocusPaused)
        {
            minecraft->pauseKeyPrev = (unsigned char) escape;
            minecraft->pauseMouseDown = mouse;
            return;
        }
        if (escape && !minecraft->pauseKeyPrev)
            pause_open(minecraft);
        minecraft->pauseKeyPrev = (unsigned char) escape;
        minecraft->pauseMouseDown = mouse;
        return;
    }

    // Java: a pause screen consumes the scroll wheel instead of changing the
    // hotbar slot when the game resumes.
    LIBMATTI_GLFW_glfwConsumeScroll();

    if (escape && !minecraft->pauseKeyPrev)
    {
        pause_resume(minecraft);
        minecraft->pauseKeyPrev = 1;
        return;
    }
    minecraft->pauseKeyPrev = (unsigned char) escape;

    int clicked = mouse && !minecraft->pauseMouseDown;
    minecraft->pauseMouseDown = mouse;
    if (!clicked)
        return;

    int width = 0, height = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &width, &height);
    int gui = loading_gui_scale(width, height);
    int gui_width = width / gui;
    int gui_height = height / gui;
    double mx = 0.0, my = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &mx, &my);
    int gx = (int) mx / gui;
    int gy = (int) my / gui;

    for (int i = 0; i < PAUSE_BUTTON_COUNT; i++)
    {
        int bx, by, bw, bh;
        pause_button_rect(i, gui_width, gui_height, &bx, &by, &bw, &bh);
        if (gx < bx || gx >= bx + bw || gy < by || gy >= by + bh)
            continue;
        switch (PAUSE_BUTTONS[i].action)
        {
            case PAUSE_ACTION_RESUME:
                pause_resume(minecraft);
                break;
            case PAUSE_ACTION_QUIT:
                pause_save_and_quit(minecraft);
                break;
            default:
                // The remaining vanilla screens (advancements, statistics,
                // feedback, options, LAN) are not ported into the in-world
                // menu yet. Keep the vanilla button surface and swallow the
                // click instead of opening the wrong screen.
                break;
        }
        return;
    }
}

static void pause_blit_region(const LIBMATTI_UI_Texture *texture, uint32_t *pixels, int width,
                              int height, int srcX, int srcY, int srcWidth, int srcHeight,
                              int dstX, int dstY, int dstWidth, int dstHeight, int scale)
{
    if (texture == NULL || texture->pixels == NULL || srcWidth <= 0 || srcHeight <= 0
        || dstWidth <= 0 || dstHeight <= 0 || scale <= 0)
        return;
    int left = dstX * scale, top = dstY * scale;
    int pixel_width = dstWidth * scale, pixel_height = dstHeight * scale;
    for (int py = 0; py < pixel_height; py++)
    {
        int dy = top + py;
        if (dy < 0 || dy >= height)
            continue;
        int sy = srcY + py * srcHeight / pixel_height;
        if (sy >= texture->height)
            sy = texture->height - 1;
        for (int px = 0; px < pixel_width; px++)
        {
            int dx = left + px;
            if (dx < 0 || dx >= width)
                continue;
            int sx = srcX + px * srcWidth / pixel_width;
            if (sx >= texture->width)
                sx = texture->width - 1;
            uint32_t source = texture->pixels[(size_t) sy * (size_t) texture->width + (size_t) sx];
            if ((source >> 24) == 0)
                continue;
            uint32_t *destination = &pixels[(size_t) dy * (size_t) width + (size_t) dx];
            *destination = hud_blend(*destination, source);
        }
    }
}

// Java: GuiGraphics.blitSprite with a nine_slice mcmeta: 3 px corners stay
// square, the centre stretches. Buttons are 204 px or 98 px wide, so simply
// stretching the 200x20 sprite would visibly distort the border.
static void pause_draw_nine_slice(const LIBMATTI_UI_Texture *texture, uint32_t *pixels,
                                  int frame_width, int frame_height, int x, int y, int width,
                                  int height, int scale)
{
    if (texture == NULL || texture->pixels == NULL)
        return;
    int border = 3;
    if (texture->width <= border * 2 || texture->height <= border * 2)
    {
        pause_blit_region(texture, pixels, frame_width, frame_height, 0, 0, texture->width,
                          texture->height, x, y, width, height, scale);
        return;
    }
    int corner = border;
    int destination_corner = border;
    int middle_width = width - destination_corner * 2;
    int middle_height = height - destination_corner * 2;
    if (middle_width < 0) middle_width = 0;
    if (middle_height < 0) middle_height = 0;
    int source_middle_width = texture->width - corner * 2;
    int source_middle_height = texture->height - corner * 2;
    for (int row = 0; row < 3; row++)
    {
        int sy = row == 0 ? 0 : (row == 1 ? corner : texture->height - corner);
        int sh = row == 1 ? source_middle_height : corner;
        int dy = row == 0 ? y : (row == 1 ? y + destination_corner : y + height - destination_corner);
        int dh = row == 1 ? middle_height : destination_corner;
        if (dh <= 0) continue;
        for (int column = 0; column < 3; column++)
        {
            int sx = column == 0 ? 0 : (column == 1 ? corner : texture->width - corner);
            int sw = column == 1 ? source_middle_width : corner;
            int dx = column == 0 ? x : (column == 1 ? x + destination_corner : x + width - destination_corner);
            int dw = column == 1 ? middle_width : destination_corner;
            if (dw <= 0) continue;
            pause_blit_region(texture, pixels, frame_width, frame_height, sx, sy, sw, sh, dx, dy,
                              dw, dh, scale);
        }
    }
}

static void hud_draw_pause(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                           int height)
{
    pause_load_assets();
    int gui = loading_gui_scale(width, height);
    int gui_width = width / gui;
    int gui_height = height / gui;

    // Java: Screen.renderTransparentBackground - fillGradient(0, 0, width,
    // height, 0xC0101010, 0xD0101010). The gradient keeps its alpha so the
    // world stays visible underneath instead of turning black.
    unsigned int top_alpha = 0xC0u;
    unsigned int bottom_alpha = 0xD0u;
    for (int row = 0; row < height; row++)
    {
        unsigned int alpha = height > 1
                                 ? top_alpha + (bottom_alpha - top_alpha) * (unsigned int) row
                                                     / (unsigned int) (height - 1)
                                 : top_alpha;
        uint32_t *line = pixels + (size_t) row * (size_t) width;
        for (int column = 0; column < width; column++)
            line[column] = (alpha << 24) | 0x00101010u;
    }

    // Java: PauseScreen.init - StringWidget(title, font) at y = 40, normal
    // 9 px font, horizontally centred.
    const char *title = "Game Menu";
    int title_width = LIBMATTI_UI_TextWidth(title, gui);
    LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, title, (width - title_width) / 2,
                                 40 * gui, 0xFFFFFFFFu, gui, 1);

    double mx = 0.0, my = 0.0;
    LIBMATTI_GLFW_glfwGetCursorPos(minecraft->window, &mx, &my);
    int gx = (int) mx / gui;
    int gy = (int) my / gui;
    for (int i = 0; i < PAUSE_BUTTON_COUNT; i++)
    {
        int x, y, button_width, button_height;
        pause_button_rect(i, gui_width, gui_height, &x, &y, &button_width, &button_height);
        int hovered = gx >= x && gx < x + button_width && gy >= y && gy < y + button_height;
        const LIBMATTI_UI_Texture *texture =
            hovered ? pause_button_highlighted_texture : pause_button_texture;
        if (texture != NULL && texture->pixels != NULL)
            pause_draw_nine_slice(texture, pixels, width, height, x, y, button_width,
                                  button_height, gui);
        else
        {
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui,
                                         button_width * gui, button_height * gui,
                                         hovered ? 0xFF8A8A8Au : 0xFF6E6E6Eu);
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui,
                                         button_width * gui, gui, 0xFFB0B0B0u);
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui,
                                         (y + button_height - 1) * gui, button_width * gui, gui,
                                         0xFF3A3A3Au);
        }
        int text_width = LIBMATTI_UI_TextWidth(PAUSE_BUTTONS[i].label, gui);
        LIBMATTI_UI_DrawTextToBuffer(pixels, width, height, PAUSE_BUTTONS[i].label,
                                     x * gui + (button_width * gui - text_width) / 2,
                                     (y + (button_height - 8) / 2) * gui, 0xFFFFFFFFu, gui, 1);
    }
}

static void hud_draw_hotbar(LIBMATTI_MC_Minecraft *minecraft, uint32_t *pixels, int width,
                            int height)
{
    hud_load_textures();
    hud_build_stone_icon();
    int gui = loading_gui_scale(width, height);
    int gui_width = width / gui;
    int gui_height = height / gui;
    int x = gui_width / 2 - 91;
    int y = gui_height - 22;

    if (hud_hotbar_texture != NULL && hud_hotbar_texture->pixels != NULL)
        hud_blit(hud_hotbar_texture->pixels, hud_hotbar_texture->width, hud_hotbar_texture->height,
                 pixels, width, height, x, y, 182, 22, gui);
    else
    {
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height, x * gui, y * gui, 182 * gui, 22 * gui,
                                     0xC0101010u);
        for (int slot = 0; slot < 9; slot++)
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, (x + 1 + 20 * slot) * gui,
                                         (y + 1) * gui, 20 * gui, 20 * gui, 0x40FFFFFFu);
    }

    if (hud_selection_texture != NULL && hud_selection_texture->pixels != NULL)
        hud_blit(hud_selection_texture->pixels, hud_selection_texture->width,
                 hud_selection_texture->height, pixels, width, height,
                 x - 1 + 20 * minecraft->hotbarSelected, y - 1, 24, 23, gui);
    else
        LIBMATTI_UI_FillRectToBuffer(pixels, width, height,
                                     (x - 1 + 20 * minecraft->hotbarSelected) * gui, (y - 1) * gui,
                                     24 * gui, 23 * gui, 0x80FFFFFFu);

    if (minecraft->offhandItem)
    {
        int offhand_x = x - 29;
        int offhand_y = y - 1;
        if (hud_offhand_texture != NULL && hud_offhand_texture->pixels != NULL)
            hud_blit(hud_offhand_texture->pixels, hud_offhand_texture->width,
                     hud_offhand_texture->height, pixels, width, height, offhand_x, offhand_y, 29,
                     24, gui);
        else
            LIBMATTI_UI_FillRectToBuffer(pixels, width, height, offhand_x * gui, offhand_y * gui,
                                         29 * gui, 24 * gui, 0xC0101010u);
        hud_draw_item(minecraft->offhandItem, pixels, width, height, offhand_x + 6, offhand_y + 4,
                      gui);
    }

    for (int slot = 0; slot < 9; slot++)
    {
        if (minecraft->hotbarItems[slot])
            hud_draw_item(minecraft->hotbarItems[slot], pixels, width, height, x + 3 + 20 * slot,
                          y + 3, gui);
    }
}

// Java: MouseHandler.onScroll selects the slot and key.swapOffhand (F) swaps the
// selected stack with the offhand stack.
static void hotbar_update_input(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->creativeOpen || minecraft->chatOpen)
        return;
    double scroll = LIBMATTI_GLFW_glfwConsumeScroll();
    if (minecraft->worldLoadingTicks > 0 || minecraft->debugFocusPaused)
        return;
    int steps = (int) scroll;
    if (steps != 0)
        minecraft->hotbarSelected = ((minecraft->hotbarSelected - steps) % 9 + 9) % 9;

    int swap_down = LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_F)
                    == LIBMATTI_GLFW_PRESS;
    if (swap_down && !minecraft->hotbarSwapHeld)
    {
        LIBMATTI_MC_Item *item = minecraft->hotbarItems[minecraft->hotbarSelected];
        minecraft->hotbarItems[minecraft->hotbarSelected] = minecraft->offhandItem;
        minecraft->offhandItem = item;
    }
    minecraft->hotbarSwapHeld = swap_down;
}

static void vulkan_ui_frame(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->renderer == NULL)
        return;
    int width = 0, height = 0;
    LIBMATTI_Render_GetSize(minecraft->renderer, &width, &height);
    uint32_t *pixels = LIBMATTI_Render_GetPixelsMutable(minecraft->renderer);
    if (pixels == NULL || width <= 0 || height <= 0)
        return;

    int loading = minecraft->worldLoadingTicks > 0;
    int title = !loading && !minecraft->debugOpen && getenv("MATTI_NO_TITLE") == NULL;

    // The loading screen paints every pixel; every other overlay is a
    // transparent layer with only the hotbar/debug pixels filled in.
    memset(pixels, 0, (size_t) width * (size_t) height * sizeof(uint32_t));
    if (loading)
    {
        vulkan_ui_world_loading(minecraft, pixels, width, height);
        // QA: capture the CPU-composited loading screen itself. Capturing the
        // desktop can crop a 2560x1440 fullscreen window on this test host.
        static int loading_shot_frame;
        const char *loading_shot = getenv("MATTI_LOADING_SCREENSHOT");
        if (loading_shot != NULL && ++loading_shot_frame == 20)
            LIBMATTI_Render_SavePPM(minecraft->renderer, loading_shot);
    }
    else
    {
        if (title)
            vulkan_ui_title(minecraft, pixels, width, height);
        if (minecraft->creativeOpen)
            hud_draw_creative(minecraft, pixels, width, height);
        else if (!minecraft->chatOpen && !minecraft->pauseMenu)
            hud_draw_hotbar(minecraft, pixels, width, height);
        // Chat messages are part of the in-game HUD; the title/version label
        // must not suppress them. Only the pause menu and the dedicated
        // loading screen own the whole frame.
        if (!minecraft->pauseMenu)
            hud_draw_chat(minecraft, pixels, width, height);
        if (minecraft->pauseMenu && !loading)
            hud_draw_pause(minecraft, pixels, width, height);
    }
    if (minecraft->debugOpen)
        vulkan_ui_debug(minecraft, pixels, width, height);

    // QA: save the composited CPU overlay (pause menu, creative inventory or
    // loading screen) instead of trying to read the Vulkan swapchain.
    const char *overlayShot = getenv("MATTI_OVERLAY_SCREENSHOT");
    if (overlayShot != NULL && overlayShot[0] != '\0')
    {
        static int overlayShotFrame;
        int target = 5;
        if (getenv("MATTI_OVERLAY_SCREENSHOT_FRAME") != NULL)
            target = atoi(getenv("MATTI_OVERLAY_SCREENSHOT_FRAME"));
        if (++overlayShotFrame >= target)
        {
            LIBMATTI_Render_SavePPM(minecraft->renderer, overlayShot);
            LIBMATTI_MC_Minecraft_Stop(minecraft);
        }
    }

    static int ui_reported = 0;
    if (!ui_reported)
    {
        ui_reported = 1;
        fprintf(stderr, "[VULKAN] UI overlay active (%dx%d CPU composite)\n", width, height);
    }
    if (!LIBMATTI_Render_WorldSetOverlayImage(minecraft->renderer, pixels, width, height))
        LIBMATTI_Render_WorldClearOverlayImage(minecraft->renderer);
}

static void vulkan_world_frame(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft->renderer == NULL)
        return;
    int width = 0, height = 0;
    LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &width, &height);
    if (width <= 0 || height <= 0)
        return;

    vulkan_upload_atlas(minecraft);
    vulkan_upload_world_mesh(minecraft);

    LIBMATTI_JOML_Matrix4f mvp, projection, view, viewRotOnly;
    vulkan_build_camera_mvp(minecraft, &mvp, &projection, &view, &viewRotOnly);

// Java: the level pass clears to the sky/fog colour (the overworld day curve).
    long dayTime = minecraft->level != NULL
                       ? LIBMATTI_MC_Level_GetDayTime((LIBMATTI_MC_Level *) minecraft->level)
                       : 0;
    // QA hook for sky captures (e.g. MATTI_DAYTIME=6000 for noon).
    if (getenv("MATTI_DAYTIME") != NULL)
        dayTime = atoll(getenv("MATTI_DAYTIME"));
    float dayFraction = (float) (dayTime % 24000L) / 24000.0f;
    float skyR = 0.466f, skyG = 0.709f, skyB = 0.996f;
    if (dayFraction > 13670.0f / 24000.0f && dayFraction < 22330.0f / 24000.0f)
    {
        skyR = 0.028f;
        skyG = 0.028f;
        skyB = 0.088f;
    }

    vulkan_upload_sky(minecraft);
    vulkan_draw_sky(minecraft, &projection, &viewRotOnly, dayTime, dayFraction, skyR, skyG, skyB);
    vulkan_draw_clouds(minecraft, &projection, &view, dayTime, dayFraction);
// Java: RenderSystem.setShaderFog - fade the streamed chunk edge into the sky.
    LIBMATTI_Render_WorldSetFog(minecraft->renderer, (float) minecraft->camera.x,
                                (float) minecraft->camera.y, (float) minecraft->camera.z, skyR,
                                skyG, skyB, 48.0f, 112.0f);
    LIBMATTI_Render_WorldDraw(minecraft->renderer, (const float *) &mvp, skyR, skyG, skyB);

    // Java: BlockEntityRenderDispatcher.renderEntities() - render block entities
    // after terrain, before overlay (clouds, lines, hands, UI)
    if (minecraft->level != NULL && minecraft->blockEntityRenderDispatcher != NULL)
    {
        // Prepare the dispatcher with camera position for view distance culling
        LIBMATTI_MC_BlockEntityRenderDispatcher_Prepare(minecraft->blockEntityRenderDispatcher,
                                                        &minecraft->camera);

        // Create pose stack for block entity transforms
        LIBMATTI_MC_PoseStack *poseStack = LIBMATTI_MC_PoseStack_New();
        // Create camera render state for entity-relative rendering
        LIBMATTI_MC_CameraRenderState cameraRenderState;
        LIBMATTI_MC_CameraRenderState_Init(&cameraRenderState);
        LIBMATTI_MC_CameraRenderState_Extract(&cameraRenderState, &minecraft->camera);

        // Get the Vulkan SubmitNodeCollector and set up frame state
        LIBMATTI_MC_SubmitNodeCollector *collector = minecraft->vulkanSubmitNodeCollector;
        if (collector != NULL)
        {
            // Reset for new frame (frame index 0 for now, could be 0 or 1 for double-buffering)
            LIBMATTI_Render_VulkanSubmitNodeCollector_ResetFrame(collector, 0);

            // Update MVP matrix
            LIBMATTI_Render_VulkanSubmitNodeCollector_SetMVP(collector, (const float *)&mvp);

            // Update camera position
            float cameraPos[3] = {(float)minecraft->camera.x, (float)minecraft->camera.y, (float)minecraft->camera.z};
            LIBMATTI_Render_VulkanSubmitNodeCollector_SetCameraPos(collector, cameraPos);
        }

        // Get crumbling overlay (break progress) - NULL for now
        void *crumblingOverlay = NULL;

        // Iterate all loaded chunks and their block entities
        // Level chunks are stored in level->chunks array (ChunkEntry[])
        LIBMATTI_MC_Level *level = (LIBMATTI_MC_Level *) minecraft->level;
        for (int i = 0; i < level->chunkCount; i++)
        {
            LIBMATTI_MC_LevelChunk *chunk = level->chunks[i].chunk;
            if (chunk == NULL)
                continue;

            // Access the ChunkAccess base to get block entities array
            LIBMATTI_MC_ChunkAccess *chunkAccess = (LIBMATTI_MC_ChunkAccess *) chunk;
            // Iterate block entities in this chunk
            for (int j = 0; j < chunkAccess->blockEntityCount; j++)
            {
                LIBMATTI_MC_ChunkBlockEntityEntry *entry = &chunkAccess->blockEntities[j];
                if (entry == NULL || entry->blockEntity == NULL)
                    continue;

                LIBMATTI_MC_BlockEntity *blockEntity = entry->blockEntity;
                if (LIBMATTI_MC_BlockEntity_IsRemoved(blockEntity))
                    continue;

                // Try to extract render state for this block entity
                LIBMATTI_MC_BlockEntityRenderState *renderState =
                    LIBMATTI_MC_BlockEntityRenderDispatcher_TryExtractRenderState(
                        minecraft->blockEntityRenderDispatcher,
                        blockEntity,
                        minecraft->deltaTracker != NULL
                            ? LIBMATTI_MC_DeltaTracker_GetGameTimeDeltaTicks(minecraft->deltaTracker)
                            : 1.0f,
                        crumblingOverlay);

                if (renderState != NULL)
                {
                    // Submit the block entity for rendering
                    LIBMATTI_MC_BlockEntityRenderDispatcher_Submit(
                        minecraft->blockEntityRenderDispatcher,
                        renderState,
                        poseStack,
                        collector,
                        &cameraRenderState);

                    // Free the render state after submission (dispatcher doesn't own it)
                    const LIBMATTI_MC_BlockEntityRenderer *renderer =
                        LIBMATTI_MC_BlockEntityRenderers_GetRendererForState(renderState);
                    if (renderer && renderer->freeRenderState)
                    {
                        renderer->freeRenderState(renderState);
                    }
                }
            }
        }

        LIBMATTI_MC_PoseStack_Free(poseStack);
    }

    // Java: renderHitOutline + DebugScreenOverlay, then the hand pass (the GL
    // path clears the depth buffer before it) and the 2D overlay last.
    vulkan_draw_world_lines(minecraft, (const float *) &mvp);
    vulkan_draw_hands(minecraft, (const float *) &mvp);
    vulkan_ui_frame(minecraft);
}

// Java: private void runTick(boolean renderLevelInMainMenu) - the loop body.
// Everything the game does inside (screens, packets, sounds) collapses into the
// three statements the loop structure owns: advanceTime, tick, render+swap.
static void runTick(LIBMATTI_MC_Minecraft *minecraft, int runGameTime)
{
// Java: if (this.window.shouldClose()) this.stop();
    if (LIBMATTI_GLFW_glfwWindowShouldClose(minecraft->window))
        LIBMATTI_MC_Minecraft_Stop(minecraft);

    if (!minecraft->running) return;

    int screenshot_due = screenshot_due_for_frame();
// QA: MATTI_SCREENSHOT_AFTER_LOAD postpones the capture until the initial
    // chunk window and its meshes are complete (needed for F3 probes).
    if (minecraft->worldLoadingTicks > 0 && getenv("MATTI_SCREENSHOT_AFTER_LOAD") != NULL)
        screenshot_due = 0;

// Java: DebugScreenOverlay + the F3 key bindings. Keys are sampled every
    // frame so the press edges stay coherent; the combinations themselves are
    // gated on F3 being held inside the handler.
    if (getenv("MATTI_CHUNK_AUDIT") != NULL && !minecraft->chunkAuditDone
        && minecraft->worldLoadingTicks == 0 && minecraft->worldRenderer != NULL
        && minecraft->sectionDispatcher != NULL)
    {
        minecraft->chunkAuditDone = 1;
        LOG("Chunk audit: target chunks=%d, sections=%d, dirty=%d, radius=%d",
            LIBMATTI_MC_WorldRenderer_GetTargetChunkCount(minecraft->worldRenderer),
            LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(minecraft->sectionDispatcher),
            LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(minecraft->sectionDispatcher),
            LIBMATTI_MC_WorldRenderer_GetRadius(minecraft->worldRenderer));
    }

    pause_update_input(minecraft);
    if (!minecraft->pauseMenu)
    {
        const char *chatQaSend = getenv("MATTI_CHAT_SEND");
        if (chatQaSend != NULL && !minecraft->chatQaSent
            && minecraft->worldLoadingTicks == 0)
        {
            minecraft->chatQaSent = 1;
            snprintf(minecraft->chatInput, sizeof(minecraft->chatInput), "%s", chatQaSend);
            chat_send(minecraft);
        }

        chat_update_input(minecraft);
        handle_debug_keys(minecraft);
        creative_update_input(minecraft);
        hotbar_update_input(minecraft);
    }
    debug_frame_sample(minecraft);

// QA: MATTI_F3_REPORT writes the F3+L report once the world is up.
    if (getenv("MATTI_F3_REPORT") != NULL && minecraft->worldLoadingTicks == 0
        && !minecraft->debugReportWritten)
    {
        minecraft->debugReportWritten = 1;
        write_debug_report(minecraft);
    }

// QA: MATTI_F3_ACTION="cF" runs the F3 shortcuts directly once the world is
    // loaded (the key edges themselves can't be synthesised through GLFW).
    const char *debugActions = getenv("MATTI_F3_ACTION");
    if (debugActions != NULL && minecraft->worldLoadingTicks == 0
        && !minecraft->debugActionsRun)
    {
        minecraft->debugActionsRun = 1;
        for (const char *p = debugActions; *p != '\0'; p++)
        {
            int key = (unsigned char) *p;
            if (key >= 'a' && key <= 'z')
                key -= 'a' - 'A';
            debug_shortcut(minecraft, key);
        }
    }

// Java: if (this.options.pauseOnLostFocus && !this.window.isFocused())
    // this.pauseGame(false) - the port keeps rendering but freezes the world.
    int focused =
        LIBMATTI_GLFW_glfwGetWindowAttrib(minecraft->window, LIBMATTI_GLFW_FOCUSED) != 0;
    if (focused)
        minecraft->debugHadFocus = 1;
    minecraft->debugFocusPaused =
        minecraft->debugPauseOnLostFocus && minecraft->debugHadFocus && !focused;

// Java: this.textureManager.tick();
    LIBMATTI_MC_TextureManager_Tick(minecraft->textureManager);

// Java: int k = this.deltaTracker.advanceTime(Util.getMillis(), renderLevelInMainMenu);
    long long nowMs = LIBMATTI_JL_System_CurrentTimeMillis();
    int ticks = LIBMATTI_MC_DeltaTracker_AdvanceTime(
        minecraft->deltaTracker, nowMs,
        runGameTime && !(minecraft->pauseMenu && minecraft->worldLoadingTicks == 0));

// Java: MouseHandler - the mouse-look input runs every frame, before
    // the renderer picks the camera up. The walk/gravity impulses ride the
    // per-tick loop below (apply_walk inside tick), not the frame rate.
    updateMouseLook(minecraft);

// Java: Camera.setup(BlockGetter, Entity, ...) - the camera rides the local
    // player's entity: eye position + rotation (the renderer reads it below)
    if (minecraft->localPlayer != NULL)
    {
        LIBMATTI_MC_Entity *entity = &minecraft->localPlayer->player.base.base;
        float eyeHeight = LIBMATTI_MC_Entity_GetEyeHeight(entity);
        // Java: Player.getEyeHeight(Pose.CROUCHING) - sneaking lowers the
        // first-person view from 1.62 to 1.27 blocks while the feet stay put.
        if (LIBMATTI_MC_Entity_OnGround(entity) && !minecraft->chatOpen
            && !minecraft->pauseMenu
            && LIBMATTI_GLFW_glfwGetKey(minecraft->window, LIBMATTI_GLFW_KEY_LEFT_SHIFT)
                   == LIBMATTI_GLFW_PRESS)
            eyeHeight = 1.27f;
        LIBMATTI_MC_Camera_SetRotation(&minecraft->camera, entity->yRot, entity->xRot);
        LIBMATTI_MC_Camera_SetPosition(&minecraft->camera, entity->x,
                                       entity->y + eyeHeight, entity->z);
    }

// Streaming and section meshing are frame work, not tick work: run them once
    // per frame with a wall-clock budget. A focused-pause keeps the loaded
    // world untouched, matching Java's pauseGame path.
    if (!minecraft->debugFocusPaused
        && !(minecraft->pauseMenu && minecraft->worldLoadingTicks == 0))
        update_world_pipeline(minecraft);

// Java: if (renderLevelInMainMenu) { ... for (l = 0; l < min(10, k); l++) tick(); }
    if (runGameTime && !minecraft->debugFocusPaused
        && !(minecraft->pauseMenu && minecraft->worldLoadingTicks == 0))
    {
        int max = ticks < 10 ? ticks : 10;
        double tickStarted = LIBMATTI_GLFW_glfwGetTime();
        for (int l = 0; l < max; l++)
            tick(minecraft);
        float tickMs = (float) ((LIBMATTI_GLFW_glfwGetTime() - tickStarted) * 1000.0);
        minecraft->debugTickMs = minecraft->debugTickMs <= 0.0f
                                     ? tickMs
                                     : minecraft->debugTickMs * 0.90f + tickMs * 0.10f;
    }

// Java: profilerfiller.push("gameRenderer"); gameRenderer.render(deltaTracker, ...);
    // The renderer is the game port; the skeleton renders the title line through
    // the LoadingScreenRenderer pipeline (renderToScreen): resize the layout FBO
    // to the window framebuffer, render the layout bottom-up into it, blit it
    // (vertically flipped, aspect-fitted) onto the window, then swap.
    if (!minecraft->noRender)
    {
// Vulkan world path: the renderer owns presentation; the GL block below
        // runs only for the OpenGL backend.
        if (minecraft->renderer != NULL)
        {
            vulkan_world_frame(minecraft);
        }
// Java: glfwMakeContextCurrent + the context check like LWJGL requires
        else if (LIBMATTI_GLFW_glfwGetCurrentContext() == minecraft->window)
        {
            int width = 0, height = 0;
            LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &width, &height);
            if (minecraft->framebuffer != NULL)
            {
// Java: LoadingScreenRenderer.renderToScreen
                LIBMATTI_FML_EarlyFramebuffer_Resize(minecraft->framebuffer, width, height);

// Java: renderToFramebuffer - fit the layout rectangle into the
                // FBO while maintaining the 854x480 aspect ratio
                LIBMATTI_FML_EarlyFramebuffer_Activate(minecraft->framebuffer);
                float desiredAspectRatio = 854.0f / 480.0f;
                float actualAspectRatio = (float) width / (float) height;
                if (minecraft->font != NULL && minecraft->fontProgram != 0)
                {
                    int offsetX, offsetY;
                    if (actualAspectRatio > desiredAspectRatio)
                    {
                        float actualWidth = desiredAspectRatio * (float) height;
                        offsetX = (int) ((float) width - actualWidth) / 2;
                        offsetY = 0;
                        LIBMATTI_B3D_GlStateManager_Viewport(offsetX, 0, (int) actualWidth, height);
                    }
                    else
                    {
                        float actualHeight = (float) width / desiredAspectRatio;
                        offsetX = 0;
                        offsetY = (int) ((float) height - actualHeight) / 2;
                        LIBMATTI_B3D_GlStateManager_Viewport(0, offsetY, width, (int) actualHeight);
                    }
                    (void) offsetX;
                    (void) offsetY;

// Java: the world pass clears to the sky fog color (the
                    // theme red stays the 2D layout's background).
                    LIBMATTI_B3D_GlStateManager_ClearColor(0.47f, 0.65f, 1.0f, 1.0f);
                    LIBMATTI_B3D_GlStateManager_Clear(LIBMATTI_GL_GL_COLOR_BUFFER_BIT | LIBMATTI_GL_GL_DEPTH_BUFFER_BIT);
                    shot_after(minecraft, "clear");

// Java: LevelRenderer.renderLevel - the demo level's section
                    // meshes draw behind the loading layout (perspective from a
                    // fixed camera above the platform).
                    if (minecraft->sectionDispatcher != NULL)
                    {
                        static unsigned int terrainProgram = 0;
                        if (terrainProgram == 0)
                            terrainProgram = LIBMATTI_MC_SectionShader_Compile(NULL, NULL, NULL);
                        if (terrainProgram != 0)
                        {
// Java: the render pass resets the raster state every
                            // frame (RenderSystem.layeredGlState).
                            LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
                            LIBMATTI_GL_glColorMask(1, 1, 1, 1);
                            LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_SCISSOR_TEST);
                            LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_STENCIL_TEST);
                            LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_CULL_FACE);
                            LIBMATTI_B3D_GlStateManager_DisableBlend();
                            LIBMATTI_B3D_GlStateManager_DisableColorLogicOp();
                            LIBMATTI_B3D_GlStateManager_DisableScissorTest();
                            LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_POLYGON_OFFSET_FILL);
                            LIBMATTI_B3D_GlStateManager_EnableDepthTest();
                            LIBMATTI_B3D_GlStateManager_DepthFunc(LIBMATTI_GL_GL_LEQUAL);
                            LIBMATTI_B3D_GlStateManager_DepthMask(1);

// Java: the GameRenderer picks up the camera the
                            // player controls - MouseLook wrote yRot/xRot and
                            // WASD walked the eye. The env overrides stay for
                            // the deterministic screenshot/cull sweeps.
                            float camYaw = minecraft->camera.yRot;
                            float camPitch = minecraft->camera.xRot;
                            if (getenv("MATTI_CAM_YAW") != NULL)
                                camYaw = (float) atof(getenv("MATTI_CAM_YAW"));
                            if (getenv("MATTI_CAM_PITCH") != NULL)
                                camPitch = (float) atof(getenv("MATTI_CAM_PITCH"));
                            LIBMATTI_MC_Camera_SetRotation(&minecraft->camera, camYaw, camPitch);

                            LIBMATTI_JOML_Matrix4f proj, view, mvpM;
                            const float aspect = (float) width / (float) height;
                            LIBMATTI_JOML_Matrix4f_SetPerspective(&proj, 1.2217f, aspect, 0.05f, 1000.0f);






                            proj.m11 = -proj.m11;
                            LIBMATTI_MC_GameRenderer_BuildRotationMatrix(&minecraft->camera, &view);




                            LIBMATTI_JOML_Matrix4f_Mul(&proj, &view, &mvpM);

// Java: this.cullingFrustum = new Frustum(proj, view)
                            // with the ROTATION-ONLY modelview - prepare() shifts
                            // the box tests by the camera position instead. The
                            // full view (with the translation) rides the shader.
                            LIBMATTI_JOML_Matrix4f viewRotOnly;
                            memcpy(&viewRotOnly, &view, sizeof(viewRotOnly));
                            viewRotOnly.m30 = 0.0f;
                            viewRotOnly.m31 = 0.0f;
                            viewRotOnly.m32 = 0.0f;
                            LIBMATTI_MC_Frustum_Init(&minecraft->frustum, &proj, &viewRotOnly);
                            LIBMATTI_MC_Frustum_Prepare(&minecraft->frustum,
                                                        minecraft->camera.x, minecraft->camera.y, minecraft->camera.z);

// Java: LevelRenderer.renderLevel's sky pass (the
                            // renderSky section) - the disc, sunrise/sunset,
                            // sun/moon/stars and the dark disc draw through
                            // the SkyRenderer before the sections.
                            long dayTime = minecraft->level != NULL
                                               ? LIBMATTI_MC_Level_GetDayTime((LIBMATTI_MC_Level *) minecraft->level)
                                               : 0;
                            if (getenv("MATTI_DAYTIME") != NULL)
                                dayTime = atoll(getenv("MATTI_DAYTIME"));
                            float timeOfDay = (float) (dayTime % 24000L);
                            float dayFraction = timeOfDay / 24000.0f;
                            if (minecraft->skyRenderer != NULL && getenv("MATTI_NO_SKY") == NULL)
                            {
// Java: ClientLevel - timeOfDay = dayTime % 24000
                                // over the DAY timeline period; the angles follow
                                // the 1.21.11 keys (sun/star 0 -> 360, moon 180 ->
                                // 540 over the day, sunrise color at the edges).
                                // Time 0 is 06:00: the sun starts at the
                                // eastern horizon instead of the zenith.
                                float sunAngle = (dayFraction - 0.25f) * (float) (2.0 * M_PI);
                                float moonAngle = sunAngle + (float) M_PI;
                                float starAngle = sunAngle;
                                LIBMATTI_MC_MoonPhase phase = LIBMATTI_MC_MoonPhase_ByIndex(
                                    (int) (((dayTime % (24000L * LIBMATTI_MC_MoonPhase_COUNT)) / 24000L)));
// Java: the rainBrightness multiplier (1 - rain
                                // level) - no weather yet, so 1.
                                float rainBrightness = 1.0f;
// Java: Timelines.DAY's STAR_BRIGHTNESS keys - 0
                                // by day, 0.5 over the night plateau.
                                float starBrightness = 0.0f;
                                if (dayFraction > 13000.0f / 24000.0f
                                    && dayFraction < 23000.0f / 24000.0f)
                                    starBrightness = 0.5f;

// Java: the sky color (the biome SKY_COLOR through
                                // the DAY timeline's night multiplier; the port
                                // carries the overworld day curve inline).
                                float skyR = 0.466f, skyG = 0.709f, skyB = 0.996f;
                                if (dayFraction > 13670.0f / 24000.0f && dayFraction < 22330.0f / 24000.0f)
                                {
                                    skyR = 0.028f;
                                    skyG = 0.028f;
                                    skyB = 0.088f;
                                }

                                LIBMATTI_B3D_GlStateManager_EnableBlend();
                                LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(LIBMATTI_GL_GL_SRC_ALPHA,
                                                                              LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                                                              LIBMATTI_GL_GL_ONE,
                                                                              LIBMATTI_GL_GL_ZERO);
                                LIBMATTI_B3D_GlStateManager_DepthMask(0);

// Java: the sky pass renders with the
                                // rotation-only model view - the disc/celestials
                                // coordinates are CAMERA-RELATIVE (the disc at
                                // y=16 is 16 above the EYE, not above world 0).
                                // The full view (with the translation) would put
                                // the disc 72 blocks below the camera at (8,88).
                                LIBMATTI_MC_SkyRenderer_DrawSkyDisc(minecraft->skyRenderer, &viewRotOnly, &proj, skyR,
                                                                    skyG, skyB, 1.0f);

// Java: renderSunriseAndSunset - the alpha comes
                                // from the SUNRISE_SUNSET_COLOR track's edges.
                                float sunriseAlpha = 0.0f;
                                float edge = dayFraction < 0.5f
                                                 ? dayFraction - 71.0f / 24000.0f
                                                 : 1.0f - (dayFraction - 21807.0f / 24000.0f) * (24000.0f / 2193.0f);
                                (void) edge;
                                if ((dayFraction > 71.0f / 24000.0f && dayFraction < 730.0f / 24000.0f)
                                    || (dayFraction > 21807.0f / 24000.0f && dayFraction < 23757.0f / 24000.0f))
                                    sunriseAlpha = 0.6f;
                                if (sunriseAlpha > 0.0f)
                                    LIBMATTI_MC_SkyRenderer_DrawSunriseSunset(
                                        minecraft->skyRenderer, &viewRotOnly, &proj, sunAngle, sunriseAlpha);

                                LIBMATTI_MC_SkyRenderer_RenderSunMoonAndStars(
                                    minecraft->skyRenderer, &viewRotOnly, &proj, sunAngle, moonAngle, starAngle, phase,
                                    rainBrightness, starBrightness);

// Java: shouldRenderDarkDisc - the eye below the
                                // horizon; the fixed skeleton camera stays above.

                                LIBMATTI_B3D_GlStateManager_DepthMask(1);
                                LIBMATTI_B3D_GlStateManager_DisableBlend();
                                shot_after(minecraft, "sky");
                            }

                            float mvp[16];
                            memcpy(mvp, &mvpM, sizeof(mvp));
                            float origin[3] = {0.0f, 0.0f, 0.0f};
// Java: renderLevel binds the atlas texture before the
                            // section draws (ShaderInstance.SAMPLER_SOURCE -> the
                            // TextureManager's block atlas on Sampler0). The unit
                            // is set explicitly - the sky pass leaves unit 1 bound.
                            if (minecraft->modelManager != NULL)
                            {
                                LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_ModelManager_GetAtlas(minecraft->modelManager);




                                if (atlas != NULL && atlas->base.texture == 0 && atlas->base.pixels != NULL)
                                {
                                    atlas->base.texture = LIBMATTI_B3D_GlStateManager_GenTexture();
                                    atlas->base.textureView = atlas->base.texture;





                                    LIBMATTI_GL_glActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
                                    LIBMATTI_GL_glBindTexture(LIBMATTI_GL_GL_TEXTURE_2D, atlas->base.texture);
                                    LIBMATTI_MC_Texture_WriteToTexture(atlas->base.texture, atlas->base.pixels);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_MIN_FILTER, LIBMATTI_GL_GL_NEAREST);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_MAG_FILTER, LIBMATTI_GL_GL_NEAREST);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_WRAP_S, LIBMATTI_GL_GL_CLAMP_TO_EDGE);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_WRAP_T, LIBMATTI_GL_GL_CLAMP_TO_EDGE);
                                    LIBMATTI_GL_glGenerateMipmap(LIBMATTI_GL_GL_TEXTURE_2D);
                                    fprintf(stderr, "[TERRAINTEX] uploaded atlas=%u page=%dx%d\n",
                                            atlas->base.texture, atlas->base.pixels->width, atlas->base.pixels->height);
                                }
                                if (atlas != NULL && atlas->base.texture != 0)
                                {





                                    LIBMATTI_GL_glActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
                                    LIBMATTI_GL_glBindTexture(LIBMATTI_GL_GL_TEXTURE_2D, atlas->base.texture);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_MIN_FILTER, LIBMATTI_GL_GL_NEAREST);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_MAG_FILTER, LIBMATTI_GL_GL_NEAREST);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_WRAP_S, LIBMATTI_GL_GL_CLAMP_TO_EDGE);
                                    LIBMATTI_GL_glTexParameteri(LIBMATTI_GL_GL_TEXTURE_2D, LIBMATTI_GL_GL_TEXTURE_WRAP_T, LIBMATTI_GL_GL_CLAMP_TO_EDGE);
                                    int samplerLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "Sampler0");
                                    if (samplerLocation >= 0)
                                    {




                                        LIBMATTI_GL_glUseProgram(terrainProgram);
                                        LIBMATTI_GL_glUniform1i(samplerLocation, 0);
                                    }
                                }
                                else
                                {
                                    fprintf(stderr, "[TERRAINTEX] NO ATLAS (atlas=%p tex=%u)\n",
                                            (const void *) atlas, atlas != NULL ? atlas->base.texture : 0);
                                }
                            }
                            LIBMATTI_MC_SectionShader_ConfigureFog(
                                terrainProgram, minecraft->camera.x, minecraft->camera.y,
                                minecraft->camera.z, 0.47f, 0.65f, 1.0f, 48.0f, 112.0f);
                            // Conservative visibility: the GPU clips the
                            // sections that are off-screen. The CPU frustum
                            // test was dropping whole section rows at the
                            // screen edges; no-cull guarantees the streamed
                            // chunks are all submitted.
                            LIBMATTI_MC_SectionRenderDispatcher_PrepareVisibility(
                                minecraft->sectionDispatcher, NULL);
                            LIBMATTI_MC_SectionRenderDispatcher_RenderLayer(
                                minecraft->sectionDispatcher, LIBMATTI_MC_ChunkSectionLayer_SOLID,
                                terrainProgram, mvp, origin, NULL);
                            // Java: the cutout layer draws leaves with the alpha
                            // discard enabled by the dispatcher.
                            LIBMATTI_MC_SectionRenderDispatcher_RenderLayer(
                                minecraft->sectionDispatcher, LIBMATTI_MC_ChunkSectionLayer_CUTOUT,
                                terrainProgram, mvp, origin, NULL);
                            // Java: the translucent layer draws water after the
                            // cutout pass, blended and without depth writes.
                            LIBMATTI_B3D_GlStateManager_EnableBlend();
                            LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(
                                LIBMATTI_GL_GL_SRC_ALPHA, LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                LIBMATTI_GL_GL_ONE, LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA);
                            LIBMATTI_B3D_GlStateManager_DepthMask(0);
                            LIBMATTI_MC_SectionRenderDispatcher_RenderLayer(
                                minecraft->sectionDispatcher, LIBMATTI_MC_ChunkSectionLayer_TRANSLUCENT,
                                terrainProgram, mvp, origin, NULL);
                            LIBMATTI_B3D_GlStateManager_DepthMask(1);
                            LIBMATTI_B3D_GlStateManager_DisableBlend();

// Java: addCloudsPass - after the main (terrain)
                            // pass, before weather. The cloud color is the
                            // CLOUD_COLOR attribute (the overworld curve:
                            // white by day, dimmed at dusk/night), the cloud
                            // height is the vanilla 192.
                            if (minecraft->cloudRenderer != NULL && getenv("MATTI_NO_CLOUDS") == NULL)
                            {
                                float dim = 1.0f;
                                if (dayFraction > 13670.0f / 24000.0f && dayFraction < 22330.0f / 24000.0f)
                                    dim = 0.35f;
                                LIBMATTI_B3D_GlStateManager_EnableBlend();
                                LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(LIBMATTI_GL_GL_SRC_ALPHA,
                                                                              LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                                                              LIBMATTI_GL_GL_ONE,
                                                                              LIBMATTI_GL_GL_ZERO);
                                LIBMATTI_B3D_GlStateManager_DepthMask(0);
                                LIBMATTI_MC_CloudRenderer_Render(minecraft->cloudRenderer,
                                                                 LIBMATTI_MC_CloudStatus_FANCY,
                                                                 1.0f, 1.0f, 1.0f, dim, 192.0f,
                                                                 minecraft->camera.x, minecraft->camera.y,
                                                                 minecraft->camera.z,
                                                                 LIBMATTI_MC_Level_GetGameTime(
                                                                     (LIBMATTI_MC_Level *) minecraft->level),
                                                                 0.0f, &view, &proj, 12);
                                LIBMATTI_B3D_GlStateManager_DepthMask(1);
                                LIBMATTI_B3D_GlStateManager_DisableBlend();
                            }
                            // No target-block wireframe (the box that sat in
                            // the screen centre); the first-person arms and the
                            // held block still render below.
// Java: DebugScreenOverlay.render3dCrosshair / renderHitboxes run
                            // before the hand pass clears the depth buffer, so the
                            // debug lines stay occluded by the terrain.
                            render_debug_geometry(minecraft, mvp);
                            if (minecraft->firstPersonRenderer != NULL)
                            {
                                LIBMATTI_MC_TextureAtlas *handAtlas =
                                    LIBMATTI_MC_ModelManager_GetAtlas(minecraft->modelManager);
                                ensure_atlas_uploaded(minecraft->armAtlas, "arm");
                                LIBMATTI_GL_glClear(LIBMATTI_GL_GL_DEPTH_BUFFER_BIT);
                                LIBMATTI_MC_FirstPersonRenderer_RenderHands(
                                    minecraft->firstPersonRenderer, terrainProgram, mvp,
                                    &minecraft->camera, minecraft->armAtlas, handAtlas,
                                    1, minecraft->walkPhase, minecraft->handSwing);
                            }
                            shot_after(minecraft, "terrain");
                        }
                    }

                    // The loading/title overlays are drawn after the FBO
                    // blit (below); everything inside the FBO is flipped.






                    if (screenshot_due && getenv("MATTI_SCREENSHOT_WINDOW") == NULL)
                    {
                        int fbw = 0, fbh = 0;
                        LIBMATTI_GLFW_glfwGetFramebufferSize(minecraft->window, &fbw, &fbh);
                        fprintf(stderr, "[SHOT] fbo %dx%d\n", fbw, fbh);
                        write_screenshot_ppm(getenv("MATTI_SCREENSHOT"));
                        LIBMATTI_MC_Minecraft_Stop(minecraft);
                    }
                }
                LIBMATTI_FML_EarlyFramebuffer_Deactivate(minecraft->framebuffer);

// Java: GlState.viewport(0, 0, w, h) before the blit
                LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
                // Vanilla letterboxes the world to black; the theme red
                // border looked like a rendering bug around the game view.
                LIBMATTI_FML_EarlyFramebuffer_BlitToScreen(minecraft->framebuffer,
                                                           0.0f, 0.0f, 0.0f,
                                                           width, height);

                // Java: the world-loading overlay. The chunk source is
                // synchronous, so this covers the first frames after Play
                // Selected World and gives the world the usual transition.
                // Drawn upright in window space, after the flipped blit.
                if (minecraft->worldLoadingTicks > 0)
                    render_loading_screen(minecraft, width, height);
                else if (getenv("MATTI_NO_TITLE") == NULL && !minecraft->debugOpen)
                    render_title(minecraft, width, height);

// Java: DebugScreenOverlay.render - the last 2D pass, on top of the
                // world and the title/loading overlays.
                render_debug_overlay(minecraft, width, height);

                if (screenshot_due && getenv("MATTI_SCREENSHOT_WINDOW") != NULL)
                {
                    LIBMATTI_B3D_GlStateManager_BindFramebuffer(LIBMATTI_GL_GL_FRAMEBUFFER, 0);
                    fprintf(stderr, "[SHOT] window %dx%d\n", width, height);
                    write_screenshot_ppm(getenv("MATTI_SCREENSHOT"));
                    LIBMATTI_MC_Minecraft_Stop(minecraft);
                }

            }
            else
            {



                LIBMATTI_B3D_GlStateManager_Viewport(0, 0, width, height);
                LIBMATTI_B3D_GlStateManager_ClearColor(0.2f, 0.3f, 0.8f, 1.0f);
                LIBMATTI_B3D_GlStateManager_Clear(LIBMATTI_GL_GL_COLOR_BUFFER_BIT | LIBMATTI_GL_GL_DEPTH_BUFFER_BIT);
            }
        }

// Java: this.window.updateDisplay(...) - blitToScreen + swap
        if (minecraft->renderer != NULL)
            LIBMATTI_Render_Present(minecraft->renderer);
        else
            LIBMATTI_GLFW_glfwSwapBuffers(minecraft->window);
    }

// Java: profilerfiller.popPush("yield"); RenderSystem.flipFrame calls
    // pollEvents + swap; the loop splits them like Minecraft.runTick does.
    LIBMATTI_B3D_RenderSystem_PollEvents();

    minecraft->frames++;
    double now = LIBMATTI_GLFW_glfwGetTime();
    if (now - minecraft->fpsTimerStart >= 1.0)
    {
        minecraft->fps = minecraft->frames;
        minecraft->frames = 0;
        minecraft->fpsTimerStart = now;
        // The debug overlay shows this number; log it on request so frame-rate
        // reports come from a measurement instead of a guess.
        if (getenv("MATTI_LOG_FPS") != NULL)
            fprintf(stderr, "[FPS] %d\n", minecraft->fps);
    }
}

void LIBMATTI_MC_Minecraft_Run(LIBMATTI_MC_Minecraft *minecraft)
{
// Java: this.gameThread = Thread.currentThread(); priority bump >4 cores.
    LOG("Running Minecraft (skeleton)");






    int flag = 0;
    while (minecraft->running)
    {
        runTick(minecraft, !flag);
    }

// Java: Minecraft.run falls out of the loop; destroy runs at the caller.
}

void LIBMATTI_MC_Minecraft_Stop(LIBMATTI_MC_Minecraft *minecraft)
{
// Java: public void stop() { this.running = false; }
    minecraft->running = 0;
}

int LIBMATTI_MC_Minecraft_IsRunning(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->running;
}

void LIBMATTI_MC_Minecraft_Destroy(LIBMATTI_MC_Minecraft *minecraft)
{
    if (minecraft == NULL) return;

// Java: this.player = null - the local player leaves the level list and
    // frees (the port's level entities are borrowed pointers)
    if (minecraft->localPlayer != NULL)
    {
        if (minecraft->level != NULL)
            LIBMATTI_MC_Level_RemoveEntity(minecraft->level, &minecraft->localPlayer->player.base.base);
        LIBMATTI_MC_LocalPlayer_Free(minecraft->localPlayer);
        minecraft->localPlayer = NULL;
    }
// Java: Options - the static KeyMapping table releases
    LIBMATTI_MC_KeyMapping_ReleaseAll();

// Java: this.close() -> levelRenderer.close() -> the section dispatcher's
    // sections and compiled meshes free with the level.
    if (minecraft->worldRenderer != NULL)
    {
        LIBMATTI_MC_WorldRenderer_Free(minecraft->worldRenderer);
        minecraft->worldRenderer = NULL;
    }
    if (minecraft->blockRenderer != NULL)
    {
        LIBMATTI_MC_BlockRenderDispatcher_Free(minecraft->blockRenderer);
        minecraft->blockRenderer = NULL;
    }
    if (minecraft->sectionDispatcher != NULL)
    {
        LIBMATTI_MC_SectionRenderDispatcher_Free(minecraft->sectionDispatcher);
        minecraft->sectionDispatcher = NULL;
    }
    if (minecraft->level != NULL)
    {
        LIBMATTI_MC_Level_Free((LIBMATTI_MC_Level *) minecraft->level);
        minecraft->level = NULL;
    }

// Java: the ModelManager closes with the game (the atlas stays with the
    // TextureManager path; the port owns it here).
    if (minecraft->modelManager != NULL)
    {
        LIBMATTI_MC_ModelManager_Free(minecraft->modelManager);
        minecraft->modelManager = NULL;
    }
    if (minecraft->armAtlas != NULL)
    {
        LIBMATTI_MC_TextureAtlas_Free(minecraft->armAtlas);
        minecraft->armAtlas = NULL;
    }
    if (minecraft->armSkin != NULL)
    {
        LIBMATTI_B3D_NativeImage_Free(minecraft->armSkin);
        minecraft->armSkin = NULL;
    }

// Java: the hand renderer and its GL objects close before the context goes.
    if (minecraft->firstPersonRenderer != NULL)
    {
        LIBMATTI_MC_FirstPersonRenderer_Free(minecraft->firstPersonRenderer);
        minecraft->firstPersonRenderer = NULL;
    }

    // Destroy Vulkan SubmitNodeCollector
    if (minecraft->vulkanSubmitNodeCollector != NULL)
    {
        LIBMATTI_Render_VulkanDestroySubmitNodeCollector(minecraft->vulkanSubmitNodeCollector);
        minecraft->vulkanSubmitNodeCollector = NULL;
    }

    LIBMATTI_Sound_Shutdown();
    {
    }

    LIBMATTI_MC_DeltaTracker_Free(minecraft->deltaTracker);
    LIBMATTI_MC_TextureManager_Free(minecraft->textureManager);
    if (minecraft->fontProgram != 0)
    {
        LIBMATTI_GL_glDeleteProgram(minecraft->fontProgram);
        LIBMATTI_FML_EarlyFramebuffer_Free(minecraft->framebuffer);
    }
    LIBMATTI_FML_SimpleFont_Free(minecraft->font);

// Java: public void destroy() { LOGGER.info("Stopping!"); ... }
    LOG("Stopping!");

// Java: this.close() -> window.close() -> glfwDestroyWindow; then glfwTerminate
    // in RenderSystem/Window teardown. The Vulkan backend owns the visible
    // window and terminates GLFW itself; there is no hidden GL window.
    if (minecraft->renderer != NULL)
    {
        minecraft->window = 0;
        LIBMATTI_Render_Destroy(minecraft->renderer);
        minecraft->renderer = NULL;
    }
    else
    {
        if (minecraft->window != 0)
        {
            LIBMATTI_GLFW_glfwDestroyWindow(minecraft->window);
            minecraft->window = 0;
        }
        LIBMATTI_GLFW_glfwTerminate();
    }
    free(minecraft->launchVersion);
    free(minecraft->versionType);
    free(minecraft);
    if (instance == minecraft)
        instance = NULL;
}

long LIBMATTI_MC_Minecraft_GetWindow(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->window;
}

LIBMATTI_MC_DeltaTracker *LIBMATTI_MC_Minecraft_GetDeltaTracker(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->deltaTracker;
}

LIBMATTI_MC_TextureManager *LIBMATTI_MC_Minecraft_GetTextureManager(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->textureManager;
}

const char *LIBMATTI_MC_Minecraft_GetLaunchedVersion(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->launchVersion;
}

const char *LIBMATTI_MC_Minecraft_GetVersionType(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->versionType;
}

int LIBMATTI_MC_Minecraft_GetFps(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->fps;
}

int LIBMATTI_MC_Minecraft_GetFrames(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->frames;
}

int LIBMATTI_MC_Minecraft_NoRender(const LIBMATTI_MC_Minecraft *minecraft)
{
    return minecraft->noRender;
}

void LIBMATTI_MC_Minecraft_SetNoRender(LIBMATTI_MC_Minecraft *minecraft, int noRender)
{
    minecraft->noRender = noRender;
}

int LIBMATTI_MC_Minecraft_RunWorld(int width, int height, int fullscreen, const char *username,
                                   const char *worldName, int gameMode, int difficulty, int cheats,
                                   int worldType, long long seed)
{
    LIBMATTI_MC_GameConfig config;
    memset(&config, 0, sizeof(config));

    config.user.name = username != NULL && username[0] != '\0' ? username : "Player";
    config.display.width = width > 0 ? width : 854;
    config.display.height = height > 0 ? height : 480;
    config.display.isFullscreen = fullscreen != 0;
    config.location.gameDirectory = ".";
    config.location.assetDirectory = getenv("MATTI_ASSETS_DIR") != NULL ? getenv("MATTI_ASSETS_DIR") : "assets";
    config.location.assetIndex = "1.21";
    config.game.launchVersion = "1.21.11";
    config.game.versionType = "release";
    config.quickPlayWorld = worldName;
    config.worldType = worldType;
    config.worldSeed = seed;
    config.gameMode = gameMode;
    config.difficulty = difficulty;
    config.cheats = cheats;

    LOG("Starting world '%s' (mode=%d difficulty=%d cheats=%d type=%d seed=%lld fullscreen=%d)",
        worldName != NULL && worldName[0] != '\0' ? worldName : "World", gameMode, difficulty, cheats,
        worldType, seed, fullscreen != 0);

    LIBMATTI_MC_Minecraft *minecraft = LIBMATTI_MC_Minecraft_New(&config);
    if (minecraft == NULL)
        return 1;

    // Java: GameType.CREATIVE applies the player abilities. Difficulty and
    // cheats are world metadata until the survival rules land.
    if (gameMode == 1 && minecraft->localPlayer != NULL)
    {
        LIBMATTI_MC_Abilities *abilities =
            LIBMATTI_MC_Player_GetAbilities(&minecraft->localPlayer->player);
        if (abilities != NULL)
        {
            abilities->invulnerable = true;
            abilities->instabuild = true;
        }
    }

    LIBMATTI_MC_Minecraft_Run(minecraft);
    int status = minecraft->quitToTitle ? 2 : 0;
    LIBMATTI_MC_Minecraft_Destroy(minecraft);
    return status;
}
