"""Exercise Billiards minimize and restore inside a private Wayland session."""

import json
import os
from pathlib import Path
import subprocess
import sys
import time

sys.dont_write_bytecode = True
EXTRA_ROOT = Path(__file__).resolve().parents[2]
DESKTOP_ROOT = Path(os.environ.get(
    "PLAINROOT_DESKTOP_ROOT", EXTRA_ROOT.parent / "plainroot-desktop")).resolve()
CONSUMERS_BUILD_ROOT = Path(os.environ.get(
    "PLAINROOT_CONSUMERS_BUILD_ROOT",
    EXTRA_ROOT.parent / "plainroot-desktop-consumers" / "build")).resolve()
DESKTOP_BUILD_ROOT = Path(os.environ.get(
    "PLAINROOT_DESKTOP_BUILD_ROOT", DESKTOP_ROOT / "build")).resolve()
sys.path.insert(0, str(DESKTOP_ROOT / "plainroot-panel/tests"))
from hyprland_live_test import hypr, screenshot, wait_for


def main():
    if not os.environ.get("XDG_RUNTIME_DIR") or (
        os.environ["XDG_RUNTIME_DIR"] != os.environ.get("PLAINROOT_DEBUG_SESSION_RUNTIME_DIR")
    ):
        raise SystemExit("Run this probe inside an isolated PlainrootDE debug session.")

    locale = sys.argv[1] if len(sys.argv) > 1 else "en"
    rtl = locale in ("ar", "he")
    pointer = CONSUMERS_BUILD_ROOT / "plainroot-editor/plainroot-editor-virtual-pointer"
    monitor = json.loads(hypr("-j", "monitors"))[0]
    children = []

    def start(*arguments):
        process = subprocess.Popen(arguments)
        children.append(process)
        return process

    def windows():
        return [client for client in json.loads(hypr("-j", "clients"))
                if client["pid"] == billiards.pid and client["mapped"]]

    def click(x, y):
        subprocess.run([pointer, str(round(x)), str(round(y)),
                        str(monitor["width"]), str(monitor["height"])], check=True)

    def icon_position():
        image = screenshot(monitor["name"])
        points = []
        for y in range(36):
            for x in range(image.width):
                r, g, b = image.getpixel((x, y))
                if 78 < r < 144 and 114 < g < 177 and b > 200 and b > g + 70:
                    points.append((x, y))
        if len(points) < 12:
            return None
        count = len(points)
        return sum(x for x, _ in points) / count, sum(y for _, y in points) / count

    def minimize():
        window, = wait_for(windows, "Billiards window did not appear")
        hypr("dismissnotify")
        x, y = window["at"]
        width = window["size"][0]
        content_left = x + max(0, (width - 960) // 2)
        content_right = x + width - max(0, (width - 960) // 2)
        trigger_x = content_left + 28 if rtl else content_right - 28
        click(trigger_x, y + 30)
        time.sleep(0.2)
        menu_x = content_left + 100 if rtl else content_right - 100
        click(menu_x, y + 134)
        wait_for(lambda: not windows(), "Minimize to tray left the Billiards window visible")
        assert billiards.poll() is None

    try:
        panel = start(DESKTOP_ROOT / "scripts/run-localized.sh", locale,
                      DESKTOP_BUILD_ROOT / "plainroot-panel/po",
                      DESKTOP_BUILD_ROOT / "plainroot-panel/plainroot-panel", "--config",
                      DESKTOP_ROOT / "plainroot-panel/examples/config.lua")
        billiards = start(EXTRA_ROOT / "plainroot-billiards/scripts/run.sh", locale)
        wait_for(icon_position, "Billiards did not publish a visible tray item")

        minimize()
        click(*wait_for(icon_position, "Billiards tray item disappeared while minimized"))
        wait_for(windows, "activating the Billiards tray icon did not restore the window")
        minimize()
        panel.terminate()
        panel.wait(timeout=5)
        wait_for(windows, "Billiards stayed hidden after the tray host exited")
        assert hypr("dispatch", "hl.dsp.window.close()") in ("ok", "true")
        assert billiards.wait(timeout=5) == 0

        print(f"{locale}: Billiards minimized, restored on tray click, and recovered on host exit.")
    except Exception:
        screenshot(monitor["name"]).save(
            Path(os.environ["XDG_STATE_HOME"]) / "billiards-tray-failure.png")
        raise
    finally:
        for process in reversed(children):
            if process.poll() is None:
                process.terminate()
                process.wait(timeout=5)


if __name__ == "__main__":
    main()
