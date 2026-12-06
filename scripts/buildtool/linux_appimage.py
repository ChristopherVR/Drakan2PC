"""Package the private output of the native Linux builder as an AppImage."""

import os
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DESKTOP_ENTRY = """[Desktop Entry]
Name=Drakan PC
Exec=AppRun %f
Icon=drakan
Type=Application
Categories=Game;
Terminal=true
"""


def write_icon(target: Path) -> None:
    ico = (ROOT / "ps2recomp/ps2xRuntime/src/res/drakan.ico").read_bytes()
    count = struct.unpack_from("<H", ico, 4)[0]
    entries = [struct.unpack_from("<BBBBHHII", ico, 6 + 16 * i) for i in range(count)]
    _, _, _, _, _, _, size, offset = max(entries, key=lambda entry: (entry[0] or 256) * (entry[1] or 256))
    png = ico[offset : offset + size]
    if not png.startswith(b"\x89PNG\r\n\x1a\n"):
        raise ValueError("The Drakan icon's largest image must be PNG")
    target.write_bytes(png)


def stage_appdir(play: Path, generated: Path, appdir: Path) -> None:
    appdir.mkdir()
    shutil.copy2(play / "drakan", appdir / "drakan")
    # Include the renderer library when this build links it.
    if (play / "libwgpu_native.so").is_file():
        shutil.copy2(play / "libwgpu_native.so", appdir / "libwgpu_native.so")
        licenses = appdir / "licenses/wgpu-native"
        licenses.mkdir(parents=True)
        for name in ("LICENSE.APACHE", "LICENSE.MIT"):
            shutil.copy2(ROOT / "third_party/wgpu-native" / name, licenses / name)
    # Copy only generated resources. The deployed folder can contain user files.
    if (generated / "previews").is_dir():
        shutil.copytree(generated / "previews", appdir / "previews")
    character_motion = generated / "mods/drakan-character-motion.zip"
    if character_motion.is_file():
        (appdir / "mods").mkdir()
        shutil.copy2(character_motion, appdir / "mods" / character_motion.name)
        (appdir / "mods/mods.ini").write_text("[mods]\ndrakan-character-motion = on\n", encoding="utf-8")
    shutil.copy2(ROOT / "configs/mp_maps.ini", appdir / "mp_maps.ini")
    launcher = appdir / "AppRun"
    shutil.copyfile(ROOT / "scripts/launchers/AppRun-Drakan.sh", launcher)
    launcher.chmod(0o755)
    (appdir / "drakan.desktop").write_text(DESKTOP_ENTRY, encoding="utf-8")
    write_icon(appdir / "drakan.png")


def package(play: Path, generated: Path, output: Path, tool: Path) -> None:
    with tempfile.TemporaryDirectory(prefix=".appimage-", dir=output.parent) as directory:
        scratch = Path(directory)
        appdir = scratch / "DrakanPC.AppDir"
        stage_appdir(play, generated, appdir)
        # Use the runtime from the checksum-pinned tool instead of fetching a moving runtime release.
        offset = int(subprocess.check_output([tool, "--appimage-offset"], text=True))
        image = tool.read_bytes()
        if offset <= 0 or image[offset : offset + 4] != b"hsqs":
            raise ValueError("Could not locate the pinned AppImage runtime")
        runtime = scratch / "runtime-x86_64"
        runtime.write_bytes(image[:offset])
        candidate = scratch / output.name
        subprocess.run(
            [tool, "--appimage-extract-and-run", "--no-appstream", "--runtime-file", runtime, appdir, candidate],
            env={**os.environ, "ARCH": "x86_64", "TMPDIR": str(scratch)},
            check=True,
        )
        candidate.replace(output)
