#!/usr/bin/env python3
"""Drive the Wii build in a stock Dolphin (macOS / Linux): the Wii Remote pointer and buttons
come from a named pipe, screenshots from Dolphin's frame dump. The .dol is run unmodified.

usage: tests/wii/pipe_test.py [boot.dol] [--probe]
  DOLPHIN=<Dolphin executable>  (default: /Applications/Dolphin.app/Contents/MacOS/Dolphin)
  KP_OUT=<new folder>           (default: tests/out/wii-pipe-<time>)

--probe only boots, moves the pointer to a few places and quits, to check the calibration.
"""

import errno
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
args = [a for a in sys.argv[1:] if not a.startswith("--")]
DOL = Path(args[0]).resolve() if args else ROOT / "boot.dol"
DOLPHIN = os.environ.get("DOLPHIN", "/Applications/Dolphin.app/Contents/MacOS/Dolphin")
OUT = Path(os.environ.get("KP_OUT", ROOT / "tests/out" / time.strftime("wii-pipe-%H%M%S"))).resolve()

OUT.mkdir(parents=True, exist_ok=False)
config = OUT / "user/Config"
config.mkdir(parents=True)
(OUT / "user/Pipes").mkdir()
os.mkfifo(OUT / "user/Pipes/kp")
shutil.copytree(ROOT / "assets", OUT / "sd/apps/kidpix/assets")

(config / "Dolphin.ini").write_text(f"""[Core]
WiiSDCard = True
WiiSDCardAllowWrites = True
WiiSDCardEnableFolderSync = True
[General]
WiiSDCardPath = {OUT}/sd.raw
WiiSDCardSyncFolder = {OUT}/sd
[Interface]
UsePanicHandlers = False
ConfirmStop = False
[Input]
BackgroundInput = True
[Analytics]
PermissionAsked = True
Enabled = False
[Movie]
DumpFrames = True
DumpFramesSilent = True
""")
(config / "GFX.ini").write_text("""[Settings]
DumpFramesAsImages = True
[Hacks]
SkipDuplicateXFBs = False
""")
(config / "WiimoteNew.ini").write_text("""[Wiimote1]
Source = 1
Device = Pipe/0/kp
Buttons/A = `Button A`
Buttons/B = `Button B`
Buttons/1 = `Button X`
Buttons/Home = `Button START`
D-Pad/Down = `Button D_DOWN`
IR/Up = `Axis MAIN Y -`
IR/Down = `Axis MAIN Y +`
IR/Left = `Axis MAIN X -`
IR/Right = `Axis MAIN X +`
""")

log = open(OUT / "dolphin.log", "w")
dolphin = subprocess.Popen([DOLPHIN, "-b", "-u", str(OUT / "user"), "-e", str(DOL)], stdout=log, stderr=log)
frames = OUT / "user/Dump/Frames"


def frame_count():
    return len(list(frames.glob("*.png"))) if frames.exists() else 0


def open_pipe():
    for _ in range(600):
        try:
            return os.open(OUT / "user/Pipes/kp", os.O_WRONLY | os.O_NONBLOCK)
        except OSError as e:
            if e.errno != errno.ENXIO or dolphin.poll() is not None:
                raise
            time.sleep(0.5)
    raise SystemExit("FAIL: Dolphin never opened the input pipe")


def wait_frames(n, limit=600):
    """Wait in emulated time (dumped frames), so a busy host does not change the test."""
    target = frame_count() + n
    for _ in range(limit * 10):
        if frame_count() >= target:
            return
        if dolphin.poll() is not None:
            raise SystemExit("FAIL: Dolphin quit early")
        time.sleep(0.1)
    raise SystemExit("FAIL: no new frames")


def send(line):
    os.write(pipe, (line + "\n").encode())


def point(x, y):
    """Put the pointer at (x, y) of the app's 640x480 screen."""
    # Dolphin's sensor bar model does not map its axes 1:1 onto the screen; this was measured
    px = 320 + (x - 318) / 0.92
    py = 240 + (y - 173) / 1.27
    send("SET MAIN %.4f %.4f" % (min(max(px / 640.0, 0), 1), min(max(py / 480.0, 0), 1)))


def press(button, frames_held=6):
    send("PRESS " + button)
    wait_frames(frames_held)
    send("RELEASE " + button)
    wait_frames(10)


def click(x, y):
    point(x, y)
    wait_frames(20)
    press("A")


def drag(x0, y0, x1, y1, steps=15):
    point(x0, y0)
    wait_frames(20)
    send("PRESS A")
    wait_frames(4)
    for i in range(1, steps + 1):
        point(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps)
        wait_frames(2)
    wait_frames(10)
    send("RELEASE A")
    wait_frames(10)


def shot(name):
    wait_frames(5)
    done = sorted(frames.glob("*.png"), key=lambda p: p.stat().st_mtime)
    shutil.copy(done[-2], OUT / (name + ".png"))  # the newest may still be being written


def tool(t):
    return 20, 6 + t * 36 + 18


try:
    pipe = open_pipe()
    for _ in range(1200):
        if frame_count() > 300:
            break
        if dolphin.poll() is not None:
            raise SystemExit("FAIL: Dolphin quit during boot")
        time.sleep(0.5)
    else:
        raise SystemExit("FAIL: the app drew no frames")
    press("B")  # "Later", if the update popup is up
    shot("01-start")
    if "--probe" in sys.argv:
        for i, (x, y) in enumerate(((100, 100), (320, 240), (540, 380))):
            point(x, y)
            wait_frames(30)
            shot("probe-%d" % i)
    else:
        drag(100, 100, 400, 250)
        click(*tool(3))
        drag(420, 60, 560, 180)
        click(*tool(4))
        drag(100, 260, 260, 380)
        click(*tool(10))
        click(480, 320)
        wait_frames(30)
        shot("03-drawn")
        click(*tool(0))  # save
        wait_frames(240)
        shot("04-saved")
        press("START")
        wait_frames(20)
        shot("05-menu")
finally:
    dolphin.send_signal(signal.SIGTERM)  # a clean stop writes the SD card back to the folder
    try:
        dolphin.wait(120)
    except subprocess.TimeoutExpired:
        dolphin.kill()

if "--probe" not in sys.argv:
    # read the file from the card image itself (mtools); Dolphin may not sync it back
    got = subprocess.run(
        ["mcopy", "-i", str(OUT / "sd.raw"), "::/apps/kidpix/saves/kidpix-001.png", str(OUT / "saved.png")]
    )
    if got.returncode:
        raise SystemExit("FAIL: no drawing was saved (see %s)" % OUT)
    print("PASS: saved.png and screenshots in %s" % OUT)
else:
    print("probe shots in %s" % OUT)
