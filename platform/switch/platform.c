/* Switch start-up, the framebuffer (the 640x480 picture at 960x720, centred) and exit. */
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <switch.h>

#include <nxupdate.h>

#include "asnd_mix.h"
#include "platform.h"

static Framebuffer fb;
static bool have_fb;

#ifdef KP_AUTOTEST
/* Emulators without system firmware crash on libnx's start-up question for the firmware
 * version, so the test build states one instead. Everything else is libnx's own __appInit. */
void __appInit(void)
{
    if (R_FAILED(smInitialize())) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_SM));
    hosversionSet(MAKEHOSVERSION(16, 0, 0));
    if (R_FAILED(appletInitialize())) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_AM));
    if (R_FAILED(hidInitialize())) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_HID));
    timeInitialize();
    if (R_FAILED(fsInitialize())) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_InitFail_FS));
    fsdevMountSdmc();
}
#endif

void plat_init(void)
{
    romfsInit();
    socketInitializeDefault(); /* for the update check */
    mkdir("sdmc:/switch", 0777);
    mkdir("sdmc:/switch/kidpix", 0777);
    NWindow *win = nwindowGetDefault();
    have_fb = R_SUCCEEDED(framebufferCreate(&fb, win, 1280, 720, PIXEL_FORMAT_RGBA_8888, 2)) &&
              R_SUCCEEDED(framebufferMakeLinear(&fb));
}

static void shutdown_all(void)
{
    NXUPDATE_Cancel();
    NXUPDATE_Wait(3000);
    mix_backend_stop();
    if (have_fb) framebufferClose(&fb);
    have_fb = false;
    socketExit();
    romfsExit();
}

void plat_present(const uint32_t *rgba)
{
    static uint16_t col[960];
    if (!col[959])
        for (int x = 0; x < 960; x++)
            col[x] = x * 2 / 3;
    if (!appletMainLoop()) { /* the system closed the app */
        shutdown_all();
        exit(0);
    }
    if (!have_fb) return;
    u32 stride;
    u8 *out = framebufferBegin(&fb, &stride);
    for (int y = 0; y < 720; y++) {
        u32 *line = (u32 *)(out + y * stride);
        const uint32_t *src = rgba + y * 2 / 3 * 640;
        memset(line, 0, 160 * 4);
        /* the buffer holds R,G,B,A bytes: 0xRRGGBBAA swapped on this little-endian machine */
        for (int x = 0; x < 960; x++)
            line[160 + x] = __builtin_bswap32(src[col[x]]);
        memset(line + 1120, 0, 160 * 4);
    }
    framebufferEnd(&fb); /* waits for vsync */
}

void plat_exit(void)
{
    shutdown_all();
    exit(0);
}
