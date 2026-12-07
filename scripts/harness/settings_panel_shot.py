"""Screenshot the PC Settings overlay through its test inbox.

Unlike the recipe's `key tap F1` (guest input), the overlay hotkey and its shots
need the real host path. This follows `level_change_panel_shot.py`:
DRAKAN_OVERLAY_SHOT_DIR supplies command.txt / shot.txt and the runtime writes
the presented frame with the overlay included.

    python scripts/harness/settings_panel_shot.py --src D:\\Games\\DrakanPC --prefix pcru

Output: build/harness/<prefix>/settings_*.bmp (and .png with Pillow).
"""

from __future__ import annotations

import argparse
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "harness"))
import netplay_two_instances as net  # noqa: E402


def wait_for(path: Path, timeout: float) -> bool:
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        if path.exists():
            return True
        time.sleep(0.25)
    return False


def command(overlay: Path, line: str) -> bool:
    (overlay / "command.txt").write_text(line + "\n", encoding="utf-8")
    if not wait_for(overlay / "ack.txt", 30):
        print("no ack for", line)
        return False
    ok = (overlay / "ack.txt").read_text(encoding="utf-8", errors="replace").strip().endswith("ok")
    (overlay / "ack.txt").unlink(missing_ok=True)
    return ok


def shot(overlay: Path, name: str) -> bool:
    (overlay / "shot.txt").write_text(name + "\n", encoding="utf-8")
    ok = wait_for(overlay / f"{name}.bmp", 60)
    print("shot", name, "ok" if ok else "failed")
    if ok:
        try:
            from PIL import Image

            Image.open(overlay / f"{name}.bmp").convert("RGB").save(overlay / f"{name}.png")
        except ImportError:
            pass
    return ok


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", type=Path, default=ROOT / "dist" / "DrakanPC")
    ap.add_argument("--prefix", default="settings-panel")
    ap.add_argument("--timeout", type=int, default=600)
    ap.add_argument("--hold", type=int, default=0, help="seconds to keep the overlay open for a desktop capture")
    a = ap.parse_args()
    out = ROOT / "build" / "harness" / a.prefix
    out.mkdir(parents=True, exist_ok=True)
    exe = net.prepare_folder(a.src, a.src / "drakan.exe", ROOT / "build" / f"{a.prefix}-play")
    # play_run replaces its run directory, so the recipe and overlay inbox must be
    # outside it (the inbox is created after the game reaches gameplay).
    recipe = ROOT / "build" / "harness" / f"{a.prefix}-recipe.txt"
    recipe.parent.mkdir(parents=True, exist_ok=True)
    recipe.write_text("clock milliseconds\n0 sync play 60\n600000 quit\n", encoding="utf-8", newline="\n")
    overlay = out / "overlay"
    cmd = [
        sys.executable,
        str(ROOT / "scripts" / "harness" / "play_run.py"),
        "--name",
        a.prefix,
        "--exe",
        str(exe),
        "--recipe",
        str(recipe),
        "--level",
        "Level 5 - Shiverbane",
        "--out-root",
        str(ROOT / "build" / "harness"),
        "--timeout",
        str(a.timeout),
        "--attempts",
        "1",
        "--env",
        f"DRAKAN_OVERLAY_SHOT_DIR={overlay}",
        "--env",
        "DRAKAN_F1_ALWAYS=1",
    ]
    proc = subprocess.Popen(cmd, cwd=ROOT, stdout=subprocess.DEVNULL)
    try:
        # play_run replaces the run directory at startup; create the inbox only after
        # that, then wait for the host's own stable-gameplay state (not a transient
        # [in-pos] sample before a cutscene or another load).
        time.sleep(3)
        overlay.mkdir(parents=True, exist_ok=True)
        end = time.monotonic() + a.timeout
        while time.monotonic() < end:
            text = (
                (overlay / "state.txt").read_text(encoding="utf-8", errors="replace")
                if (overlay / "state.txt").is_file()
                else ""
            )
            if "screen -1, camera 1" in text and "samples=" in text:
                try:
                    samples = int(text.split("samples=", 1)[1].split()[0])
                except (ValueError, IndexError):
                    samples = 0
                if samples > 300:
                    break
            time.sleep(1)
        else:
            print("stable gameplay never started")
            return 1
        time.sleep(2)
        if not command(overlay, "p1 toggle"):
            return 1
        time.sleep(3)
        ok = shot(overlay, "settings_display")
        ok = command(overlay, "p1 controls") and ok
        time.sleep(1)
        ok = shot(overlay, "settings_controls") and ok
        ok = command(overlay, "p1 mods") and ok
        time.sleep(1)
        ok = shot(overlay, "settings_mods") and ok
        if a.hold:
            (overlay / "hold_ready.txt").write_text("ready\n", encoding="utf-8")
            time.sleep(a.hold)
        command(overlay, "p1 close")
        return 0 if ok else 1
    finally:
        kids = subprocess.run(
            [
                "powershell",
                "-NoProfile",
                "-Command",
                f"Get-CimInstance Win32_Process -Filter 'ParentProcessId={proc.pid}' | ForEach-Object {{ $_.ProcessId }}",
            ],
            capture_output=True,
            text=True,
        ).stdout.split()
        for pid in kids:
            subprocess.run(["taskkill", "/PID", pid, "/F"], capture_output=True)
        proc.terminate()
        try:
            proc.wait(timeout=10)
        except subprocess.TimeoutExpired:
            proc.kill()


if __name__ == "__main__":
    sys.exit(main())
