/* Printing the picture: a printer selector and settings over the drawing. Wii and Wii U. */
#ifndef __SWITCH__

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <input_printer.h>

#include "kidpix.h"
#ifndef KP_SOFTGFX
#include <network.h>
#endif

enum { ROW_PRINT = PRN_ITEM_PAGES, ROW_ADDRESS, ROW_SEARCH, ROW_BACK, NROWS };

#define BOX_X    90
#define BOX_Y    34
#define BOX_W    460
#define ROW_Y(i) (BOX_Y + 66 + (i) * 34 + ((i) >= ROW_PRINT ? 10 : 0))

/* the number pad for typing an address: there may be no keyboard */
static const char pad_keys[] = "123456789.0<";
#define PAD_X(i) (230 + (i) % 3 * 62)
#define PAD_Y(i) (170 + (i) / 3 * 46)

static PRN_Dialog dlg; /* found printers and settings last until exit */
static bool dlg_used;
static char status[128], address[24];
static bool typing;
static int sel;

/* one picture, turned to fill the upright sheet, its pixels kept square */
static int print_row(void *user, int page, int y, uint8_t *rgb, int width)
{
    const int *size = user;
    const int w = size[0], h = size[1], m = w / 34;
    float k = (float)(w - 2 * m) / CV_H, k2 = (float)(h - 2 * m) / CV_W;
    (void)page;
    if (k2 < k) k = k2;
    const int dw = (int)(CV_H * k), dh = (int)(CV_W * k), x0 = (w - dw) / 2, y0 = (h - dh) / 2;
    memset(rgb, 255, (size_t)width * 3);
    if (y < y0 || y >= y0 + dh) return 0;
    int cx = (int)((y - y0) / k);
    if (cx >= CV_W) cx = CV_W - 1;
    for (int x = 0; x < dw && x0 + x < width; x++) {
        int cy = CV_H - 1 - (int)(x / k);
        if (cy < 0) cy = 0;
        const u32 c = cv[cy * CV_W + cx];
        const int a = c & 0xff;
        uint8_t *d = rgb + (x0 + x) * 3;
        d[0] = (uint8_t)(((c >> 24) * a + 255 * (255 - a)) / 255);
        d[1] = (uint8_t)((((c >> 16) & 0xff) * a + 255 * (255 - a)) / 255);
        d[2] = (uint8_t)((((c >> 8) & 0xff) * a + 255 * (255 - a)) / 255);
    }
    return 0;
}

static void button(float x, float y, float w, float h, const char *label, bool on)
{
    if (on) rect_fill(x, y, w, h, 0xffe060ff);
    rect_frame(x, y, w, h, 0x303060ff);
    text_draw_center((int)(x + w / 2), (int)(y + h / 2 - 7), FONT_UI, label, 0x101040ff);
}

static void draw(void)
{
    static const char *const labels[] = {"Print", "Type a printer's IP address", "Search again", "Back"};
    GRRLIB_FillScreen(0xf4f0e8ff);
    canvas_present();
    rect_fill(0, 0, SCR_W, SCR_H, 0x00000090);
    rect_fill(BOX_X, BOX_Y, BOX_W, 412, 0xf0f0ffff);
    rect_frame(BOX_X, BOX_Y, BOX_W, 412, 0x000000ff);
    text_draw_center(320, BOX_Y + 10, FONT_BIG, typing ? "Printer address" : "Print", 0x4040c0ff);
    if (typing) {
        text_draw_center(320, 120, FONT_BIG, address[0] ? address : "_", 0x101040ff);
        for (int i = 0; i < 12; i++) {
            const char k[2] = {pad_keys[i], 0};
            button(PAD_X(i), PAD_Y(i), 56, 40, k, sel == i);
        }
        button(230, 362, 87, 34, "OK", sel == 12);
        button(323, 362, 87, 34, "Cancel", sel == 13);
    } else {
        for (int i = 0; i < NROWS; i++) {
            char line[96];
            if (i < PRN_ITEM_PAGES) {
                PRN_DialogText(&dlg, i, line, sizeof line);
                button(BOX_X + 20, ROW_Y(i), BOX_W - 40, 28, line, sel == i);
                text_draw(BOX_X + 28, ROW_Y(i) + 7, FONT_UI, "<", 0x101040ff);
                text_draw(BOX_X + BOX_W - 36, ROW_Y(i) + 7, FONT_UI, ">", 0x101040ff);
            } else {
                button(BOX_X + 80, ROW_Y(i), BOX_W - 160, 28, labels[i - ROW_PRINT], sel == i);
            }
        }
    }
    text_draw_center(320, BOX_Y + 388, FONT_UI, status, 0x505050ff);
    if (in.pointer_valid) {
        rect_fill(in.x - 1, in.y - 1, 8, 8, 0x000000ff);
        rect_fill(in.x, in.y, 6, 6, 0xffffffff);
    }
    GRRLIB_Render();
}

/* a frame with a message, ahead of a call that blocks */
static void busy(const char *msg)
{
    snprintf(status, sizeof status, "%s", msg);
    draw();
    draw();
}

static bool network_up(void)
{
#ifndef KP_SOFTGFX /* the Wii; on the Wii U the console has the network up */
    static bool up;
    if (!up) {
        int r = -EAGAIN;
        for (int i = 0; i < 200 && r == -EAGAIN; i++) {
            r = net_init();
            if (r == -EAGAIN) usleep(100000);
        }
        up = r >= 0;
    }
    return up;
#else
    return true;
#endif
}

static void search(void)
{
    busy("Looking for printers...");
    if (!network_up())
        snprintf(status, sizeof status, "No network connection.");
    else if (PRN_DialogSearch(&dlg, 4000) <= 0)
        snprintf(status, sizeof status, "No printer found. Type its IP address.");
    else
        status[0] = 0;
}

static void pad_press(int i)
{
    const size_t n = strlen(address);
    if (i == 11) {
        if (n) address[n - 1] = 0;
    } else if (i < 11 && n < 15) {
        address[n] = pad_keys[i];
        address[n + 1] = 0;
    } else if (i == 12) {
        busy("Asking the printer...");
        if (!network_up())
            snprintf(status, sizeof status, "No network connection.");
        else if (PRN_DialogAdd(&dlg, address) != PRN_OK)
            snprintf(status, sizeof status, "Type an address like 192.168.1.20");
        else {
            status[0] = 0;
            typing = false;
            sel = ROW_PRINT;
        }
    } else if (i == 13) {
        typing = false;
        sel = ROW_ADDRESS;
        status[0] = 0;
    }
}

static void print_now(void)
{
    int size[2];
    if (!dlg.count) {
        snprintf(status, sizeof status, "Choose a printer first.");
        return;
    }
    PRN_DialogPageSize(&dlg, &size[0], &size[1]);
    busy("Printing...");
    snprintf(status, sizeof status, "%s", PRN_ErrorText(PRN_DialogPrint(&dlg, print_row, size)));
}

/* the row or key under the pointer, or -1 */
static int pointed(void)
{
    const float x = in.x, y = in.y;
    if (typing) {
        for (int i = 0; i < 12; i++)
            if (x >= PAD_X(i) && x < PAD_X(i) + 56 && y >= PAD_Y(i) && y < PAD_Y(i) + 40) return i;
        if (y >= 362 && y < 396 && x >= 230 && x < 410) return x < 320 ? 12 : 13;
        return -1;
    }
    for (int i = 0; i < NROWS; i++)
        if (x >= BOX_X + 20 && x < BOX_X + BOX_W - 20 && y >= ROW_Y(i) && y < ROW_Y(i) + 28) return i;
    return -1;
}

void print_screen(void)
{
    bool open = true;
    if (!dlg_used) {
        PRN_DialogInit(&dlg, 1, 0);
        dlg_used = true;
    }
    typing = false;
    status[0] = 0;
    sel = ROW_PRINT;
    if (!dlg.count) search();

    while (open) {
        draw();
        input_update();
        const int count = typing ? 14 : NROWS, over = in.pointer_valid ? pointed() : -1;
        int act = -1, dir = 1;
        if (over >= 0) sel = over;
        if (in.down & IN_UP) sel = (sel + count - (typing ? 3 : 1)) % count;
        if (in.down & IN_DOWN) sel = (sel + (typing ? 3 : 1)) % count;
        if (in.down & IN_LEFT) {
            if (typing)
                sel = (sel + count - 1) % count;
            else
                act = sel, dir = -1;
        }
        if (in.down & IN_RIGHT) {
            if (typing)
                sel = (sel + 1) % count;
            else
                act = sel;
        }
        if (in.down & IN_A && (!in.pointer_valid || over >= 0)) {
            act = sel;
            if (in.pointer_valid && !typing && in.x < BOX_X + 60) dir = -1;
        }
        if (typing) { /* a USB keyboard works too */
            if (in.key >= '0' && in.key <= '9') pad_press((int)(strchr(pad_keys, in.key) - pad_keys));
            if (in.key == '.') pad_press(9);
            if (in.key == 8) pad_press(11);
            if (in.key == 13) act = 12;
        }
        if (in.down & (IN_B | IN_HOME)) {
            if (typing)
                pad_press(13);
            else
                open = false;
            continue;
        }
        if (act < 0) continue;
        if (typing)
            pad_press(act);
        else if (act == ROW_PRINT)
            print_now();
        else if (act == ROW_ADDRESS) {
            typing = true;
            sel = 0;
            status[0] = 0;
        } else if (act == ROW_SEARCH) {
            dlg.count = dlg.sel = 0;
            search();
        } else if (act == ROW_BACK)
            open = false;
        else {
            if (act == PRN_ITEM_PRINTER && dlg.count > 1) busy("Asking the printer...");
            PRN_DialogChange(&dlg, act, dir);
            status[0] = 0;
        }
    }
    in.down = in.held = in.up = 0;
}

#endif
