/* The 640x480 picture on the TV and the GamePad, through GX2 (as GodModeU does it, so Aroma's
 * plugin menu and screenshot tools work). The picture sits centred in an 854x480 colour buffer;
 * GX2 copies that to both scan buffers, scaling it up to 720p on the TV. */
#include <malloc.h>
#include <stdbool.h>
#include <string.h>

#include <coreinit/memfrmheap.h>
#include <coreinit/memheap.h>
#include <gx2/context.h>
#include <gx2/display.h>
#include <gx2/event.h>
#include <gx2/mem.h>
#include <gx2/registers.h>
#include <gx2/state.h>
#include <gx2/surface.h>
#include <gx2/swap.h>
#include <proc_ui/procui.h>

#include "screen.h"

#define OUT_W    854
#define OUT_H    480
#define OUT_X0   ((OUT_W - 640) / 2)
#define HEAP_TAG 0x4B505800

static GX2Surface stage;     /* linear, written by the CPU */
static GX2ColorBuffer color; /* MEM1, the system's again while in the background */
static GX2ContextState *ctx;
static bool ready, shown;

static void *alloc_from(MEMBaseHeapType heap, uint32_t size, uint32_t align)
{
    return MEMAllocFromFrmHeapEx(MEMGetBaseHeapHandle(heap), size, align);
}

static void free_buffers(void)
{
    MEMFreeByStateToFrmHeap(MEMGetBaseHeapHandle(MEM_BASE_HEAP_MEM1), HEAP_TAG);
    MEMFreeByStateToFrmHeap(MEMGetBaseHeapHandle(MEM_BASE_HEAP_FG), HEAP_TAG);
    free(ctx);
    ctx = NULL;
    ready = shown = false;
}

static void surface_setup(GX2Surface *s, GX2SurfaceUse use, GX2TileMode tile)
{
    memset(s, 0, sizeof *s);
    s->use = use;
    s->dim = GX2_SURFACE_DIM_TEXTURE_2D;
    s->width = OUT_W;
    s->height = OUT_H;
    s->depth = 1;
    s->mipLevels = 1;
    s->format = GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8;
    s->aa = GX2_AA_MODE1X;
    s->tileMode = tile;
    GX2CalcSurfaceSizeAndAlignment(s);
}

static uint32_t acquired(void *arg)
{
    (void)arg;
    if (ready) return 0;
    MEMRecordStateForFrmHeap(MEMGetBaseHeapHandle(MEM_BASE_HEAP_MEM1), HEAP_TAG);
    MEMRecordStateForFrmHeap(MEMGetBaseHeapHandle(MEM_BASE_HEAP_FG), HEAP_TAG);

    uint32_t size, unused;
    GX2CalcTVSize(GX2_TV_RENDER_MODE_WIDE_720P, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, GX2_BUFFERING_MODE_DOUBLE, &size,
                  &unused);
    void *tv = alloc_from(MEM_BASE_HEAP_FG, size, GX2_SCAN_BUFFER_ALIGNMENT);
    if (tv) {
        GX2Invalidate(GX2_INVALIDATE_MODE_CPU, tv, size);
        GX2SetTVBuffer(tv, size, GX2_TV_RENDER_MODE_WIDE_720P, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8,
                       GX2_BUFFERING_MODE_DOUBLE);
        GX2SetTVScale(1280, 720);
    }
    GX2CalcDRCSize(GX2_DRC_RENDER_MODE_SINGLE, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8, GX2_BUFFERING_MODE_DOUBLE, &size,
                   &unused);
    void *drc = alloc_from(MEM_BASE_HEAP_FG, size, GX2_SCAN_BUFFER_ALIGNMENT);
    if (drc) {
        GX2Invalidate(GX2_INVALIDATE_MODE_CPU, drc, size);
        GX2SetDRCBuffer(drc, size, GX2_DRC_RENDER_MODE_SINGLE, GX2_SURFACE_FORMAT_UNORM_R8_G8_B8_A8,
                        GX2_BUFFERING_MODE_DOUBLE);
        GX2SetDRCScale(OUT_W, OUT_H);
    }

    memset(&color, 0, sizeof color);
    surface_setup(&color.surface, GX2_SURFACE_USE_TEXTURE_COLOR_BUFFER_TV, GX2_TILE_MODE_DEFAULT);
    color.viewNumSlices = 1;
    GX2InitColorBufferRegs(&color);
    color.surface.image = alloc_from(MEM_BASE_HEAP_MEM1, color.surface.imageSize, color.surface.alignment);

    ctx = memalign(GX2_CONTEXT_STATE_ALIGNMENT, sizeof *ctx);
    if (!tv || !drc || !color.surface.image || !ctx) {
        free_buffers();
        return 0;
    }
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU, color.surface.image, color.surface.imageSize);
    GX2SetupContextStateEx(ctx, TRUE);
    GX2SetContextState(ctx);
    GX2SetColorBuffer(&color, GX2_RENDER_TARGET_0);
    ready = true;
    return 0;
}

static uint32_t released(void *arg)
{
    (void)arg;
    if (ready) {
        GX2DrawDone();
        free_buffers();
    }
    return 0;
}

bool screen_init(void)
{
    GX2Init(NULL);
    surface_setup(&stage, GX2_SURFACE_USE_TEXTURE, GX2_TILE_MODE_LINEAR_ALIGNED);
    stage.image = memalign(stage.alignment, stage.imageSize);
    if (!stage.image) return false;
    memset(stage.image, 0, stage.imageSize);
    acquired(NULL);
    ProcUIRegisterCallback(PROCUI_CALLBACK_ACQUIRE, acquired, NULL, 100);
    ProcUIRegisterCallback(PROCUI_CALLBACK_RELEASE, released, NULL, 100);
    return ready;
}

void screen_present(const uint32_t *rgba)
{
    if (!ready) return;
    uint32_t *dst = (uint32_t *)stage.image + OUT_X0; /* big-endian: 0xRRGGBBAA is R,G,B,A in memory */
    for (int y = 0; y < OUT_H; y++)
        memcpy(dst + y * stage.pitch, rgba + y * 640, 640 * 4);
    GX2Invalidate(GX2_INVALIDATE_MODE_CPU_TEXTURE, stage.image, stage.imageSize);
    GX2SetContextState(ctx);
    GX2CopySurface(&stage, 0, 0, &color.surface, 0, 0);
    GX2CopyColorBufferToScanBuffer(&color, GX2_SCAN_TARGET_TV);
    GX2CopyColorBufferToScanBuffer(&color, GX2_SCAN_TARGET_DRC);
    GX2SwapScanBuffers();
    GX2Flush();
    GX2DrawDone();
    if (!shown) {
        GX2SetTVEnable(TRUE);
        GX2SetDRCEnable(TRUE);
        shown = true;
    }
    GX2WaitForVsync();
}

void screen_shutdown(void)
{
    released(NULL);
    GX2Shutdown();
}
