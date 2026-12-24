/* The mixer's output on the Wii U: two looping AX voices (left and right), each sent to the TV
 * and the GamePad, filled a few milliseconds ahead of where AX is playing (as SDL2 and
 * GodModeU do). */
#include <malloc.h>
#include <string.h>

#include <coreinit/cache.h>
#include <coreinit/mutex.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <sndcore2/core.h>
#include <sndcore2/device.h>
#include <sndcore2/voice.h>

#include "asnd_mix.h"

#define RING  8192 /* samples per channel in each voice's loop */
#define AHEAD 2048 /* how far ahead of the play position to keep it filled */
#define CHUNK 256

static OSMutex lock;
static OSThread thread;
static uint8_t stack[0x8000] __attribute__((aligned(16)));
static volatile bool running;
static AXVoice *ax[2];
static int16_t *ring[2];
static uint32_t wpos = CHUNK;

void mix_lock(void)
{
    OSLockMutex(&lock);
}
void mix_unlock(void)
{
    OSUnlockMutex(&lock);
}

static void fill(void)
{
    AXVoiceOffsets o;
    AXGetVoiceOffsets(ax[0], &o);
    const uint32_t play = o.currentOffset % RING;
    uint32_t ahead = (wpos + RING - play) % RING;
    if (ahead > RING / 2) { /* fell behind (a long stall): start again just ahead */
        wpos = (play + CHUNK) % RING;
        ahead = CHUNK;
    }
    int16_t mixed[CHUNK * 2];
    while (ahead < AHEAD) {
        const uint32_t start = wpos;
        const int n = start + CHUNK > RING ? (int)(RING - start) : CHUNK;
        mix_voices(mixed, n);
        for (int i = 0; i < n; i++) {
            ring[0][start + i] = mixed[i * 2];
            ring[1][start + i] = mixed[i * 2 + 1];
        }
        wpos = (start + n) % RING;
        DCFlushRange(ring[0] + start, n * 2);
        DCFlushRange(ring[1] + start, n * 2);
        ahead += n;
    }
}

static int mixer_thread(int argc, const char **argv)
{
    (void)argc;
    (void)argv;
    while (running) {
        mix_lock();
        fill();
        mix_unlock();
        OSSleepTicks(OSMillisecondsToTicks(3));
    }
    return 0;
}

bool mix_backend_start(void)
{
    OSInitMutex(&lock);
    if (!AXIsInit()) {
        AXInitParams p = {AX_INIT_RENDERER_48KHZ, {0}, AX_INIT_PIPELINE_SINGLE};
        AXInitWithParams(&p);
    }
    for (int c = 0; c < 2; c++) {
        ring[c] = memalign(64, RING * 2);
        ax[c] = AXAcquireVoice(31, NULL, NULL);
        if (!ring[c] || !ax[c]) return false;
        memset(ring[c], 0, RING * 2);
        DCFlushRange(ring[c], RING * 2);
    }
    for (int c = 0; c < 2; c++) {
        AXVoiceBegin(ax[c]);
        AXSetVoiceType(ax[c], 0);
        AXVoiceVeData ve = {.volume = 0x8000, .delta = 0};
        AXSetVoiceVe(ax[c], &ve);
        AXVoiceDeviceMixData tv[6], drc[4];
        memset(tv, 0, sizeof tv);
        memset(drc, 0, sizeof drc);
        tv[c].bus[0].volume = 0x8000;
        drc[c].bus[0].volume = 0x8000;
        AXSetVoiceDeviceMix(ax[c], AX_DEVICE_TYPE_TV, 0, tv);
        AXSetVoiceDeviceMix(ax[c], AX_DEVICE_TYPE_DRC, 0, drc);
        AXSetVoiceSrcType(ax[c], AX_VOICE_SRC_TYPE_LINEAR);
        AXSetVoiceSrcRatio(ax[c], (float)MIX_RATE / (float)AXGetInputSamplesPerSec());
        AXVoiceOffsets o = {.dataType = AX_VOICE_FORMAT_LPCM16,
                            .loopingEnabled = 1,
                            .loopOffset = 0,
                            .endOffset = RING - 1,
                            .currentOffset = 0,
                            .data = ring[c]};
        AXSetVoiceOffsets(ax[c], &o);
        AXVoiceEnd(ax[c]);
    }
    AXSetVoiceState(ax[0], AX_VOICE_STATE_PLAYING);
    AXSetVoiceState(ax[1], AX_VOICE_STATE_PLAYING);
    running = true;
    if (!OSCreateThread(&thread, (OSThreadEntryPointFn)mixer_thread, 0, NULL, stack + sizeof stack, sizeof stack, 10,
                        OS_THREAD_ATTRIB_AFFINITY_CPU0)) {
        running = false;
        return false;
    }
    OSResumeThread(&thread);
    return true;
}

void mix_backend_stop(void)
{
    if (!running) return;
    running = false;
    OSJoinThread(&thread, NULL);
    for (int c = 0; c < 2; c++) {
        AXSetVoiceState(ax[c], AX_VOICE_STATE_STOPPED);
        AXFreeVoice(ax[c]);
    }
    AXQuit();
}
