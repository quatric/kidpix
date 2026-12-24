/* The part of libogc's ASND that sound.c uses, mixed by asnd_mix.c. */
#ifndef KP_COMPAT_ASNDLIB_H
#define KP_COMPAT_ASNDLIB_H

#include <stdint.h>

#define SND_OK           0
#define SND_INVALID      -1
#define SND_UNUSED       0
#define SND_WORKING      1
#define VOICE_MONO_16BIT 1

void ASND_Init(void);
void ASND_Pause(int32_t paused);
int32_t ASND_SetVoice(int32_t voice, int32_t format, int32_t pitch, int32_t delay, void *snd, int32_t size,
                      int32_t volume_l, int32_t volume_r, void (*callback)(int32_t));
int32_t ASND_StopVoice(int32_t voice);
int32_t ASND_StatusVoice(int32_t voice);

#endif
