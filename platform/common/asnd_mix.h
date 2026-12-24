/* The mixer behind compat/asndlib.h; asnd_ax.c (Wii U) and asnd_audout.c (Switch) play it. */
#ifndef KP_ASND_MIX_H
#define KP_ASND_MIX_H

#include <stdbool.h>
#include <stdint.h>

#define MIX_RATE 48000

/* Adds `frames` stereo frames of every playing voice into out[frames * 2]. */
void mix_voices(int16_t *out, int frames);

/* Provided by the backend: start the output thread once, and guard the voices. */
bool mix_backend_start(void);
void mix_backend_stop(void);
void mix_lock(void);
void mix_unlock(void);

#endif
