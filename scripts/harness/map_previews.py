"""Make the multiplayer menu's map pictures on the player's machine (docs/journal/2026-11-08/mp-map-pictures.md).

    python scripts/harness/map_previews.py                                  # arenas and campaign levels with no picture
    python scripts/harness/map_previews.py --maps surdana-meadow --force    # one map again
    python scripts/harness/map_previews.py --out dist/DrakanPC/previews/maps --src dist/DrakanPC --exe <drakan.exe>

For each [arena] of configs/mp_maps.ini (and --maps-file, and the maps/*.ini of the enabled packs in <src>/mods, e.g. the
Order of the Flame levels; --no-mods skips those) one game instance loads the map's level in the arena world mode
(DRAKAN_ARENA_FORCE, no network session) and takes the authored picture (DRAKAN_ARENA_PREVIEW_SHOT: the player stands at
the map's `preview` point, the follow camera settles, the window is saved). The frame is checked (a black or flat frame
is a level that never came up, retried once), the HUD strip at the bottom is cut away, and the rest is centre-cropped to
16:9 and written as <out>/<map name>.png, the name the game looks for (mapSafeName). The game reads previews/maps/ after
the player's own previews/ and the mod packs' pictures. Campaign levels use the normal in-game camera after loading
into a disposable campaign save card. Pictures are made from the player's disc. Standard library only.
"""

from __future__ import annotations

import argparse
import re
import shutil
import struct
import subprocess
import sys
import time
import tomllib
import zipfile
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from netplay_two_instances import game_env, prepare_folder
from play_run import LEVELS

ROOT = Path(__file__).resolve().parents[2]
WIDTH, HEIGHT = 1600, 900  # 16:9 window, so the world uses the full widescreen view
KEEP_TOP = 0.84  # the frame above the native HUD orbs (at HUD scale 0.5 they sit in the bottom ~14 %)
CAMPAIGN_TOP = 0.09  # skip the opening objective and exit notifications above the world
OOTF_INTRO = "OotF 00 - Intro"
CUTSCENE_LEVELS = {"Level 6 - Transition to Desert", OOTF_INTRO, "OotF 02 - Ruined Village Book"}
# An unobstructed view past the arrival point in these two converted levels (x, y, z, yaw in radians).
CAMPAIGN_PREVIEW_POINTS = {
    "OotF 10 - Succubus Lair": "60421 221498 167939 -1.571",
    "OotF 11 - Volcanic": "269341 151498 501686 -0.080",
}


def arenas(text: str) -> list[dict[str, str]]:
    """The [arena <id>] sections of an mp_maps.ini: {id, name, level, ...} (first value of each key)."""
    found: list[dict[str, str]] = []
    cur: dict[str, str] | None = None
    for raw in text.splitlines():
        line = raw.split(";", 1)[0].strip()
        if line.startswith("["):
            cur = None
            if line.startswith("[arena"):
                cur = {"id": line[6:].strip(" ]")}
                found.append(cur)
        elif "=" in line and cur is not None:
            k, v = line.split("=", 1)
            cur.setdefault(k.strip().lower(), v.strip())
    return [a for a in found if a.get("id") and a.get("level")]


def mod_maps(src: Path, *, campaigns: bool) -> list[dict[str, str]]:
    """Arena definitions and campaign levels from the enabled packs in the play folder."""
    mods = src / "mods"
    off: set[str] = set()
    ini = mods / "mods.ini"
    if ini.is_file():
        for raw in ini.read_text(encoding="utf-8", errors="replace").splitlines():
            k, _, v = raw.split(";", 1)[0].partition("=")
            if v.strip().lower() in ("off", "0", "false", "no"):
                off.add(k.strip().lower())
    found: list[dict[str, str]] = []
    for zp in sorted(mods.glob("*.zip")) if mods.is_dir() else []:
        if zp.stem.lower() in off:
            continue
        try:
            with zipfile.ZipFile(zp) as z:
                entries = z.namelist()
                manifest = {}
                if "mod.toml" in entries:
                    try:
                        manifest = tomllib.loads(z.read("mod.toml").decode("utf-8-sig"))
                    except ValueError as e:
                        print(f"mod pack {zp.name}: could not read campaign manifest ({e})")
                if str(manifest.get("id", zp.stem)).lower() in off:
                    continue
                pack_arenas = []
                for n in sorted(entries):
                    if n.startswith("maps/") and n.lower().endswith(".ini"):
                        pack_arenas.extend(arenas(z.read(n).decode("utf-8", errors="replace")))
                for m in pack_arenas:
                    m["pack"] = zp.name
                found.extend(pack_arenas)
                game = manifest.get("campaign")
                if campaigns and isinstance(game, str) and game and isinstance(manifest.get("levels"), list):
                    arena_levels = {m["level"] for m in pack_arenas}
                    for level in manifest["levels"]:
                        if isinstance(level, str) and level and level not in arena_levels:
                            found.append(campaign_map(level, game, zp.name))
        except (OSError, zipfile.BadZipFile) as e:
            print(f"mod pack {zp.name}: unreadable ({e})")
    return found


def safe_name(name: str) -> str:
    """drakan_settings_host.cpp mapSafeName: letters, digits, '-' and '_' kept, anything else '_'."""
    return "".join(c if (c.isascii() and c.isalnum()) or c in "-_" else "_" for c in name)


def campaign_map(level: str, game: str, pack: str = "") -> dict[str, str]:
    return {"id": safe_name(level), "name": level, "level": level, "campaign": game, "pack": pack}


def capture_recipe(m: dict[str, str], timeout: int, alternate: bool) -> str:
    if m["level"] in CUTSCENE_LEVELS:
        # These levels never yield player control. Let the Intro's opening logos finish before shooting the live scene.
        shot_at = 28000 if m["level"] == OOTF_INTRO else 6500
        script = f"0 sync screen 8 60\n0 sync screen -1 60\n{shot_at} shot preview\n{shot_at + 1500} quit\n"
    elif "campaign" in m:
        point = CAMPAIGN_PREVIEW_POINTS.get(m["level"])
        script = "0 sync play 90\n"
        if point or alternate:
            script += f"700 place {point}\n" if point else "700 mouse 65 0 12\n"
            script += "3500 shot preview\n5000 quit\n"
        else:
            script += "1500 shot preview\n3000 quit\n"
    else:
        script = f"0 sync play 60\n{timeout * 1000 - 5000} quit\n"
    return "clock milliseconds\n" + script


def read_png(data: bytes) -> tuple[int, int, int, bytes]:
    """(width, height, channels, pixels) of an 8-bit, non-interlaced RGB / RGBA PNG."""
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    pos, idat, w = 8, [], 0
    h = ctype = 0
    while pos < len(data):
        (n,) = struct.unpack_from(">I", data, pos)
        tag = data[pos + 4 : pos + 8]
        body = data[pos + 8 : pos + 8 + n]
        pos += 12 + n
        if tag == b"IHDR":
            w, h, depth, ctype, _, _, interlace = struct.unpack(">IIBBBBB", body)
            if depth != 8 or ctype not in (2, 6) or interlace:
                raise ValueError("unsupported PNG layout")
        elif tag == b"IDAT":
            idat.append(body)
        elif tag == b"IEND":
            break
    bpp = 3 if ctype == 2 else 4
    raw = zlib.decompress(b"".join(idat))
    stride = w * bpp
    out = bytearray(stride * h)
    prev = bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1 : (y + 1) * (stride + 1)])
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif f == 2:
            line = bytearray((a + b) & 0xFF for a, b in zip(line, prev))
        elif f == 3:
            for i in range(stride):
                left = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + ((left + prev[i]) >> 1)) & 0xFF
        elif f == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 0xFF
        out[y * stride : (y + 1) * stride] = line
        prev = line
    return w, h, bpp, bytes(out)


def write_png(path: Path, w: int, h: int, rgb: bytes) -> None:
    raw = b"".join(b"\0" + rgb[y * w * 3 : (y + 1) * w * 3] for y in range(h))

    def chunk(tag: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF)

    path.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw, 6))
        + chunk(b"IEND", b"")
    )


def crop_box(w: int, h: int, skip_top: float = 0) -> tuple[int, int, int, int]:
    """(x0, y0, x1, y1): the scene between the optional top trim and HUD, centre-cropped to 16:9."""
    y0 = int(h * skip_top)
    bh = max(1, int(h * KEEP_TOP) - y0)
    cw = min(w, bh * 16 // 9)
    ch = min(bh, cw * 9 // 16)
    x0 = (w - cw) // 2
    return x0, y0, x0 + cw, y0 + ch


def frame_ok(w: int, h: int, bpp: int, px: bytes, *, allow_dark: bool = False) -> tuple[bool, str]:
    """A real picture of the level: not black (a level still loading) and not one flat colour (a fade)."""
    lum = []
    for y in range(0, h, max(1, h // 48)):
        row = y * w * bpp
        for x in range(0, w, max(1, w // 64)):
            i = row + x * bpp
            lum.append((px[i] * 299 + px[i + 1] * 587 + px[i + 2] * 114) // 1000)
    mean = sum(lum) / len(lum)
    spread = (sum((v - mean) ** 2 for v in lum) / len(lum)) ** 0.5
    # The campaign capture proves the active level independently. Its mines can have a dark, high-contrast view.
    if mean < (6 if allow_dark else 12):
        return False, f"black frame (mean {mean:.0f})"
    if spread < 8:
        return False, f"flat frame (spread {spread:.0f})"
    return True, f"mean {mean:.0f}, spread {spread:.0f}"


def make_picture(shot: Path, dest: Path, *, skip_top: float = 0, allow_dark: bool = False) -> tuple[bool, str]:
    w, h, bpp, px = read_png(shot.read_bytes())
    x0, y0, x1, y1 = crop_box(w, h, skip_top)
    rgb = bytearray()
    for y in range(y0, y1):
        row = px[(y * w + x0) * bpp : (y * w + x1) * bpp]
        rgb += row if bpp == 3 else bytes(b for i, b in enumerate(row) if i % 4 != 3)
    ok, why = frame_ok(x1 - x0, y1 - y0, 3, bytes(rgb), allow_dark=allow_dark)
    if ok:
        dest.parent.mkdir(parents=True, exist_ok=True)
        tmp = dest.with_suffix(".tmp")
        write_png(tmp, x1 - x0, y1 - y0, bytes(rgb))
        tmp.replace(dest)
    return ok, why


LOAD_FAILED = re.compile(r"afterLevelLoad .*\bok=0\b")
LOAD_OK = re.compile(r"afterLevelLoad level='([^\n]+?)' path=[^\n]+\bok=1\b")
LEVEL_NOT_INSTALLED = "the level is not installed"
MODS_LOADED = "[mods] disc profile"


def shot_level(log: str) -> str | None:
    """Last successful load before the renderer was asked for the picture."""
    before, request, _ = log.partition("[gsr] requested window screenshot")
    levels = LOAD_OK.findall(before) if request else []
    return levels[-1] if levels else None


def run_problem(text: str, needs_mods: bool, seconds: float) -> str:
    """Why a run can never produce its picture, or ''. A level that fails to load leaves the game on its Loading screen
    until the timeout; a mod map whose packs never loaded cannot be found. Both are certain after a few seconds, so the
    run is stopped at once and is not retried (it would fail the same way)."""
    if "is not a level on the disc or in an enabled pack" in text:
        return LEVEL_NOT_INSTALLED
    if LOAD_FAILED.search(text):
        return "the level did not load"
    if needs_mods and seconds > 45 and MODS_LOADED not in text:
        return "the mod packs were not loaded"
    return ""


def capture(m: dict[str, str], a: argparse.Namespace, exe: Path, *, alternate: bool = False) -> tuple[Path | None, str]:
    """One game run: (the window shot of the map's preview point or None, why it can never work or '')."""
    out = ROOT / "build" / "harness" / "map_previews" / m["id"]
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    shot = out / "preview.png"
    recipe = out / "recipe.txt"
    recipe.write_text(capture_recipe(m, a.timeout, alternate), encoding="utf-8")
    extra = {
        "DRAKAN_START_LEVEL": m["level"],
        "DRAKAN_START_LEVEL_FROM": "Level 0 - Intro",
        "DRAKAN_GAME": m.get("campaign", "d2"),
        "DRAKAN_WINDOW_WIDTH": str(WIDTH),
        "DRAKAN_WINDOW_HEIGHT": str(HEIGHT),
        "DRAKAN_WS_ASPECT": "16:9",
        "DRAKAN_SHOW_FPS": "0",
        "DRAKAN_HUD_SCALE": "0.5",
        # the air arenas start on a launch pad high above the ground: without this Rynn dies in the fall and the
        # game returns to the title before the shot
        "DRAKAN_PLAYTEST_GOD": "1",
    }
    if "campaign" not in m:
        extra.update(DRAKAN_ARENA_FORCE=m["id"], DRAKAN_ARENA_PREVIEW_SHOT=str(shot), DRAKAN_ARENA_LOG="1")
    elif m["level"] in CUTSCENE_LEVELS:
        extra["DRAKAN_AUTOPRESS_STOP_AFTER_LOAD"] = "1"
        if m["level"] == OOTF_INTRO:
            extra["DRAKAN_OOTF_INTRO_MOVIE"] = "0"
    if a.maps_file:
        extra["DRAKAN_MP_MAPS"] = str(a.maps_file.resolve())
    env = game_env(out, exe.parent, recipe, a.timeout, extra)
    env.pop("DRAKAN_GHOST", None)
    # The packs are named explicitly, not through the junction the harness folder has to <src>/mods.
    mods = (a.src / "mods").resolve()
    if mods.is_dir():
        env["DRAKAN_MODS"] = str(mods)
    needs_mods = bool(m.get("pack"))
    log = out / "stdout_1.log"
    with log.open("wb") as f:
        p = subprocess.Popen([str(exe)], cwd=exe.parent, env=env, stdout=f, stderr=subprocess.STDOUT)
        t0 = time.monotonic()
        problem = ""
        while p.poll() is None:
            time.sleep(1)
            text = log.read_bytes().decode("latin-1")
            problem = run_problem(text, needs_mods, time.monotonic() - t0)
            if problem:
                break
            if shot.is_file() and time.monotonic() - t0 > 5:
                time.sleep(2)  # the writer finishes the file
                break
            if "no picture" in text or time.monotonic() - t0 > a.timeout + 30:
                break
        if p.poll() is None:
            p.terminate()
            try:
                p.wait(10)
            except subprocess.TimeoutExpired:
                p.kill()
    final_log = log.read_text(encoding="utf-8", errors="replace")
    problem = problem or run_problem(final_log, needs_mods, time.monotonic() - t0)
    for line in final_log.splitlines():
        if "preview shot" in line:
            print("   ", line.strip())
    if "campaign" in m and shot.is_file() and shot_level(final_log) != m["level"]:
        return None, "the requested campaign level was not active at capture"
    return (shot if shot.is_file() else None), problem


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=ROOT / "dist" / "DrakanPC" / "previews" / "maps")
    ap.add_argument("--maps", default="", help="arena ids or level names, comma separated (default: all)")
    ap.add_argument("--maps-file", type=Path, default=None, help="an extra mp_maps.ini (DRAKAN_MP_MAPS)")
    ap.add_argument("--no-mods", action="store_true", help="skip arenas and campaigns from <src>/mods")
    ap.add_argument("--only-mods", action="store_true", help="only the arenas of the enabled mod packs")
    ap.add_argument("--force", action="store_true", help="make the picture again even when one exists")
    ap.add_argument("--timeout", type=int, default=150, help="seconds per map")
    ap.add_argument("--exe", type=Path, default=ROOT / "build" / "final-game" / "bin" / "drakan.exe")
    ap.add_argument("--src", type=Path, default=ROOT / "dist" / "DrakanPC")
    a = ap.parse_args()

    maps = arenas((ROOT / "configs" / "mp_maps.ini").read_text(encoding="utf-8"))
    if a.maps_file:
        maps += arenas(a.maps_file.read_text(encoding="utf-8"))
    if a.only_mods:
        maps = []
    else:
        maps += [campaign_map(name, "d2") for name in LEVELS]
    if not a.no_mods:
        have = {m["id"] for m in maps}
        maps += [m for m in mod_maps(a.src, campaigns=not a.only_mods) if m["id"] not in have]
    if a.maps:
        want = {s.strip().lower() for s in a.maps.split(",") if s.strip()}
        maps = [m for m in maps if m["id"].lower() in want or m.get("name", "").lower() in want]
    todo = [m for m in maps if a.force or not (a.out / (safe_name(m.get("name", m["id"])) + ".png")).is_file()]
    if not todo:
        print(f"map pictures: all {len(maps)} present in {a.out}")
        return 0
    exe = prepare_folder(a.src, a.exe, ROOT / "build" / "mapstudio")
    failed = []
    packs_missing = False  # the mod packs did not load once: the other pack maps would fail the same way
    started = time.monotonic()
    for number, m in enumerate(todo, 1):
        name = m.get("name", m["id"])
        dest = a.out / (safe_name(name) + ".png")
        print(
            f"map picture {number}/{len(todo)}: {name} ({m['level']}), "
            f"{int((time.monotonic() - started) // 60)} min so far; the game opens and closes by itself",
            flush=True,
        )
        if packs_missing and m.get("pack"):
            print("    skipped: the mod packs did not load in the earlier run", flush=True)
            failed.append(name)
            continue
        campaign = "campaign" in m
        skip_top = CAMPAIGN_TOP if campaign and m["level"] not in CUTSCENE_LEVELS else 0
        for attempt in (1, 2):
            shot, problem = capture(m, a, exe, alternate=attempt > 1)
            if problem == LEVEL_NOT_INSTALLED and campaign and not a.maps:
                print(f"    skipped: {problem}", flush=True)
                break
            if shot:
                ok, why = make_picture(shot, dest, skip_top=skip_top, allow_dark=campaign)
            else:
                ok, why = False, problem or "no window shot"
            print(f"    attempt {attempt}: {'written ' + str(dest) if ok else 'rejected'} ({why})", flush=True)
            if ok:
                break
            if problem:  # a certain failure: a second run would end the same way
                packs_missing = packs_missing or problem == "the mod packs were not loaded"
                failed.append(name)
                break
        else:
            failed.append(name)
    if failed:
        print("map pictures missing (the menu draws the sketch): " + ", ".join(failed))
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
