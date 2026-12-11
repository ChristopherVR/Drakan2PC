"""Cross-compile or check the Android player using a configured or app-local Android SDK."""

import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from android_toolchain import executable, resolve_toolchain
from install_private_mods import ootf_save_stamp
from prepare_iso import prepared_region, read_verified_boot, region_profile

ROOT = Path(__file__).resolve().parents[2]
SOURCES = ROOT / "runtime/android"
ICON = ROOT / "ps2recomp/ps2xRuntime/src/res/drakan.ico"
NDK = "28.2.13676358"
CMAKE = "3.22.1"
BUILD_TOOLS = "35.0.0"
API = 35
CAMPAIGN_COVERS = {"d2": "d2-cover.png", "ootf": "ootf-cover.png"}


def run(*args):
    subprocess.run([str(arg) for arg in args], check=True)


def write_launcher_icon(path):
    # Reuse the same artwork as Windows without adding game assets or image dependencies to the kit.
    data = ICON.read_bytes()
    reserved, kind, count = struct.unpack_from("<HHH", data)
    if (reserved, kind) != (0, 1):
        raise ValueError("Expected a Windows icon for the Drakan launcher")
    for index in range(count):
        width, height, _, _, _, _, size, offset = struct.unpack_from("<BBBBHHII", data, 6 + 16 * index)
        # ICO encodes a 256-pixel dimension as zero.
        if (width, height) == (0, 0):
            png = data[offset : offset + size]
            if len(png) == size and png.startswith(b"\x89PNG\r\n\x1a\n"):
                path.parent.mkdir(parents=True)
                path.write_bytes(png)
                return
    raise ValueError("The Drakan icon has no 256 x 256 PNG frame")


def compile_launcher(work, sdk, java, region):
    platform = sdk / f"platforms/android-{API}/android.jar"
    build_tools = sdk / "build-tools" / BUILD_TOOLS
    classes = work / "classes"
    classes.mkdir()
    run(executable(java, "javac"), "--release", "11", "-cp", platform, "-d", classes, *sorted(SOURCES.glob("*.java")))
    run(
        executable(java, "java"),
        "-cp",
        build_tools / "lib/d8.jar",
        "com.android.tools.r8.D8",
        "--min-api",
        "26",
        "--lib",
        platform,
        "--output",
        work,
        *sorted(classes.rglob("*.class")),
    )
    aapt2 = executable(build_tools, "aapt2")
    res = work / "res"
    write_launcher_icon(res / "mipmap-nodpi/drakan_launcher.png")
    resources = work / "launcher-resources.zip"
    run(aapt2, "compile", "--dir", res, "-o", resources)
    application_id = [] if region == "pal" else ["--rename-manifest-package", f"org.drakanpc.game.{region}"]
    run(
        aapt2,
        "link",
        "-I",
        platform,
        "--manifest",
        SOURCES / "AndroidManifest.xml",
        *application_id,
        "-o",
        work / "unsigned.apk",
        resources,
    )


def abi_suffix(abi):
    # Preserve existing ARM64 build caches and signing keys on upgrade.
    return "" if abi == "arm64-v8a" else "-x86_64"


def package(work, scratch, sdk, java, iso, ootf_pack, abi):
    apk = scratch / "unsigned.apk"
    host = "windows-x86_64" if os.name == "nt" else "linux-x86_64"
    llvm = sdk / "ndk" / NDK / "toolchains/llvm/prebuilt" / host / "bin"
    library = scratch / "libdrakan.so"
    run(
        executable(llvm, "llvm-strip"),
        "--strip-debug",
        "-o",
        library,
        work / ("bin-android" + abi_suffix(abi)) / "libdrakan.so",
    )
    # APK tooling needs ZIP32, whose offsets and sizes are unsigned. Python starts using ZIP64 at 2 GiB.
    previous_limit = zipfile.ZIP64_LIMIT
    zipfile.ZIP64_LIMIT = (1 << 32) - 2
    try:
        with zipfile.ZipFile(apk, "a", compression=zipfile.ZIP_STORED, allowZip64=False) as archive:
            archive.write(library, f"lib/{abi}/libdrakan.so")
            archive.write(scratch / "classes.dex", "classes.dex")
            for campaign, cover in CAMPAIGN_COVERS.items():
                archive.write(ROOT / "scripts/buildtool/kit/art" / cover, f"assets/previews/campaign-{campaign}.png")
            for license_name in ("LICENSE.APACHE", "LICENSE.MIT"):
                archive.write(
                    ROOT / "third_party" / "wgpu-native" / license_name, f"assets/licenses/wgpu-native/{license_name}"
                )
            if ootf_pack is not None:
                build, revision = ootf_save_stamp(ootf_pack)
                with ootf_pack.open("rb") as stream:
                    pack_hash = hashlib.file_digest(stream, "sha256").hexdigest()
                archive.write(ootf_pack, "assets/ootf-levels.zip")
                archive.writestr(
                    "assets/ootf-levels.json", json.dumps({"sha256": pack_hash, "build": build, "revision": revision})
                )
            # Keeping the disc stored lets the game seek directly in the APK without extracting a second copy.
            archive.write(iso, "assets/game.iso")
    except zipfile.LargeZipFile as error:
        raise SystemExit(
            "The supplied disc and optional campaign pack exceed the size of a single Android APK."
        ) from error
    finally:
        zipfile.ZIP64_LIMIT = previous_limit
    tools = sdk / "build-tools" / BUILD_TOOLS
    aligned = scratch / "aligned.apk"
    run(executable(tools, "zipalign"), "-P", "16", "-f", "4", apk, aligned)
    keystore = work / "android-local.keystore"
    if not keystore.is_file():
        candidate = scratch / "local.keystore"
        run(
            executable(java, "keytool"),
            "-genkeypair",
            "-keystore",
            candidate,
            "-storepass",
            "android",
            "-keypass",
            "android",
            "-alias",
            "drakan-local",
            "-keyalg",
            "RSA",
            "-keysize",
            "2048",
            "-validity",
            "10000",
            "-dname",
            "CN=Drakan Local Build",
        )
        candidate.replace(keystore)
    signer = tools / "lib/apksigner.jar"
    signed = scratch / "signed.apk"
    run(
        executable(java, "java"),
        "-jar",
        signer,
        "sign",
        "--verity-enabled",
        "false",
        "--v4-signing-enabled",
        "false",
        "--ks",
        keystore,
        "--ks-pass",
        "pass:android",
        "--ks-key-alias",
        "drakan-local",
        "--out",
        signed,
        aligned,
    )
    run(executable(java, "java"), "-jar", signer, "verify", "--min-sdk-version", "26", signed)
    run(executable(tools, "zipalign"), "-c", "-P", "16", "4", signed)
    output = work / ("DrakanPC-arm64.apk" if abi == "arm64-v8a" else "DrakanPC-x86_64.apk")
    signed.replace(output)
    print(f"Private Android APK: {output}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--work-dir", type=Path, required=True)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--iso", type=Path, help="The original ISO used to generate this native build")
    mode.add_argument("--check", action="store_true", help="Compile the runtime and launcher without game data")
    mode.add_argument("--provision", action="store_true", help="Install or validate Android build prerequisites only")
    parser.add_argument("--ootf-pack", type=Path, help="Locally converted Order of the Flame pack for this private APK")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--abi", choices=("arm64-v8a", "x86_64"), default="arm64-v8a")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    suffix = abi_suffix(args.abi)
    work = args.work_dir.resolve()
    region, _ = region_profile()
    if args.iso:
        try:
            args.iso = args.iso.resolve(strict=True)
            iso_region, _, _ = read_verified_boot(args.iso)
            region, _ = prepared_region(work, iso_region)
        except (OSError, ValueError) as error:
            parser.error(str(error))
    if args.ootf_pack is not None:
        if not args.iso:
            parser.error("--ootf-pack requires --iso")
        args.ootf_pack = args.ootf_pack.resolve()
        try:
            ootf_save_stamp(args.ootf_pack)
        except ValueError as error:
            parser.error(str(error))
    try:
        sdk, java = resolve_toolchain(args.work_dir, API, BUILD_TOOLS, CMAKE, NDK)
    except KeyboardInterrupt:
        parser.exit(130, "Android tool setup cancelled. Rerun the builder to retry.\n")
    except (OSError, RuntimeError, ValueError) as error:
        parser.error(f"Android tool setup: {error}")
    if args.provision:
        print(f"Android build tools ready: {sdk}", flush=True)
        return
    cmake_bin = sdk / "cmake" / CMAKE / "bin"
    cmake = executable(cmake_bin, "cmake")
    ndk = sdk / "ndk" / NDK / "build/cmake/android.toolchain.cmake"
    build = work / ("runtime-build-android" + suffix)
    work.mkdir(parents=True, exist_ok=True)
    options = (
        ["-DDRAKAN_CHECK_RUNTIME_SOURCES=ON", "-DDRAKAN_BUILD_GAME=OFF", "-DPS2X_GENERATED_DIR="]
        if args.check
        else [
            "-DDRAKAN_BUILD_GAME=ON",
            "-DDRAKAN_CHECK_RUNTIME_SOURCES=OFF",
            f"-DPS2X_GENERATED_DIR={work / 'generated'}",
            f"-DPS2X_OUTPUT_DIR={work / ('bin-android' + suffix)}",
        ]
    )
    raylib = ROOT / "deps/raylib"
    if (raylib / "CMakeLists.txt").is_file():
        options.append(f"-DFETCHCONTENT_SOURCE_DIR_RAYLIB={raylib}")
    run(
        cmake,
        "-S",
        ROOT,
        "-B",
        build,
        "-G",
        "Ninja",
        f"-DCMAKE_MAKE_PROGRAM={executable(cmake_bin, 'ninja')}",
        f"-DCMAKE_TOOLCHAIN_FILE={ndk}",
        f"-DANDROID_ABI={args.abi}",
        "-DANDROID_PLATFORM=android-26",
        "-DANDROID_STL=c++_static",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DDRAKAN_GAME_REGION={region}",
        "-DPS2X_ENABLE_DEBUG_UI=OFF",
        "-DPS2X_ENABLE_AGRESSIVE_LOGS=OFF",
        "-DPS2X_ENABLE_RUNTIME_LOGS=OFF",
        "-DPS2X_ENABLE_SCCACHE=OFF",
        *options,
    )
    target = "drakan_runtime_check" if args.check else "ps2EntryRunner"
    run(cmake, "--build", build, "--target", target, "--parallel", args.jobs)
    with tempfile.TemporaryDirectory(prefix=".android-", dir=work) as temporary:
        scratch = Path(temporary)
        compile_launcher(scratch, sdk, java, region)
        if args.iso:
            package(work, scratch, sdk, java, args.iso, args.ootf_pack, args.abi)


if __name__ == "__main__":
    main()
