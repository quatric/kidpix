/* Software versions of the GRRLIB calls in compat/grrlib.h. Like GRRLIB, a scaled part is
 * centred on the middle of the unscaled one, and `color` tints the texture. Rotation is not
 * used by Kid Pix, so it is not implemented. */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "grrlib.h"
#include "platform.h"

#define W 640
#define H 480

bool image_save_png(const char *path, uint32_t *rgba, int w, int h); /* gfx.c */

static uint32_t fb[W * H];
static GRRLIB_blendMode blend = GRRLIB_BLEND_ALPHA;

int GRRLIB_Init(void)
{
    return 0;
}
void GRRLIB_SetAntiAliasing(bool on)
{
    (void)on;
}
void GRRLIB_SetBlend(GRRLIB_blendMode mode)
{
    blend = mode;
}
void GRRLIB_FlushTex(GRRLIB_texImg *tex)
{
    (void)tex;
}

GRRLIB_texImg *GRRLIB_CreateEmptyTexture(uint32_t w, uint32_t h)
{
    GRRLIB_texImg *t = calloc(1, sizeof *t);
    if (!t) return NULL;
    t->w = w;
    t->h = h;
    t->data = calloc((size_t)w * h, 4);
    if (!t->data) {
        free(t);
        return NULL;
    }
    return t;
}

void GRRLIB_FreeTexture(GRRLIB_texImg *tex)
{
    if (!tex) return;
    free(tex->data);
    free(tex);
}

static inline void put(uint32_t *d, uint32_t s)
{
    const uint32_t a = s & 255;
    if (blend == GRRLIB_BLEND_NONE || a == 255) {
        *d = s | 255;
    } else if (a) {
        const uint32_t n = 255 - a, c = *d;
        const uint32_t r = ((s >> 24) * a + (c >> 24) * n) / 255;
        const uint32_t g = (((s >> 16) & 255) * a + ((c >> 16) & 255) * n) / 255;
        const uint32_t b = (((s >> 8) & 255) * a + ((c >> 8) & 255) * n) / 255;
        *d = r << 24 | g << 16 | b << 8 | 255;
    }
}

/* The pixels whose centres fall in [a, b), clipped to 0..max. */
static void span(float a, float b, int max, int *lo, int *hi)
{
    *lo = (int)ceilf(a - 0.5f);
    *hi = (int)ceilf(b - 0.5f);
    if (*lo < 0) *lo = 0;
    if (*hi > max) *hi = max;
}

void GRRLIB_FillScreen(uint32_t color)
{
    for (int i = 0; i < W * H; i++)
        put(&fb[i], color);
}

void GRRLIB_Rectangle(float x, float y, float w, float h, uint32_t color, bool filled)
{
    if (!filled) {
        GRRLIB_Rectangle(x, y, w, 1, color, true);
        GRRLIB_Rectangle(x, y + h - 1, w, 1, color, true);
        GRRLIB_Rectangle(x, y + 1, 1, h - 2, color, true);
        GRRLIB_Rectangle(x + w - 1, y + 1, 1, h - 2, color, true);
        return;
    }
    int x0, x1, y0, y1;
    span(x, x + w, W, &x0, &x1);
    span(y, y + h, H, &y0, &y1);
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++)
            put(&fb[j * W + i], color);
}

void GRRLIB_DrawPart(float x, float y, float px, float py, float pw, float ph, const GRRLIB_texImg *tex, float degrees,
                     float sx, float sy, uint32_t color)
{
    (void)degrees;
    if (!tex || sx <= 0 || sy <= 0) return;
    const float left = x + pw * 0.5f * (1 - sx), top = y + ph * 0.5f * (1 - sy);
    const uint32_t *src = tex->data;
    int x0, x1, y0, y1;
    span(left, left + pw * sx, W, &x0, &x1);
    span(top, top + ph * sy, H, &y0, &y1);
    for (int j = y0; j < y1; j++) {
        const int v = (int)py + (int)((j + 0.5f - top) / sy);
        if (v < 0 || v >= (int)tex->h) continue;
        const uint32_t *row = src + (size_t)v * tex->w;
        if (sx == 1.0f && color == 0xffffffff) {
            const int u0 = (int)px + (int)(x0 + 0.5f - left);
            for (int i = x0, u = u0; i < x1; i++, u++)
                if (u >= 0 && u < (int)tex->w) put(&fb[j * W + i], row[u]);
            continue;
        }
        for (int i = x0; i < x1; i++) {
            const int u = (int)px + (int)((i + 0.5f - left) / sx);
            if (u < 0 || u >= (int)tex->w) continue;
            uint32_t s = row[u];
            if (color != 0xffffffff)
                s = ((s >> 24) * (color >> 24) / 255) << 24 | (((s >> 16) & 255) * ((color >> 16) & 255) / 255) << 16 |
                    (((s >> 8) & 255) * ((color >> 8) & 255) / 255) << 8 | ((s & 255) * (color & 255) / 255);
            put(&fb[j * W + i], s);
        }
    }
}

void GRRLIB_DrawImg(float x, float y, const GRRLIB_texImg *tex, float degrees, float sx, float sy, uint32_t color)
{
    if (tex) GRRLIB_DrawPart(x, y, 0, 0, tex->w, tex->h, tex, degrees, sx, sy, color);
}

void GRRLIB_Render(void)
{
    plat_present(fb);
}

bool screen_save_png(const char *path)
{
    return image_save_png(path, fb, W, H);
}
