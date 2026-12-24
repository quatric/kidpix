/* Wii U start-up, per-frame system handling and exit. */
#include <stdlib.h>
#include <sys/stat.h>

#include <coreinit/foreground.h>
#include <coreinit/title.h>
#include <sndcore2/core.h>
#include <sysapp/launch.h>
#include <whb/proc.h>
#include <whb/sdcard.h>
#include <input_wiiu.h>
#include <wiiuupdate.h>

#include "asnd_mix.h"
#include "platform.h"
#include "screen.h"

static bool launched_from_hbl(void)
{
    const uint64_t id = OSGetTitleID();
    return id == 0x0005000013374842ULL || id == 0x000500101004A000ULL || id == 0x000500101004A100ULL ||
           id == 0x000500101004A200ULL;
}

static int quit_requested(void)
{
    return !WHBProcIsRunning();
}

void plat_init(void)
{
    /* HOME opens the app's own menu; this must come before ProcUI starts. */
    OSEnableHomeButtonMenu(FALSE);
    WHBProcInit();
    WHBMountSdCard();
    mkdir("fs:/vol/external01/wiiu", 0777);
    mkdir("fs:/vol/external01/wiiu/apps", 0777);
    mkdir("fs:/vol/external01/wiiu/apps/kidpix", 0777);
    /* Starting the sound system silences the loading music, which otherwise keeps looping. */
    AXInit();
    AXQuit();
    WIIUUPDATE_SetQuitCheck(quit_requested);
    WIIUUPDATE_SetAssetName("wiiu");
    screen_init();
}

static void shutdown_all(void)
{
    WIIUUPDATE_Shutdown();
    mix_backend_stop();
    INPUT_Shutdown();
    screen_shutdown();
    WHBUnmountSdCard();
    WHBProcShutdown();
}

void plat_present(const uint32_t *rgba)
{
    if (!WHBProcIsRunning()) { /* the system closed the app */
        shutdown_all();
        exit(0);
    }
    screen_present(rgba);
}

void plat_exit(void)
{
    /* Outside the Homebrew Launcher a title may only leave through the Wii U Menu, with ProcUI running. */
    SYSLaunchMenu();
    if (!launched_from_hbl())
        while (WHBProcIsRunning()) {
        }
    shutdown_all();
    exit(0);
}
