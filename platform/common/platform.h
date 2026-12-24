/* What the Wii U and Switch builds provide under the shared (Wii) code. */
#ifndef KP_PLATFORM_H
#define KP_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

void plat_init(void);                    /* screen, storage, system services */
void plat_present(const uint32_t *rgba); /* 640x480, 0xRRGGBBAA; also serves the system */
void plat_exit(void) __attribute__((noreturn));

/* The last picture shown, as a PNG (soft_gfx.c and gfx.c). */
bool screen_save_png(const char *path);

#ifdef __SWITCH__
uint32_t input_keys_down(void); /* HidNpadButton bits, for the update popup */
#endif

#endif
