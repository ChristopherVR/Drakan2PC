"""Bootstrap public Linux tools, then use the canonical ISO build recipe."""

import argparse
import ctypes.util
import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

from apply_defaults import apply_file, update_checks_enabled
from drakan_update_linux import builder_release_status
from extras import ExtrasError, python_has_modules, verify_source
from linux_appimage import package as package_appimage

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def run(args, **kwargs):
    subprocess.run([str(arg) for arg in args], check=True, **kwargs)


def download(url, path, digest):
    if path.is_file() and hashlib.sha256(path.read_bytes()).hexdigest() == digest:
        return
    print(f"Downloading public tool: {url}", flush=True)
    with tempfile.TemporaryDirectory(dir=path.parent) as directory:
        candidate = Path(directory) / path.name
        urllib.request.urlretrieve(url, candidate)
        if hashlib.sha256(candidate.read_bytes()).hexdigest() != digest:
            raise RuntimeError(f"Tool archive checksum mismatch: {path}")
        candidate.replace(path)


def extract(archive, destination):
    destination.mkdir(parents=True, exist_ok=True)
    root = destination.resolve()
    with tarfile.open(archive) as source:
        for member in source:
            target = (root / member.name).resolve()
            if not target.is_relative_to(root) or member.isdev() or member.isfifo():
                raise ValueError("Unsafe public tool archive member")
            if member.issym() or member.islnk():
                link = (target.parent if member.issym() else root) / member.linkname
                if not link.resolve().is_relative_to(root):
                    raise ValueError("Unsafe public tool archive link")
            source.extract(member, root)


def dependencies(web, *, allow_install=True):
    commands = ["git", "gcc", "g++", "clang", "ld.lld", "cmake", "ninja", "make", "pkg-config"]
    modules = (
        []
        if web
        else [
            "alsa",
            "libavcodec",
            "libavformat",
            "libavutil",
            "libswscale",
            "libswresample",
            "x11",
            "xrandr",
            "xi",
            "xcursor",
            "xinerama",
            "gl",
        ]
    )
    missing = any(not shutil.which(command) for command in commands)
    if not missing and modules:
        missing = subprocess.run(["pkg-config", "--exists", *modules]).returncode != 0
    if not missing:
        # A pre-existing compiler does not guarantee PowerShell's runtime
        # libraries, or the ALSA plugin used by WSLg, are installed.
        missing = any(not ctypes.util.find_library(name) for name in ("icuuc", "ssl", "z"))
    if not missing and not web and os.environ.get("PULSE_SERVER") and shutil.which("dpkg-query"):
        probe = subprocess.run(
            ["dpkg-query", "-W", "-f=${db:Status-Status}", "libasound2-plugins:amd64"],
            capture_output=True,
            text=True,
        )
        missing = probe.returncode != 0 or probe.stdout != "installed"
    if not missing:
        return
    if not allow_install:
        raise RuntimeError("Build dependencies are missing. Run the Linux bootstrap in a terminal to install them.")
    if not shutil.which("apt-get"):
        raise RuntimeError("Automatic dependency setup supports Debian/Ubuntu. See BUILDING.md for other systems.")
    prefix = [] if os.geteuid() == 0 else ["sudo"]
    packages = [
        "build-essential",
        "clang",
        "lld",
        "cmake",
        "ninja-build",
        "git",
        "pkg-config",
        "ca-certificates",
        "libicu-dev",
        "libssl-dev",
        "zlib1g-dev",
    ]
    if not web:
        packages += [
            "libasound2-dev",
            "libasound2-plugins",
            "libavcodec-dev",
            "libavformat-dev",
            "libavutil-dev",
            "libswscale-dev",
            "libswresample-dev",
            "libx11-dev",
            "libxrandr-dev",
            "libxi-dev",
            "libxcursor-dev",
            "libxinerama-dev",
            "libgl1-mesa-dev",
        ]
    print("Installing public build dependencies through the system package manager.", flush=True)
    run([*prefix, "apt-get", "update"])
    run([*prefix, "apt-get", "install", "-y", *packages])


def node_supported(node):
    if not node:
        return False
    try:
        version = subprocess.check_output([node, "--version"], text=True, timeout=3, stderr=subprocess.DEVNULL)
        major, minor, _ = map(int, version.strip().removeprefix("v").split("."))
    except (OSError, ValueError, subprocess.SubprocessError):
        return False
    return (major, minor) >= (22, 18) and not (23, 0) <= (major, minor) < (23, 6)


def pinned_python(cache, spec):
    python = cache / "python" / f"cpython-{spec['version']}-linux-x86_64-gnu/bin/python3.12"
    if python.is_file():
        return python
    uv = cache / "uv/uv-x86_64-unknown-linux-gnu/uv"
    if not uv.is_file():
        archive = cache / "uv.tar.gz"
        download(
            f"https://github.com/astral-sh/uv/releases/download/{spec['uv_version']}/uv-x86_64-unknown-linux-gnu.tar.gz",
            archive,
            spec["uv_sha256"],
        )
        extract(archive, cache / "uv")
    run([uv, "python", "install", spec["version"], "--install-dir", cache / "python"])
    return python.resolve(strict=True)


def tools(cache):
    cache.mkdir(parents=True, exist_ok=True)
    lock = json.loads((HERE / "web-toolchain.lock.json").read_text())
    python = sys.executable
    if sys.version_info < (3, 11):  # noqa: UP036 - bootstrap also runs on Ubuntu 22.04 Python 3.10
        python = pinned_python(cache, lock["linux_python"])
    pwsh = shutil.which("pwsh")
    if not pwsh:
        spec = lock["powershell"]
        folder = cache / f"powershell-{spec['version']}"
        pwsh = folder / "pwsh"
        if not pwsh.is_file():
            archive = cache / f"powershell-{spec['version']}.tar.gz"
            download(
                f"https://github.com/PowerShell/PowerShell/releases/download/v{spec['version']}/powershell-{spec['version']}-linux-x64.tar.gz",
                archive,
                spec["sha256"],
            )
            extract(archive, folder)
            pwsh.chmod(0o755)
    node = shutil.which("node")
    if not node_supported(node):
        spec = lock["node"]
        distribution = f"node-v{spec['version']}-linux-x64"
        node = cache / distribution / "bin/node"
        if not node_supported(node):
            archive = cache / f"{distribution}.tar.xz"
            download(f"https://nodejs.org/dist/v{spec['version']}/{archive.name}", archive, spec["sha256"])
            extract(archive, cache)
            node.chmod(0o755)
            if not node_supported(node):
                raise RuntimeError(f"Could not run the downloaded Node.js at {node}")
    return pwsh, python, node


def disc_region(python, iso):
    """pal or usa, from the disc's SYSTEM.CNF (prepare_iso.py needs Python 3.11, so it runs on the bootstrap's)."""
    command = [str(python), "-I", str(HERE / "prepare_iso.py"), "--detect", "--iso", str(iso)]
    return subprocess.run(command, check=True, capture_output=True, text=True).stdout.strip()


def path_answer(prompt):
    try:
        answer = input(prompt).strip()
    except EOFError:
        return None
    if len(answer) >= 2 and answer[0] in "\"'" and answer[-1] == answer[0]:
        answer = answer[1:-1]
    return Path(answer).expanduser() if answer else None


def prompt_iso():
    while path := path_answer("Path to your Drakan: The Ancients' Gates ISO (PAL or USA): "):
        if path.is_file() and os.access(path, os.R_OK):
            return path
        print(f"Choose a readable ISO file. Could not open {path}.")
    return None


def prompt_campaign():
    while source := path_answer("Order of the Flame install folder or disc image (Enter to skip): "):
        try:
            verify_source(source)
        except (ExtrasError, OSError, zipfile.BadZipFile) as error:
            print(error)
        else:
            return source
    return None


def prompt_hd():
    while True:
        try:
            answer = input("Generate HD textures after the build? Requires Vulkan and may take a while. [y/N] ").strip()
        except EOFError:
            return False
        answer = answer.lower()
        if answer in {"yes", "y", "", "no", "n"}:
            return answer in {"yes", "y"}
        print("Enter yes or no.")


def configure_textures(play, source, *, enable=False):
    value = str(source)
    if any(mark in value for mark in (";", "\n", "\r")):
        raise ValueError("The texture folder path cannot contain a semicolon or newline.")
    play.mkdir(parents=True, exist_ok=True)
    ini = play / "drakan.ini"
    if not ini.exists():
        ini.touch(exist_ok=True)
    apply_file(ini, "texture_dir", value, section="video")
    if enable:
        apply_file(ini, "hd_textures", "1", section="video")


def optional_extras(args, iso, work, play, python, node, env, cache):
    extras = HERE / "extras.py"
    installer = HERE / "install_private_mods.py"
    generate_hd = args.hd_textures == "on"
    pack_name = "ootf-levels.zip"
    pack = play / "mods" / pack_name
    if args.ootf_source:
        campaign_work = work / ("ootf-appimage" if args.appimage else "ootf-linux")
        campaign = [
            python,
            extras,
            "ootf",
            "--iso",
            iso,
            "--source",
            args.ootf_source,
            "--node",
            node,
            "--play",
            play,
            "--work",
            campaign_work,
        ]
        if generate_hd:
            campaign += ["--hd"]
        try:
            run(campaign, cwd=ROOT, env=env)
            # AppRun normally seeds this on first launch. Keep the same default when creating mods.ini here.
            motion = work / "bin-linux/mods/drakan-character-motion.zip"
            if args.appimage and not (play / "mods/mods.ini").exists() and motion.is_file():
                run(
                    [
                        python,
                        installer,
                        "--source",
                        motion,
                        "--target",
                        play / "mods",
                        "--activate",
                        "drakan-character-motion",
                    ],
                    cwd=ROOT,
                    env=env,
                )
            converted = campaign_work / "mods" / pack_name
            run(
                [python, installer, "--source", converted, "--target", play / "mods", "--activate", "ootf-levels"],
                cwd=ROOT,
                env=env,
            )
            pack = converted
            print("Order of the Flame is ready under Switch Campaigns.", flush=True)
        except (OSError, subprocess.CalledProcessError) as error:
            detail = "See the output above." if isinstance(error, subprocess.CalledProcessError) else str(error)
            print(f"Order of the Flame setup stopped. {detail} Run the builder again to retry.", file=sys.stderr)
    if generate_hd:
        try:
            hd_python = python
            if (
                python == sys.executable
                and sys.implementation.cache_tag != "cpython-312"
                and not python_has_modules(python)
            ):
                lock = json.loads((HERE / "web-toolchain.lock.json").read_text())
                hd_python = pinned_python(cache, lock["linux_python"])
            hd_work = work / ("hdpack-appimage" if args.appimage else "hdpack-linux")
            hd = [hd_python, extras, "hd", "--iso", iso, "--play", play, "--work", hd_work]
            if pack.is_file():
                hd += ["--ootf-pack", pack]
            run(hd, cwd=ROOT, env=env)
            configure_textures(play, play / "textures" if args.appimage else Path("textures"), enable=True)
        except (OSError, RuntimeError, ValueError, subprocess.CalledProcessError) as error:
            detail = "See the output above." if isinstance(error, subprocess.CalledProcessError) else str(error)
            print(f"HD texture generation stopped. {detail} Run the builder again to resume.", file=sys.stderr)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", nargs="?", type=Path, help="PAL or USA ISO (asked for in an interactive terminal)")
    target = parser.add_mutually_exclusive_group()
    target.add_argument("--web", action="store_true", help="Build the private browser player")
    target.add_argument("--appimage", action="store_true", help="Package the native build as a private AppImage")
    parser.add_argument("--work-dir", type=Path, help="Build directory (defaults to a directory for the detected disc)")
    parser.add_argument("--play-dir", type=Path, help="Optional location of the playable game")
    parser.add_argument("--texture-dir", type=Path, help="Optional shared HD texture pack")
    parser.add_argument("--ootf-source", help="Order of the Flame install, disc image or archive, or 'none' to skip")
    parser.add_argument("--hd-textures", choices=("auto", "on"), help="Reuse existing textures or generate the HD pack")
    parser.add_argument("--non-interactive", action="store_true", help="Use supplied options and skip setup questions")
    parser.add_argument("--jobs", type=int, choices=range(1, 17), default=2)
    parser.add_argument("--tool-cache", type=Path, default=ROOT / "build/tools", help=argparse.SUPPRESS)
    parser.add_argument("--installed-release", help=argparse.SUPPRESS)
    args = parser.parse_args(argv)
    if sys.platform != "linux" or platform.machine() not in ("x86_64", "AMD64"):
        parser.error("This bootstrap supports x86-64 Linux, including WSL.")
    if args.installed_release and (args.web or args.appimage or not args.play_dir):
        parser.error("An automatic update needs the existing native play folder.")
    if args.appimage and args.play_dir:
        parser.error("--appimage uses its own data folder and does not take --play-dir.")
    if args.texture_dir and args.hd_textures == "on":
        parser.error("Use --texture-dir to reuse a pack or --hd-textures on to generate one.")
    if (args.web or args.installed_release) and (args.hd_textures == "on" or args.ootf_source not in (None, "none")):
        parser.error("Generating extras is supported for native Linux and AppImage builds.")

    interactive = sys.stdin.isatty() and not (args.non_interactive or args.installed_release)
    iso = args.iso or (prompt_iso() if interactive else None)
    if iso is None:
        parser.error("Choose a Drakan ISO to build the game.")
    iso = iso.expanduser().resolve()
    if not iso.is_file() or not os.access(iso, os.R_OK):
        parser.error(f"The ISO must be a readable file: {iso}")
    cache = args.tool_cache.resolve()
    pwsh, python, node = tools(cache)
    try:
        region = disc_region(python, iso)
    except subprocess.CalledProcessError as error:
        parser.error((error.stderr or "Could not read the ISO.").strip())
    if args.web and region != "pal":
        parser.error(
            "The browser build needs the PAL release (SCES-500.06). USA discs work with native Linux and AppImage builds."
        )
    if region != "pal" and args.ootf_source not in (None, "", "none"):
        print(
            "Order of the Flame packs currently require the PAL disc. Continuing with The Ancients' Gates.",
            file=sys.stderr,
        )
        args.ootf_source = "none"
    if interactive and not args.web:
        if region == "pal" and args.ootf_source is None:
            args.ootf_source = prompt_campaign()
        if args.hd_textures is None and args.texture_dir is None and prompt_hd():
            args.hd_textures = "on"
    # Prompted sources have already passed the same check, and are Paths here.
    if isinstance(args.ootf_source, str):
        source = Path(args.ootf_source).expanduser().resolve() if args.ootf_source not in ("", "none") else None
        args.ootf_source = None
        if source:
            try:
                verify_source(source)
            except (ExtrasError, OSError, zipfile.BadZipFile) as error:
                print(f"Skipping Order of the Flame: {error}", file=sys.stderr)
            else:
                args.ootf_source = source
    if args.ootf_source:
        args.ootf_source = Path(args.ootf_source).expanduser().resolve()
    if args.texture_dir:
        args.texture_dir = args.texture_dir.expanduser().resolve()
        if not args.texture_dir.is_dir():
            parser.error(f"The HD texture folder does not exist: {args.texture_dir}")
        if args.appimage and not any(
            re.fullmatch(r"[0-9a-f]{16}\.(png|dds)", path.name, re.I) and path.is_file() and path.stat().st_size
            for path in args.texture_dir.iterdir()
        ):
            parser.error(f"The HD texture folder has no pack images: {args.texture_dir}")
    region_suffix = "" if region == "pal" else f"-{region}"
    work = (args.work_dir or ROOT / f"build/final-game{region_suffix}").expanduser().resolve()
    play = (args.play_dir or ROOT / f"dist/DrakanPC{region_suffix}-linux").expanduser().resolve()
    if args.appimage:
        play = (
            Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share") / f"drakanpc/appimage{region_suffix}"
        ).resolve()
    if (
        not args.installed_release
        and not args.web
        and not args.appimage
        and update_checks_enabled(play)
        and (status := builder_release_status(ROOT))
    ):
        messages = json.loads((HERE / "build-messages.json").read_text(encoding="utf-8"))
        message = messages[f"builder_release_{status['state']}"]["en"]
        label = messages["builder_release"]["en"]
        print(f"{label}: " + message.format(status["installed"], status["latest"], status["url"]), flush=True)
    dependencies(args.web, allow_install=not args.installed_release)
    command = [
        pwsh,
        "-NoProfile",
        "-File",
        HERE / "Build-LocalGame.ps1",
        "-IsoPath",
        iso,
        "-WorkDir",
        work,
        "-TargetPlatform",
        "web" if args.web else "linux",
        "-Jobs",
        args.jobs,
        "-Python",
        python,
    ]
    if (work / "local-input.json").is_file():
        command += ["-Incremental"]
    if args.appimage:
        command += ["-NoDist"]
    if args.texture_dir and not args.appimage:
        command += ["-TextureDirectory", args.texture_dir]
    if args.play_dir:
        command += ["-DistDirectory", play]
    if args.installed_release:
        command += ["-TransactionalUpdate", "-ExpectedInstalledRelease", args.installed_release]
    env = dict(os.environ)
    env["PATH"] = os.pathsep.join([str(Path(node).absolute().parent), str(Path(python).parent), env.get("PATH", "")])
    if not args.web:
        env.setdefault("CC", "clang")
        env.setdefault("CXX", "clang++")
    run(command, cwd=ROOT, env=env)
    if args.appimage:
        spec = json.loads((HERE / "web-toolchain.lock.json").read_text())["appimagetool"]
        tool = cache / f"appimagetool-{spec['version']}-x86_64.AppImage"
        download(spec["url"], tool, spec["sha256"])
        tool.chmod(0o755)
        output = work / f"DrakanPC{region_suffix}-x86_64.AppImage"
        package_appimage(work / "bin-linux", output, tool, region=region)
        print(f"Private AppImage: {output}", flush=True)
        if args.texture_dir:
            configure_textures(play, args.texture_dir)
    if args.ootf_source or args.hd_textures == "on":
        optional_extras(args, iso, work, play, python, node, env, cache)


if __name__ == "__main__":
    main()
