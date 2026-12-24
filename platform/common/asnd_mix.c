/* A small software mixer: 16 mono signed 16-bit voices, resampled to 48 kHz stereo. */
#include <string.h>

#include "asnd_mix.h"
#include "asndlib.h"

#define VOICES 16

static struct {
    const int16_t *buf; /* NULL when the voice is free */
    uint32_t frames;
    uint64_t pos; /* 16.16 */
    uint32_t step;
    int vol_l, vol_r;
} v[VOICES];
static bool inited, paused_all = true;

void ASND_Init(void)
{
    if (!inited) inited = mix_backend_start();
}

void ASND_Pause(int32_t paused)
{
    paused_all = paused != 0;
}

int32_t ASND_SetVoice(int32_t n, int32_t format, int32_t pitch, int32_t delay, void *snd, int32_t size, int32_t vl,
                      int32_t vr, void (*callback)(int32_t))
{
    (void)delay;
    (void)callback;
    if (!inited || n < 0 || n >= VOICES || format != VOICE_MONO_16BIT || !snd || size < 2 || pitch <= 0)
        return SND_INVALID;
    mix_lock();
    v[n].buf = snd;
    v[n].frames = size / 2;
    v[n].pos = 0;
    v[n].step = (uint32_t)(((uint64_t)pitch << 16) / MIX_RATE);
    v[n].vol_l = vl > 255 ? 256 : vl;
    v[n].vol_r = vr > 255 ? 256 : vr;
    mix_unlock();
    return SND_OK;
}

int32_t ASND_StopVoice(int32_t n)
{
    if (!inited || n < 0 || n >= VOICES) return SND_INVALID;
    mix_lock();
    v[n].buf = NULL;
    mix_unlock();
    return SND_OK;
}

int32_t ASND_StatusVoice(int32_t n)
{
    if (n < 0 || n >= VOICES) return SND_INVALID;
    return v[n].buf ? SND_WORKING : SND_UNUSED;
}

static inline int16_t clip(int s)
{
    return s > 32767 ? 32767 : s < -32768 ? -32768 : s;
}

void mix_voices(int16_t *out, int frames)
{
    memset(out, 0, (size_t)frames * 4);
    if (paused_all) return;
    for (int n = 0; n < VOICES; n++) {
        for (int i = 0; i < frames && v[n].buf; i++) {
            const uint32_t at = (uint32_t)(v[n].pos >> 16);
            if (at >= v[n].frames) {
                v[n].buf = NULL;
                break;
            }
            const int s = v[n].buf[at];
            out[i * 2] = clip(out[i * 2] + (s * v[n].vol_l >> 8));
            out[i * 2 + 1] = clip(out[i * 2 + 1] + (s * v[n].vol_r >> 8));
            v[n].pos += v[n].step;
        }
    }
}
