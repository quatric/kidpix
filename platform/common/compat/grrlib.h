/* The part of GRRLIB that Kid Pix uses, drawn in software into a 640x480 RGBA buffer
 * that the platform layer puts on screen. See soft_gfx.c. */
#ifndef KP_COMPAT_GRRLIB_H
#define KP_COMPAT_GRRLIB_H

#include <stdbool.h>
#include <stdint.h>

#define KP_SOFTGFX 1

typedef enum { GRRLIB_BLEND_NONE, GRRLIB_BLEND_ALPHA } GRRLIB_blendMode;

typedef struct {
    uint32_t w, h;
    void *data; /* w * h pixels, 0xRRGGBBAA */
} GRRLIB_texImg;

int GRRLIB_Init(void);
void GRRLIB_SetAntiAliasing(bool on);
void GRRLIB_SetBlend(GRRLIB_blendMode mode);
GRRLIB_texImg *GRRLIB_CreateEmptyTexture(uint32_t w, uint32_t h);
void GRRLIB_FreeTexture(GRRLIB_texImg *tex);
void GRRLIB_FlushTex(GRRLIB_texImg *tex);
void GRRLIB_FillScreen(uint32_t color);
void GRRLIB_Rectangle(float x, float y, float w, float h, uint32_t color, bool filled);
void GRRLIB_DrawImg(float x, float y, const GRRLIB_texImg *tex, float degrees, float sx, float sy, uint32_t color);
void GRRLIB_DrawPart(float x, float y, float px, float py, float pw, float ph, const GRRLIB_texImg *tex, float degrees,
                     float sx, float sy, uint32_t color);
void GRRLIB_Render(void);

#endif
