/* PNG reading and writing for the Switch, through stb_image (included by src/gfx.c). The bytes
 * are R,G,B,A, as libpng gives them. */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static Image *png_read(const char *path)
{
    int w, h, n;
    unsigned char *rgba = stbi_load(path, &w, &h, &n, 4);
    if (!rgba) return NULL;
    Image *im = img_new(w, h);
    memcpy(im->px, rgba, (size_t)w * h * 4);
    stbi_image_free(rgba);
    return im;
}

static bool png_write(const char *path, const u32 *px, int w, int h)
{
    return stbi_write_png(path, w, h, 4, px, w * 4) != 0;
}
