# Run inside dolphin-emu-nogui (dolphin-felk fork) with --script. Drives Kid Pix with the
# Wii Remote pointer and buttons, saves screenshots as PPM into $KP_OUT, then asks the app
# to exit. tests/wii/run.sh sets everything up and checks the results.
import os
import traceback

from dolphin import controller, event

OUT = os.environ["KP_OUT"]
frame = None


def log(msg):
    with open(os.path.join(OUT, "test.log"), "a") as f:
        f.write(msg + "\n")


async def wait(n):
    for _ in range(n):
        await event.frameadvance()


async def shot(name):
    w, h, data = await event.framedrawn()
    with open(os.path.join(OUT, name + ".ppm"), "wb") as f:
        f.write(b"P6 %d %d 255\n" % (w, h))
        f.write(bytes(data))
    log("shot %s %dx%d" % (name, w, h))


def point(x, y):
    # The app's 640x480 screen to the pointer's -1..1 range.
    controller.set_wiimote_pointer(0, x / 320.0 - 1.0, y / 240.0 - 1.0)


async def buttons(n, **held):
    for _ in range(n):
        controller.set_wiimote_buttons(0, held)
        await event.frameadvance()


async def click(x, y):
    point(x, y)
    await wait(20)
    await buttons(6, A=True)
    await buttons(10)


async def drag(x0, y0, x1, y1, steps=30):
    point(x0, y0)
    await wait(20)
    for i in range(steps + 1):
        point(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps)
        controller.set_wiimote_buttons(0, {"A": True})
        await event.frameadvance()
    await buttons(12, A=True)
    await buttons(10)


def tool_xy(t):
    return 20, 6 + t * 36 + 18


async def main():
    await wait(600)
    await shot("01-start")
    await buttons(6, B=True)                 # "Later", if the update popup is up
    await buttons(30)
    point(300, 200)
    await wait(30)
    await shot("02-pointer")
    await drag(100, 100, 400, 250)           # pencil stroke
    await click(*tool_xy(3))                 # rectangle
    await drag(420, 60, 560, 180)
    await click(*tool_xy(4))                 # oval
    await drag(100, 260, 260, 380)
    await click(*tool_xy(10))                # rubber stamp
    await click(480, 320)
    await wait(30)
    await shot("03-drawn")
    await click(*tool_xy(0))                 # save
    await wait(240)
    await shot("04-saved")
    await buttons(6, Home=True)
    await buttons(20)
    await shot("05-menu")
    log("DONE")
    for _ in range(3):                       # down to "Exit"
        await buttons(6, Down=True)
        await buttons(10)
    await click(320, 160 + 3 * 36 + 15)


try:
    await main()
except Exception:
    log(traceback.format_exc())
    raise
