/* Controllers and the touch screen: they drive the same cursor and button mask as src/input.c
 * does on the Wii. Touch draws; + opens the menu (HOME belongs to the system). */
#include <switch.h>

#include "kidpix.h"
#include "platform.h"
#ifdef KP_AUTOTEST
#include "autotest.h"
#endif

Input in;

static PadState pad;
static u32 prev_held;
static u64 keys_down;

u32 input_keys_down(void)
{
    return (u32)keys_down;
}

void input_init(void)
{
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&pad);
    hidInitializeTouchScreen();
    in.x = SCR_W / 2;
    in.y = SCR_H / 2;
    in.source = "";
}

void input_shutdown(void) {}

static void stick(HidAnalogStickState s, float *mag, float *x, float *y)
{
    const float sx = s.x / (float)JOYSTICK_MAX, sy = -s.y / (float)JOYSTICK_MAX;
    float m = sqrtf(sx * sx + sy * sy);
    const float k = m > 1.0f ? 1.0f / m : 1.0f;
    if (m > 1.0f) m = 1.0f;
    if (m < 0.18f || m <= *mag) return;
    *mag = m;
    *x = sx * k;
    *y = sy * k;
}

void input_update(void)
{
    static const struct {
        u64 key;
        u32 in;
    } map[] = {{HidNpadButton_A, IN_A},       {HidNpadButton_B, IN_B},        {HidNpadButton_X, IN_2},
               {HidNpadButton_Y, IN_1},       {HidNpadButton_R, IN_PLUS},     {HidNpadButton_ZR, IN_PLUS},
               {HidNpadButton_L, IN_MINUS},   {HidNpadButton_ZL, IN_MINUS},   {HidNpadButton_Plus, IN_HOME},
               {HidNpadButton_Minus, IN_1},   {HidNpadButton_Up, IN_UP},      {HidNpadButton_Down, IN_DOWN},
               {HidNpadButton_Left, IN_LEFT}, {HidNpadButton_Right, IN_RIGHT}};

    padUpdate(&pad);
    const u64 keys = padGetButtons(&pad);
    keys_down = padGetButtonsDown(&pad);
    u32 held = 0;
    for (unsigned i = 0; i < sizeof map / sizeof *map; i++)
        if (keys & map[i].key) held |= map[i].in;
    if (keys) in.source = "Controller";
    in.wheel = in.key = in.hotkey = 0;

    float mag = 0, x = 0, y = 0;
    stick(padGetStickPos(&pad, 0), &mag, &x, &y);
    stick(padGetStickPos(&pad, 1), &mag, &x, &y);
    if (mag > 0) {
        const float speed = 11.0f * powf(mag, 1.6f) + 0.6f;
        in.x += x * speed;
        in.y += y * speed;
        in.source = "Stick";
    }

    HidTouchScreenState touch = {0};
    if (hidGetTouchScreenStates(&touch, 1) && touch.count > 0) {
        /* the 640x480 picture is shown at 960x720 in the middle of the 1280x720 screen */
        in.x = ((int)touch.touches[0].x - 160) / 1.5f;
        in.y = (int)touch.touches[0].y / 1.5f;
        in.source = "Touch";
        in.pointer_valid = true;
        held |= IN_A;
    }

    if (in.x < 0) in.x = 0;
    if (in.y < 0) in.y = 0;
    if (in.x > SCR_W - 1) in.x = SCR_W - 1;
    if (in.y > SCR_H - 1) in.y = SCR_H - 1;
    in.held = held;
    in.down = held & ~prev_held;
    in.up = ~held & prev_held;
    prev_held = held;
#ifdef KP_AUTOTEST
    autotest_update(&in);
#endif
}
