"""Provision the Android build tools without changing system configuration."""

import contextlib
import hashlib
import os
import platform
import re
import shutil
import ssl
import stat
import subprocess
import tarfile
import tempfile
import urllib.error
import urllib.request
import zipfile
from pathlib import Path, PurePosixPath, PureWindowsPath

TEMURIN = "17.0.21.1_2"
TEMURIN_BASE = "https://github.com/adoptium/temurin17-binaries/releases/download/jdk-17.0.21.1%2B2/"
JDK = {
    "linux": ("tar.gz", "0b0ac5eab6db6abaec68c9913bcddb31321e5da411c45073d520d9c125e6f7b4"),
    "windows": ("zip", "eafba0944f777abdc74d5aad16049c9b5a1275b6ce99e2939ba9f7f3e6f08c87"),
}
# Google Android repository2-1.xml lists SHA-1 for these exact archives.
GOOGLE = {
    "linux": ("linux", "5fdcc763663eefb86a5b8879697aa6088b041e70"),
    "windows": ("win", "54a582f3bf73e04253602f2d1c80bd5868aac115"),
}
TOOLS_REV = "13114758"


def executable(path, name):
    return path / (name + (".exe" if os.name == "nt" else ""))


def jdk_ready(home):
    if not home or not all(executable(home / "bin", cmd).is_file() for cmd in ("java", "javac", "keytool")):
        return False
    try:
        out = subprocess.run(
            [executable(home / "bin", "javac"), "-version"],
            check=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            timeout=15,
        )
        version = re.search(r"\bjavac\s+(\d+)", out.stdout)
        return bool(version and int(version[1]) >= 17)
    except (OSError, subprocess.SubprocessError):
        return False


def package_files(api, build_tools, cmake, ndk):
    tools = Path("build-tools") / build_tools
    cmake_bin = Path("cmake") / cmake / "bin"
    return {
        f"platforms;android-{api}": (Path(f"platforms/android-{api}/android.jar"),),
        f"build-tools;{build_tools}": (
            executable(tools, "aapt2"),
            executable(tools, "zipalign"),
            tools / "lib/d8.jar",
            tools / "lib/apksigner.jar",
        ),
        f"cmake;{cmake}": (executable(cmake_bin, "cmake"), executable(cmake_bin, "ninja")),
        f"ndk;{ndk}": (Path(f"ndk/{ndk}/build/cmake/android.toolchain.cmake"),),
        "platform-tools": (executable(Path("platform-tools"), "adb"),),
    }


def missing_packages(sdk, packages):
    return [name for name, files in packages.items() if not all((sdk / file).is_file() for file in files)]


def safe_member(name):
    posix, windows = PurePosixPath(name), PureWindowsPath(name)
    if (
        posix.is_absolute()
        or windows.drive
        or windows.root
        or "\\" in name
        or any(part == ".." or ":" in part for part in posix.parts)
    ):
        raise ValueError(f"Unsafe tool archive entry: {name}")
    return posix


def unpack(archive, destination, archive_type):
    if archive_type == "zip":
        with zipfile.ZipFile(archive) as bundle:
            for item in bundle.infolist():
                filename = safe_member(item.filename)
                mode = item.external_attr >> 16
                if stat.S_ISLNK(mode):
                    raise ValueError(f"Unexpected link in tool archive: {item.filename}")
                if item.is_dir():
                    (destination / filename).mkdir(parents=True, exist_ok=True)
                else:
                    target = destination / filename
                    target.parent.mkdir(parents=True, exist_ok=True)
                    with bundle.open(item) as source, target.open("xb") as output:
                        shutil.copyfileobj(source, output)
                    if mode & 0o111:
                        target.chmod(0o755)
    else:
        with tarfile.open(archive, "r:gz") as bundle:
            for item in bundle:
                safe_member(item.name)
                if not (item.isfile() or item.isdir() or item.issym() or item.islnk()):
                    raise ValueError(f"Unexpected special entry in tool archive: {item.name}")
                # Python's data filter validates the resolved member and link target
                # against the extraction root, including previously extracted links.
                bundle.extract(item, destination, filter="data")


def download_archive(url, archive):
    try:
        with urllib.request.urlopen(url, timeout=60) as source, archive.open("wb") as output:
            shutil.copyfileobj(source, output)
    except urllib.error.URLError as error:
        if platform.system() != "Windows" or not isinstance(error.reason, ssl.SSLCertVerificationError):
            raise
        windows = Path(os.environ.get("SystemRoot", ""))
        curl = windows / "System32" / "curl.exe"
        if not windows.is_absolute() or not curl.is_file():
            raise
        # The Windows curl uses the OS trust store, which may include a managed root
        # unavailable to embedded Python. Always verify the pinned archive afterward.
        subprocess.run(
            [
                curl,
                "--disable",
                "--fail",
                "--location",
                "--proto",
                "=https",
                "--proto-redir",
                "=https",
                "--connect-timeout",
                "60",
                "--max-time",
                "1800",
                "--output",
                archive,
                url,
            ],
            check=True,
        )


def extended_windows_path(path):
    value = str(path)
    if value.startswith("\\\\?\\"):
        return value
    if value.startswith("\\\\"):
        return "\\\\?\\UNC\\" + value[2:]
    return "\\\\?\\" + value


def download_tree(url, expected, kind, target, expected_file):
    if (target / expected_file).is_file():
        return
    if target.exists():
        raise RuntimeError(f"Incomplete tool cache at {target}; rename or remove it before retrying.")
    target.parent.mkdir(parents=True, exist_ok=True)
    print(f"Downloading Android build tool from {url}", flush=True)
    # Preserve the app's normal absolute paths outside this Python-only extraction.
    # Android's nested JAR paths can exceed MAX_PATH even in a short tool cache.
    stage_parent = Path(extended_windows_path(target.parent)) if os.name == "nt" else target.parent
    with tempfile.TemporaryDirectory(prefix=".provision-", dir=stage_parent) as temp:
        temp = Path(temp)
        archive = temp / "archive"
        try:
            # curl.exe receives a short ordinary filename; only Python needs the
            # extended namespace while creating/cleaning nested extraction paths.
            download_archive(url, target.parent / temp.name / archive.name)
        except subprocess.CalledProcessError as error:
            raise RuntimeError(f"Windows trust-store download failed (exit {error.returncode}): {url}") from error
        with archive.open("rb") as source:
            actual = hashlib.file_digest(source, "sha256" if len(expected) == 64 else "sha1").hexdigest()
        if actual != expected:
            raise RuntimeError(f"Checksum mismatch for {url}; downloaded archive was discarded.")
        unpack(archive, temp / "contents", kind)
        roots = list((temp / "contents").iterdir())
        if len(roots) != 1 or not (roots[0] / expected_file).is_file():
            raise RuntimeError(f"Unexpected tool archive layout: {url}")
        roots[0].rename(extended_windows_path(target) if os.name == "nt" else target)


@contextlib.contextmanager
def setup_lock(root):
    root.mkdir(parents=True, exist_ok=True)
    lock = root / ".setup-lock"
    try:
        lock.mkdir()
    except FileExistsError as error:
        raise RuntimeError(
            f"Android tool setup is already running; if it was interrupted remove {lock} and retry."
        ) from error
    try:
        yield
    finally:
        lock.rmdir()


def cache_directory(work, system):
    local = Path(str(Path(work).resolve()) + "-toolchain")
    if system != "windows" or len(str(local)) <= 94:
        return local
    appdata = os.environ.get("LOCALAPPDATA")
    if appdata and Path(appdata).is_absolute():
        alternative = Path(appdata).resolve() / "DrakanPC" / "android-toolchain"
        if len(str(alternative)) <= 94:
            return alternative
    raise RuntimeError(
        "Android tool setup needs a shorter Windows path for the SDK. "
        "Choose a shorter Drakan Builder installation folder (for example C:/DrakanPC) and retry."
    )


def resolve_toolchain(work, api, build_tools, cmake, ndk):
    packages = package_files(api, build_tools, cmake, ndk)
    java_env = os.environ.get("JAVA_HOME")
    configured_java = Path(java_env).resolve() if java_env else None
    configured_sdks = [
        Path(os.environ[key]).resolve() for key in ("ANDROID_HOME", "ANDROID_SDK_ROOT") if os.environ.get(key)
    ]
    configured_sdk = next((sdk for sdk in configured_sdks if not missing_packages(sdk, packages)), None)
    java_path = shutil.which("javac")
    path_java = Path(java_path).resolve().parent.parent if java_path else None
    java_home = next((candidate for candidate in (configured_java, path_java) if jdk_ready(candidate)), None)
    if java_home and configured_sdk:
        return configured_sdk, java_home / "bin"
    system = platform.system().lower()
    if platform.machine().lower() not in {"x86_64", "amd64"} or system not in JDK:
        raise RuntimeError("Automatic Android setup requires an x64 Windows or Linux PC.")
    local = cache_directory(work, system)
    sdk = configured_sdk or local / "sdk"
    local_java = local / f"temurin-{TEMURIN}"
    with setup_lock(local):
        if not java_home:
            kind, checksum = JDK[system]
            download_tree(
                TEMURIN_BASE + f"OpenJDK17U-jdk_x64_{system}_hotspot_{TEMURIN}.{kind}",
                checksum,
                kind,
                local_java,
                executable(Path("bin"), "javac"),
            )
            if not jdk_ready(local_java):
                raise RuntimeError("The downloaded JDK 17 cannot run on this PC.")
            java_home = local_java
        pending = missing_packages(sdk, packages)
        if pending:
            suffix, checksum = GOOGLE[system]
            sdk_manager = sdk / "cmdline-tools" / TOOLS_REV
            jar = Path("lib/sdkmanager-classpath.jar")
            download_tree(
                f"https://dl.google.com/android/repository/commandlinetools-{suffix}-{TOOLS_REV}_latest.zip",
                checksum,
                "zip",
                sdk_manager,
                jar,
            )
            env = {
                **os.environ,
                "JAVA_HOME": str(java_home),
                "ANDROID_HOME": str(sdk),
                "ANDROID_SDK_ROOT": str(sdk),
                "ANDROID_USER_HOME": str(local / "user"),
            }
            # Java directly avoids invoking a Windows batch file through the shell, and stdin
            # remains attached for the Google license prompt. Never pipe a blanket “yes”.
            command = [
                executable(java_home / "bin", "java"),
                "-Dcom.android.sdklib.toolsdir=" + str(sdk_manager),
                "-cp",
                sdk_manager / jar,
                "com.android.sdklib.tool.sdkmanager.SdkManagerCli",
                f"--sdk_root={sdk}",
            ]
            print("Android SDK setup requires reviewing any Google license prompts in this window.", flush=True)
            try:
                subprocess.run([*command, *pending], env=env, check=True)
            except subprocess.CalledProcessError as error:
                raise RuntimeError(
                    "Android SDK package setup did not finish. Review Google license prompts and the SDK error above, then retry."
                ) from error
            if missing := missing_packages(sdk, packages):
                raise RuntimeError(
                    "Android SDK packages not installed (license declined, input unavailable, or download failed): "
                    + ", ".join(missing)
                )
    return sdk, java_home / "bin"
