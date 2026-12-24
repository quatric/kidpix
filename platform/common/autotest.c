/* Reads <KP_TEST_DIR>/script.txt and plays it as input, one command per line:
 *   wait N              idle for N frames
 *   move X Y            put the cursor on the 640x480 screen
 *   drag X0 Y0 X1 Y1 N  hold A while moving over N frames
 *   press NAME          tap A, B, 1, 2, PLUS, MINUS, HOME, UP, DOWN, LEFT or RIGHT
 *   shot NAME           save the screen to <KP_TEST_DIR>/NAME.png
 *   quit                leave the app
 * Progress goes to <KP_TEST_DIR>/test.log. Without a script nothing happens. */
#ifdef KP_AUTOTEST
#include <stdio.h>
#include <string.h>

#include "autotest.h"
#include "platform.h"

static FILE *script;
static int state; /* 0 = not opened, 1 = running, 2 = over */
static char cmd[16];
static float x0, y0_, x1, y1_;
static int frames, at;
static u32 button, held_before;

static void log_line(const char *s)
{
    FILE *f = fopen(KP_TEST_DIR "/test.log", "a");
    if (!f) return;
    fprintf(f, "%s\n", s);
    fclose(f);
}

static u32 button_named(const char *n)
{
    static const struct {
        const char *n;
        u32 b;
    } all[] = {{"A", IN_A},       {"B", IN_B},         {"1", IN_1},        {"2", IN_2},
               {"PLUS", IN_PLUS}, {"MINUS", IN_MINUS}, {"HOME", IN_HOME},  {"UP", IN_UP},
               {"DOWN", IN_DOWN}, {"LEFT", IN_LEFT},   {"RIGHT", IN_RIGHT}};
    for (unsigned i = 0; i < sizeof all / sizeof *all; i++)
        if (!strcmp(n, all[i].n)) return all[i].b;
    return 0;
}

static void next_command(Input *in)
{
    char line[128], name[64];
    cmd[0] = 0;
    at = 0;
    while (!cmd[0]) {
        if (!fgets(line, sizeof line, script)) {
            state = 2;
            log_line("DONE");
            return;
        }
        sscanf(line, "%15s", cmd);
    }
    log_line(line);
    if (!strcmp(cmd, "wait")) {
        sscanf(line, "%*s %d", &frames);
    } else if (!strcmp(cmd, "move")) {
        sscanf(line, "%*s %f %f", &in->x, &in->y);
        frames = 20;
    } else if (!strcmp(cmd, "drag")) {
        sscanf(line, "%*s %f %f %f %f %d", &x0, &y0_, &x1, &y1_, &frames);
    } else if (!strcmp(cmd, "press")) {
        sscanf(line, "%*s %63s", name);
        button = button_named(name);
        frames = 16;
    } else if (!strcmp(cmd, "shot")) {
        sscanf(line, "%*s %63s", name);
        char path[300];
        snprintf(path, sizeof path, "%s/%s.png", KP_TEST_DIR, name);
        if (!screen_save_png(path)) log_line("shot failed");
        frames = 1;
    } else if (!strcmp(cmd, "quit")) {
        log_line("DONE");
        plat_exit();
    } else {
        log_line("unknown command");
        frames = 1;
    }
}

void autotest_update(Input *in)
{
    static float cx, cy;
    if (state == 0) {
        script = fopen(KP_TEST_DIR "/script.txt", "r");
        state = script ? 1 : 2;
        cx = in->x;
        cy = in->y;
    }
    if (state != 1) return;
    in->x = cx;
    in->y = cy;
    if (!cmd[0] || at >= frames) next_command(in);
    if (state != 1) return;

    u32 held = 0;
    if (!strcmp(cmd, "drag")) {
        const int move = frames > 24 ? frames - 24 : 1; /* settle before and after */
        float t = (float)(at - 8) / move;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        in->x = x0 + (x1 - x0) * t;
        in->y = y0_ + (y1_ - y0_) * t;
        if (at >= 4 && at < frames - 6) held = IN_A;
    } else if (!strcmp(cmd, "press") && at < 6) {
        held = button;
    }
    at++;
    cx = in->x;
    cy = in->y;
    in->held = held;
    in->down = held & ~held_before;
    in->up = ~held & held_before;
    in->wheel = in->key = in->hotkey = 0;
    in->pointer_valid = true;
    in->source = "Test";
    held_before = held;
}
#endif
