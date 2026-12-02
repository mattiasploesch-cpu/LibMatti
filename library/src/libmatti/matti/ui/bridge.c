#include "libmatti/matti/ui/bridge.h"

#include "libmatti/matti/ui/menu.h"
#include "libmatti/matti/ui/texture.h"
#include "libmatti/matti/Platform.h"

#include "libmatti/matti/native/Library.h"
#include "libmatti/matti/render/render.h"
#include "libmatti/net/neoforged/fml/earlydisplay/DisplayWindow.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libmatti/org/lwjgl/stb/stb_truetype.h"




#define UI_FONT_SECTION ".matti_font_monocraft"
#define UI_FONT_RESOURCE \
    MATTI_SOURCE_DIR "/library/src/libmatti/matti/ui/Monocraft.ttf"

#define UI_FONT_PIXEL_HEIGHT 8
#define UI_FONT_MAX_SCALE 12
#define UI_FONT_FIRST_CODEPOINT 32
#define UI_FONT_LAST_CODEPOINT 126
#define UI_FONT_GLYPH_COUNT (UI_FONT_LAST_CODEPOINT - UI_FONT_FIRST_CODEPOINT + 1)

typedef struct UiGlyph
{
    int advance;
    int x0;
    int y0;
    int width;
    int height;
    unsigned char *bitmap;
} UiGlyph;

typedef struct UiFontSize
{
    int loaded;
    int attempted;
    float scale;
    int ascent;
    int descent;
    UiGlyph glyphs[UI_FONT_GLYPH_COUNT];
} UiFontSize;

typedef struct UiFont
{
    int loaded;
    int attempted;
    stbtt_fontinfo info;
    unsigned char *data;
    UiFontSize sizes[UI_FONT_MAX_SCALE + 1];
} UiFont;

static UiFont font;

static LIBMATTI_Renderer *renderer = NULL;
static int width = 0;
static int height = 0;
static int close_requested = 0;
static char backend[16] = "none";
static char requested_selection[64] = "auto:auto";
static char last_error[256] = "";






static unsigned char *read_file(const char *path, size_t *out_size)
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
    unsigned char *data = malloc((size_t) size);
    if (data != NULL && fread(data, 1, (size_t) size, file) != (size_t) size)
    {
        free(data);
        data = NULL;
    }
    fclose(file);
    if (data != NULL)
        *out_size = (size_t) size;
    return data;
}

static void font_load(void)
{
    if (font.loaded || font.attempted)
        return;
    font.attempted = 1;

    size_t size = 0;
    unsigned char *data = NULL;
    const char *font_override = getenv("MATTI_THEME_FONT");
    if (font_override != NULL && font_override[0] != '\0')
        data = read_file(font_override, &size);
    if (data == NULL && !LIBMATTI_NATIVE_ReadEmbeddedSection(UI_FONT_SECTION, &data, &size))
        data = read_file(UI_FONT_RESOURCE, &size);
    if (data == NULL)
    {
        fprintf(stderr, "[ui] no Monocraft font available, text rendering disabled\n");
        return;
    }

    int offset = stbtt_GetFontOffsetForIndex(data, 0);
    if (offset < 0 || !stbtt_InitFont(&font.info, data, offset))
    {
        free(data);
        return;
    }

    font.data = data;
    font.loaded = 1;
}

/* Rasterize each requested text size at its real pixel height. Scaling the
 * 16 px bitmap with nearest-neighbour (the old path) produced the blocky text
 * the menu showed at larger GUI scales. */
static UiFontSize *font_size(int scale)
{
    font_load();
    if (!font.loaded)
        return NULL;
    if (scale < 1) scale = 1;
    if (scale > UI_FONT_MAX_SCALE) scale = UI_FONT_MAX_SCALE;

    UiFontSize *size = &font.sizes[scale];
    if (size->loaded || size->attempted)
        return size->loaded ? size : NULL;
    size->attempted = 1;
    size->scale = stbtt_ScaleForPixelHeight(&font.info, (float) UI_FONT_PIXEL_HEIGHT * (float) scale);

    int ascent = 0, descent = 0, line_gap = 0;
    stbtt_GetFontVMetrics(&font.info, &ascent, &descent, &line_gap);
    size->ascent = (int) (ascent * size->scale + 0.5f);
    size->descent = (int) (descent * size->scale - 0.5f);

    for (int i = 0; i < UI_FONT_GLYPH_COUNT; i++)
    {
        int codepoint = UI_FONT_FIRST_CODEPOINT + i;
        UiGlyph *glyph = &size->glyphs[i];

        int advance = 0, left_bearing = 0;
        stbtt_GetCodepointHMetrics(&font.info, codepoint, &advance, &left_bearing);
        glyph->advance = (int) (advance * size->scale + 0.5f);
        glyph->bitmap = stbtt_GetCodepointBitmap(&font.info, 0, size->scale, codepoint,
                                                 &glyph->width, &glyph->height, &glyph->x0,
                                                 &glyph->y0);
    }

    size->loaded = 1;
    return size;
}

static const UiGlyph *font_glyph(const UiFontSize *size, int codepoint)
{
    if (size == NULL || codepoint < UI_FONT_FIRST_CODEPOINT
        || codepoint > UI_FONT_LAST_CODEPOINT)
        return NULL;
    return &size->glyphs[codepoint - UI_FONT_FIRST_CODEPOINT];
}

// Java: FontSet/ascii.png - 16x16 cells of 8x8 pixels. This is the real
// vanilla bitmap font; Monocraft stays as the fallback when the jar/asset
// pack is unavailable.
static LIBMATTI_UI_Texture *bitmap_font_texture;
static int bitmap_font_tried;
static int bitmap_font_advances[UI_FONT_GLYPH_COUNT];
static int bitmap_font_advances_ready;

// Java: BitmapProvider.Glyph.getAdvance(). Vanilla does not use a fixed 8 px
// cell step: the advance is the rightmost non-transparent column plus the one
// pixel inter-character gap. A space has no pixels and advances 4 px. This is
// why the old fixed-cell renderer put visibly too much space between letters.
static void bitmap_font_build_advances(const LIBMATTI_UI_Texture *texture)
{
    if (bitmap_font_advances_ready || texture == NULL || texture->pixels == NULL)
        return;
    int cell_width = texture->width / 16;
    int cell_height = texture->height / 16;
    if (cell_width <= 0 || cell_height <= 0)
        return;
    for (int i = 0; i < UI_FONT_GLYPH_COUNT; i++)
    {
        int codepoint = UI_FONT_FIRST_CODEPOINT + i;
        int source_x = (codepoint % 16) * cell_width;
        int source_y = (codepoint / 16) * cell_height;
        int last = -1;
        for (int column = 0; column < cell_width; column++)
        {
            for (int row = 0; row < cell_height; row++)
            {
                uint32_t texel = texture->pixels[(source_y + row) * texture->width
                                                 + source_x + column];
                if ((texel >> 24) != 0)
                {
                    last = column;
                    break;
                }
            }
        }
        bitmap_font_advances[i] = last >= 0 ? last + 2 : 4;
    }
    bitmap_font_advances_ready = 1;
}

static const LIBMATTI_UI_Texture *bitmap_font(void)
{
    if (!bitmap_font_tried)
    {
        bitmap_font_tried = 1;
        bitmap_font_texture = LIBMATTI_UI_Texture_Load("font/ascii.png");
    }
    if (bitmap_font_texture == NULL || bitmap_font_texture->pixels == NULL
        || bitmap_font_texture->width < 16 || bitmap_font_texture->height < 16)
        return NULL;
    bitmap_font_build_advances(bitmap_font_texture);
    return bitmap_font_texture;
}

static int bitmap_advance(int codepoint)
{
    if (codepoint < UI_FONT_FIRST_CODEPOINT || codepoint > UI_FONT_LAST_CODEPOINT)
        return 4;
    return bitmap_font_advances[codepoint - UI_FONT_FIRST_CODEPOINT];
}

static int bitmap_cell_width(const LIBMATTI_UI_Texture *texture)
{
    return texture->width / 16;
}

static int bitmap_cell_height(const LIBMATTI_UI_Texture *texture)
{
    return texture->height / 16;
}

int LIBMATTI_UI_TextHeight(int scale)
{
    const LIBMATTI_UI_Texture *bitmap = bitmap_font();
    if (bitmap != NULL)
        return bitmap_cell_height(bitmap) * (scale < 1 ? 1 : scale);
    const UiFontSize *size = font_size(scale);
    if (size == NULL)
        return UI_FONT_PIXEL_HEIGHT * (scale < 1 ? 1 : scale);
    return size->ascent - size->descent;
}

int LIBMATTI_UI_TextWidth(const char *text, int scale)
{
    if (text == NULL)
        return 0;
    if (scale < 1)
        scale = 1;
    const LIBMATTI_UI_Texture *bitmap = bitmap_font();
    if (bitmap != NULL)
    {
        int total = 0;
        for (const unsigned char *cursor = (const unsigned char *) text; *cursor != '\0'; cursor++)
        {
            if (*cursor == '\n')
                continue;
            total += bitmap_advance(*cursor) * scale;
        }
        return total;
    }

    const UiFontSize *size = font_size(scale);
    if (size == NULL)
        return 0;

    int width_total = 0;
    for (const unsigned char *cursor = (const unsigned char *) text; *cursor != '\0'; cursor++)
    {
        const UiGlyph *glyph = font_glyph(size, *cursor);
        if (glyph != NULL)
            width_total += glyph->advance;
    }
    return width_total;
}




// ---------------------------------------------------------------------------
// Software compositing
// ---------------------------------------------------------------------------
// The menu is a software renderer: every glyph, widget and background pixel
// lands in the CPU framebuffer. The old path called DrawPixel/GetPixel per
// sample and divided by 255 per channel, which dominated the frame time on
// larger windows. These helpers fetch the framebuffer once and blend inline
// with a reciprocal approximation of /255.

static uint32_t *ui_pixels(int *out_width, int *out_height)
{
    if (renderer == NULL)
        return NULL;
    uint32_t *pixels = LIBMATTI_Render_GetPixelsMutable(renderer);
    int frame_width = 0, frame_height = 0;
    LIBMATTI_Render_GetSize(renderer, &frame_width, &frame_height);
    if (pixels == NULL || frame_width <= 0 || frame_height <= 0)
        return NULL;
    if (out_width != NULL)
        *out_width = frame_width;
    if (out_height != NULL)
        *out_height = frame_height;
    return pixels;
}

// Exact enough for 16-bit inputs: one shift and two adds instead of a
// hardware division per colour channel.
static inline unsigned div255(unsigned value)
{
    return (value + (value >> 8) + 1u) >> 8;
}

static inline uint32_t blend_argb(uint32_t destination, uint32_t source, unsigned alpha)
{
    unsigned inverse = 255u - alpha;
    unsigned red = div255(((source >> 16) & 0xFFu) * alpha + ((destination >> 16) & 0xFFu) * inverse);
    unsigned green = div255(((source >> 8) & 0xFFu) * alpha + ((destination >> 8) & 0xFFu) * inverse);
    unsigned blue = div255((source & 0xFFu) * alpha + (destination & 0xFFu) * inverse);
    return 0xFF000000u | red << 16 | green << 8 | blue;
}

static inline void blend_at(uint32_t *pixels, int frame_width, int frame_height, int x, int y,
                            uint32_t argb, unsigned alpha)
{
    if (x < 0 || y < 0 || x >= frame_width || y >= frame_height || alpha == 0)
        return;
    uint32_t *destination = &pixels[(size_t) y * (size_t) frame_width + (size_t) x];
    if (alpha >= 255u)
        *destination = argb | 0xFF000000u;
    else
        *destination = blend_argb(*destination, argb, alpha);
}

void LIBMATTI_UI_DrawTextToBuffer(uint32_t *pixels, int frame_width, int frame_height,
                                  const char *text, int x, int y, uint32_t argb, int scale,
                                  int shadow)
{
    const UiFontSize *size = font_size(scale);
    if (pixels == NULL || text == NULL || size == NULL)
        return;
    if (scale < 1) scale = 1;

    const LIBMATTI_UI_Texture *bitmap = bitmap_font();
    if (bitmap != NULL)
    {
        int cellWidth = bitmap_cell_width(bitmap);
        int cellHeight = bitmap_cell_height(bitmap);
        int advance = 0;
        int lineHeight = (cellHeight + 1) * scale;
        int originX = x;
        int top = y;
        unsigned textAlpha = (argb >> 24) & 0xFFu;
        if (textAlpha == 0)
            textAlpha = 255;
        for (const unsigned char *cursor = (const unsigned char *) text; *cursor != '\0'; cursor++)
        {
            int codepoint = *cursor;
            if (codepoint == '\n')
            {
                x = originX;
                top += lineHeight;
                continue;
            }
            advance = bitmap_advance(codepoint) * scale;
            if (codepoint < 32 || codepoint > 126)
            {
                x += advance;
                continue;
            }
            int sourceX = (codepoint % 16) * cellWidth;
            int sourceY = (codepoint / 16) * cellHeight;
            for (int row = 0; row < cellHeight; row++)
            {
                for (int column = 0; column < cellWidth; column++)
                {
                    uint32_t texel = bitmap->pixels[(sourceY + row) * bitmap->width
                                                    + sourceX + column];
                    unsigned coverage = texel >> 24;
                    if (coverage < 32)
                        continue;
                    if (shadow)
                    {
                        for (int sy = 0; sy < scale; sy++)
                            for (int sx = 0; sx < scale; sx++)
                                blend_at(pixels, frame_width, frame_height,
                                         x + column * scale + sx + scale,
                                         top + row * scale + sy + scale, 0xFF3F3F3Fu,
                                         div255(140u * textAlpha));
                    }
                    for (int sy = 0; sy < scale; sy++)
                        for (int sx = 0; sx < scale; sx++)
                            blend_at(pixels, frame_width, frame_height,
                                     x + column * scale + sx, top + row * scale + sy, argb,
                                     div255(coverage * textAlpha));
                }
            }
            x += advance;
        }
        return;
    }

    int origin_x = x;
    int baseline = y + size->ascent;
    int line_height = size->ascent - size->descent;
    int shadow_offset = scale > 0 ? scale : 1;
    unsigned text_alpha = (argb >> 24) & 0xFFu;

    for (const unsigned char *cursor = (const unsigned char *) text; *cursor != '\0'; cursor++)
    {
        int codepoint = *cursor;
        if (codepoint == '\n')
        {
            x = origin_x;
            baseline += line_height;
            continue;
        }

        const UiGlyph *glyph = font_glyph(size, codepoint);
        if (glyph == NULL)
            continue;

        if (glyph->bitmap != NULL)
        {
            int glyph_x = x + glyph->x0;
            int glyph_y = baseline + glyph->y0;
            for (int row = 0; row < glyph->height; row++)
            {
                const unsigned char *bitmap_row = glyph->bitmap + (size_t) row * (size_t) glyph->width;
                for (int column = 0; column < glyph->width; column++)
                {
                    unsigned char coverage = bitmap_row[column];
                    // Vanilla's font is a crisp bitmap: hard-threshold the
                    // antialiased TTF coverage instead of drawing thin greys.
                    if (coverage < 96)
                        continue;
                    coverage = 255;
                    if (shadow)
                        blend_at(pixels, frame_width, frame_height, glyph_x + column + shadow_offset,
                                 glyph_y + row + shadow_offset, 0xFF000000u, coverage / 2u);
                    blend_at(pixels, frame_width, frame_height, glyph_x + column, glyph_y + row, argb,
                             div255((unsigned) coverage * text_alpha));
                }
            }
        }

        x += glyph->advance;
    }
}

void LIBMATTI_UI_DrawText(const char *text, int x, int y, uint32_t argb, int scale, int shadow)
{
    int frame_width = 0, frame_height = 0;
    uint32_t *pixels = ui_pixels(&frame_width, &frame_height);
    LIBMATTI_UI_DrawTextToBuffer(pixels, frame_width, frame_height, text, x, y, argb, scale,
                                 shadow);
}

void LIBMATTI_UI_FillRectToBuffer(uint32_t *pixels, int frame_width, int frame_height, int x,
                                  int y, int rect_width, int rect_height, uint32_t argb)
{
    if (pixels == NULL || rect_width <= 0 || rect_height <= 0)
        return;
    unsigned int alpha = (argb >> 24) & 0xFFu;
    if (alpha == 0)
        return;

    long long x0 = x, y0 = y, x1 = (long long) x + rect_width, y1 = (long long) y + rect_height;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > frame_width) x1 = frame_width;
    if (y1 > frame_height) y1 = frame_height;
    if (x0 >= x1 || y0 >= y1)
        return;

    uint32_t opaque = argb | 0xFF000000u;
    for (long long row = y0; row < y1; row++)
    {
        uint32_t *line = pixels + (size_t) row * (size_t) frame_width;
        for (long long column = x0; column < x1; column++)
        {
            if (alpha >= 255u)
                line[column] = opaque;
            else
                line[column] = blend_argb(line[column], argb, alpha);
        }
    }
}






static void set_error(const char *message)
{
    snprintf(last_error, sizeof(last_error), "%s", message != NULL ? message : "unknown error");
}

int LIBMATTI_UI_WindowOpen(const LIBMATTI_UI_WindowConfig *config)
{
    LIBMATTI_UI_WindowClose();
    close_requested = 0;

    // Decode the GUI sheets before the window exists: the first present then
    // happens with the title screen already ready instead of after a stall on
    // PNG decoding.
    LIBMATTI_UI_PreloadAssets();

    LIBMATTI_RenderConfig render_config = LIBMATTI_Render_DefaultConfig();
    render_config.width = config != NULL && config->width > 0 ? config->width : render_config.width;
    render_config.height = config != NULL && config->height > 0 ? config->height : render_config.height;
    render_config.title = config != NULL && config->title != NULL ? config->title : "Matticraft";
    render_config.fullscreen = config != NULL ? config->fullscreen : 0;
    render_config.vsync = config != NULL ? config->vsync : 1;

    const char *requested = config != NULL ? config->selection : NULL;
    if (requested == NULL || requested[0] == '\0')
        requested = getenv("MATTI_RENDERER");
    if (requested == NULL || requested[0] == '\0')
        requested = LIBMATTI_Platform_DefaultRenderer();
    snprintf(requested_selection, sizeof(requested_selection), "%s", requested);




    LIBMATTI_FML_DisplayWindow *early = LIBMATTI_FML_DisplayWindow_Current();
    if (early != NULL)
    {
        LIBMATTI_FML_DisplayWindow_Close(early);
        LIBMATTI_FML_DisplayWindow_SetCurrent(NULL);
    }

    renderer = LIBMATTI_Render_InitByName(requested, &render_config);
    if (renderer == NULL)
    {
        set_error(LIBMATTI_Render_GetLastError());
        return 0;
    }

    LIBMATTI_Render_GetSize(renderer, &width, &height);
    snprintf(backend, sizeof(backend), "%s", LIBMATTI_Render_GetBackendName(renderer));

    fprintf(stderr, "[ui] platform=%s arch=%s bits=%d backend=%s framebuffer=%dx%d\n",
            LIBMATTI_Platform_Name(), LIBMATTI_Platform_Arch(), LIBMATTI_Platform_Bits(), backend, width,
            height);
    return 1;
}

void LIBMATTI_UI_WindowClose(void)
{
    if (renderer != NULL)
    {
        LIBMATTI_Render_Destroy(renderer);
        renderer = NULL;
    }
    width = 0;
    height = 0;
    snprintf(backend, sizeof(backend), "%s", "none");
}

int LIBMATTI_UI_WindowWidth(void)
{
    return width;
}

int LIBMATTI_UI_WindowHeight(void)
{
    return height;
}

const char *LIBMATTI_UI_BackendName(void)
{
    return backend;
}

const char *LIBMATTI_UI_RequestedSelection(void)
{
    return requested_selection;
}

const char *LIBMATTI_UI_RequestedRenderer(void)
{
    return LIBMATTI_UI_RequestedSelection();
}

const char *LIBMATTI_UI_LastError(void)
{
    return last_error;
}

void LIBMATTI_UI_PollEvents(void)
{
    if (renderer != NULL)
        LIBMATTI_Render_PollEvents(renderer);
}

int LIBMATTI_UI_ShouldClose(void)
{
    if (close_requested)
        return 1;
    return renderer == NULL ? 1 : LIBMATTI_Render_ShouldClose(renderer);
}

void LIBMATTI_UI_RequestClose(void)
{
    close_requested = 1;
    if (renderer != NULL)
        LIBMATTI_Render_RequestClose(renderer);
}

void LIBMATTI_UI_SetTitle(const char *title)
{
    if (renderer != NULL && title != NULL)
        LIBMATTI_Render_SetTitle(renderer, title);
}

double LIBMATTI_UI_Time(void)
{
    return renderer != NULL ? LIBMATTI_Render_GetTime(renderer) : 0.0;
}






void LIBMATTI_UI_Clear(uint32_t argb)
{
    if (renderer != NULL)
        LIBMATTI_Render_Clear(renderer, argb);
}

void LIBMATTI_UI_FillRect(int x, int y, int rect_width, int rect_height, uint32_t argb)
{
    if (renderer != NULL)
        LIBMATTI_Render_FillRect(renderer, x, y, rect_width, rect_height, argb);
}

void LIBMATTI_UI_FillRectBlend(int x, int y, int rect_width, int rect_height, uint32_t argb)
{
    int frame_width = 0, frame_height = 0;
    uint32_t *pixels = ui_pixels(&frame_width, &frame_height);
    if (pixels == NULL || rect_width <= 0 || rect_height <= 0)
        return;
    unsigned int alpha = (argb >> 24) & 0xFFu;
    if (alpha == 0)
        return;

    long long x0 = x, y0 = y, x1 = (long long) x + rect_width, y1 = (long long) y + rect_height;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > frame_width) x1 = frame_width;
    if (y1 > frame_height) y1 = frame_height;
    if (x0 >= x1 || y0 >= y1)
        return;

    uint32_t opaque = argb | 0xFF000000u;
    if (alpha >= 255u)
    {
        for (long long row = y0; row < y1; row++)
        {
            uint32_t *line = pixels + (size_t) row * (size_t) frame_width;
            for (long long column = x0; column < x1; column++)
                line[column] = opaque;
        }
        return;
    }

    unsigned int inverse = 255u - alpha;
    unsigned int source_red = ((argb >> 16) & 0xFFu) * alpha;
    unsigned int source_green = ((argb >> 8) & 0xFFu) * alpha;
    unsigned int source_blue = (argb & 0xFFu) * alpha;
    for (long long row = y0; row < y1; row++)
    {
        uint32_t *line = pixels + (size_t) row * (size_t) frame_width;
        for (long long column = x0; column < x1; column++)
        {
            uint32_t destination = line[column];
            unsigned int red = div255(source_red + ((destination >> 16) & 0xFFu) * inverse);
            unsigned int green = div255(source_green + ((destination >> 8) & 0xFFu) * inverse);
            unsigned int blue = div255(source_blue + (destination & 0xFFu) * inverse);
            line[column] = 0xFF000000u | red << 16 | green << 8 | blue;
        }
    }
}

void LIBMATTI_UI_DrawPixel(int x, int y, uint32_t argb)
{
    if (renderer != NULL)
        LIBMATTI_Render_DrawPixel(renderer, x, y, argb);
}

void LIBMATTI_UI_Present(void)
{
    if (renderer != NULL)
        LIBMATTI_Render_Present(renderer);
}






void LIBMATTI_UI_DrawTextureRegion(const LIBMATTI_UI_Texture *texture, int x, int y, int rect_width,
                                   int rect_height, int source_x, int source_y, int source_width,
                                   int source_height, uint32_t tint)
{
    int frame_width = 0, frame_height = 0;
    uint32_t *pixels = ui_pixels(&frame_width, &frame_height);
    if (pixels == NULL || texture == NULL || texture->pixels == NULL)
        return;
    if (rect_width <= 0 || rect_height <= 0 || source_width <= 0 || source_height <= 0)
        return;

    unsigned int tint_alpha = (tint >> 24) & 0xFFu;
    if (tint_alpha == 0)
        return;
    int tint_white = tint_alpha >= 255u && (tint & 0x00FFFFFFu) == 0x00FFFFFFu;
    unsigned int tint_red = (tint >> 16) & 0xFFu;
    unsigned int tint_green = (tint >> 8) & 0xFFu;
    unsigned int tint_blue = tint & 0xFFu;

    // Clip once; the source mapping stays anchored to the unclipped rectangle
    // so partial draws keep the atlas sprite aligned.
    long long x0 = x, y0 = y, x1 = (long long) x + rect_width, y1 = (long long) y + rect_height;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > frame_width) x1 = frame_width;
    if (y1 > frame_height) y1 = frame_height;
    if (x0 >= x1 || y0 >= y1)
        return;

    for (long long dest_y = y0; dest_y < y1; dest_y++)
    {
        int row = (int) (dest_y - y);
        int sample_y = source_y + row * source_height / rect_height;
        if (sample_y < 0 || sample_y >= texture->height)
            continue;
        const uint32_t *source_row = texture->pixels + (size_t) sample_y * (size_t) texture->width;
        uint32_t *dest_row = pixels + (size_t) dest_y * (size_t) frame_width;
        for (long long dest_x = x0; dest_x < x1; dest_x++)
        {
            int column = (int) (dest_x - x);
            int sample_x = source_x + column * source_width / rect_width;
            if (sample_x < 0 || sample_x >= texture->width)
                continue;

            uint32_t pixel = source_row[sample_x];
            unsigned int alpha = ((pixel >> 24) & 0xFFu) * tint_alpha;
            alpha = div255(alpha);
            if (alpha == 0)
                continue;

            unsigned int red, green, blue;
            if (tint_white)
            {
                red = (pixel >> 16) & 0xFFu;
                green = (pixel >> 8) & 0xFFu;
                blue = pixel & 0xFFu;
            }
            else
            {
                red = div255(((pixel >> 16) & 0xFFu) * tint_red);
                green = div255(((pixel >> 8) & 0xFFu) * tint_green);
                blue = div255((pixel & 0xFFu) * tint_blue);
            }

            uint32_t color = 0xFF000000u | red << 16 | green << 8 | blue;
            if (alpha >= 255u)
                dest_row[dest_x] = color;
            else
                dest_row[dest_x] = blend_argb(dest_row[dest_x], color, alpha);
        }
    }
}

void LIBMATTI_UI_DrawTexture(const LIBMATTI_UI_Texture *texture, int x, int y, int rect_width, int rect_height)
{
    if (texture == NULL)
        return;
    LIBMATTI_UI_DrawTextureRegion(texture, x, y, rect_width, rect_height, 0, 0, texture->width, texture->height,
                                  0xFFFFFFFFu);
}

void LIBMATTI_UI_DrawImage(const uint32_t *image, int image_width, int image_height)
{
    int frame_width = 0, frame_height = 0;
    uint32_t *pixels = ui_pixels(&frame_width, &frame_height);
    if (pixels == NULL || image == NULL || image_width <= 0 || image_height <= 0)
        return;

    if (image_width == frame_width && image_height == frame_height)
    {
        memcpy(pixels, image, (size_t) frame_width * (size_t) frame_height * sizeof(uint32_t));
        return;
    }

    for (int y = 0; y < frame_height; y++)
    {
        int source_y = y * image_height / frame_height;
        if (source_y >= image_height)
            source_y = image_height - 1;
        const uint32_t *source_row = image + (size_t) source_y * (size_t) image_width;
        uint32_t *dest_row = pixels + (size_t) y * (size_t) frame_width;
        for (int x = 0; x < frame_width; x++)
        {
            int source_x = x * image_width / frame_width;
            if (source_x >= image_width)
                source_x = image_width - 1;
            dest_row[x] = source_row[source_x] | 0xFF000000u;
        }
    }
}

void LIBMATTI_UI_DrawTextureTiled(const LIBMATTI_UI_Texture *texture, int x, int y, int rect_width,
                                  int rect_height, int tile)
{
    if (texture == NULL || tile <= 0)
        return;
    for (int tile_y = 0; tile_y < rect_height; tile_y += tile)
    {
        int height = tile;
        if (tile_y + height > rect_height)
            height = rect_height - tile_y;
        for (int tile_x = 0; tile_x < rect_width; tile_x += tile)
        {
            int width = tile;
            if (tile_x + width > rect_width)
                width = rect_width - tile_x;
            LIBMATTI_UI_DrawTextureRegion(texture, x + tile_x, y + tile_y, width, height, 0, 0, texture->width,
                                          texture->height, 0xFFFFFFFFu);
        }
    }
}

int LIBMATTI_UI_SaveScreenshot(const char *path)
{
    if (renderer == NULL || path == NULL)
        return 0;
    return LIBMATTI_Render_SavePPM(renderer, path);
}






int LIBMATTI_UI_MouseX(void)
{
    double x = 0.0, y = 0.0;
    LIBMATTI_Render_GetMousePosition(renderer, &x, &y);
    return (int) x;
}

int LIBMATTI_UI_MouseY(void)
{
    double x = 0.0, y = 0.0;
    LIBMATTI_Render_GetMousePosition(renderer, &x, &y);
    return (int) y;
}

int LIBMATTI_UI_KeyDown(int key)
{
    return LIBMATTI_Render_IsKeyDown(renderer, key);
}

int LIBMATTI_UI_MouseDown(int button)
{
    return LIBMATTI_Render_IsMouseDown(renderer, button);
}
