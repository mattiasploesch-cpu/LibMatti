








#ifndef MATTICRAFT_MATTI_UI_TEXTURE_H
#define MATTICRAFT_MATTI_UI_TEXTURE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct LIBMATTI_UI_Texture
{
    int width;
    int height;


    uint32_t *pixels;
} LIBMATTI_UI_Texture;





LIBMATTI_UI_Texture *LIBMATTI_UI_Texture_Load(const char *name);
LIBMATTI_UI_Texture *LIBMATTI_UI_Texture_LoadFile(const char *path);
LIBMATTI_UI_Texture *LIBMATTI_UI_Texture_LoadMemory(const unsigned char *bytes, size_t size, const char *name);

// Read-only view of the launcher texture cache. Entries keep the name they
// were loaded under; failed loads remain visible with a NULL texture.
size_t LIBMATTI_UI_Texture_CacheCount(void);
const char *LIBMATTI_UI_Texture_CacheName(size_t index);
LIBMATTI_UI_Texture *LIBMATTI_UI_Texture_CacheAt(size_t index);
// Drops every cached decode, including jar resources. Used when the vanilla
// jar is replaced so a reload cannot keep the previous version's pixels.
void LIBMATTI_UI_Texture_ClearCache(void);

int LIBMATTI_UI_Texture_Width(const LIBMATTI_UI_Texture *texture);
int LIBMATTI_UI_Texture_Height(const LIBMATTI_UI_Texture *texture);
const uint32_t *LIBMATTI_UI_Texture_Pixels(const LIBMATTI_UI_Texture *texture);




const char *LIBMATTI_UI_Texture_AssetRoot(void);
void LIBMATTI_UI_Texture_SetAssetRoot(const char *root);

#ifdef __cplusplus
}
#endif

#endif
