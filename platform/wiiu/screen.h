#ifndef KP_SCREEN_H
#define KP_SCREEN_H

#include <stdbool.h>
#include <stdint.h>

bool screen_init(void);
void screen_present(const uint32_t *rgba); /* 640x480, 0xRRGGBBAA */
void screen_shutdown(void);

#endif
