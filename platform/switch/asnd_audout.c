/* The mixer's output on the Switch: audout, fed from its own thread. */
#include <malloc.h>
#include <string.h>
#include <switch.h>

#include "asnd_mix.h"

#define FRAMES  1024
#define BUFFERS 3
#define BYTES   ((FRAMES * 4 + 0xfff) & ~0xfff)

static Mutex lock;
static Thread thread;
static volatile bool running;
static AudioOutBuffer bufs[BUFFERS];

void mix_lock(void)
{
    mutexLock(&lock);
}
void mix_unlock(void)
{
    mutexUnlock(&lock);
}

static void queue(AudioOutBuffer *b)
{
    mix_lock();
    mix_voices(b->buffer, FRAMES);
    mix_unlock();
    b->data_size = FRAMES * 4;
    b->data_offset = 0;
    audoutAppendAudioOutBuffer(b);
}

static void mixer_thread(void *arg)
{
    (void)arg;
    while (running) {
        AudioOutBuffer *done = NULL;
        u32 count = 0;
        if (R_SUCCEEDED(audoutWaitPlayFinish(&done, &count, 100000000ULL)) && done)
            for (u32 i = 0; i < count; i++, done = done->next)
                queue(done);
    }
}

bool mix_backend_start(void)
{
    mutexInit(&lock);
    if (R_FAILED(audoutInitialize())) return false;
    for (int i = 0; i < BUFFERS; i++) {
        bufs[i].buffer = memalign(0x1000, BYTES);
        if (!bufs[i].buffer) return false;
        bufs[i].buffer_size = BYTES;
    }
    if (R_FAILED(audoutStartAudioOut())) return false;
    for (int i = 0; i < BUFFERS; i++)
        queue(&bufs[i]);
    running = true;
    if (R_FAILED(threadCreate(&thread, mixer_thread, NULL, NULL, 0x8000, 0x2c, -2)) || R_FAILED(threadStart(&thread))) {
        running = false;
        return false;
    }
    return true;
}

void mix_backend_stop(void)
{
    if (!running) return;
    running = false;
    threadWaitForExit(&thread);
    threadClose(&thread);
    audoutStopAudioOut();
    audoutExit();
}
