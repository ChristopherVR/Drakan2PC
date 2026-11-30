"""Check or apply the repository's C/C++ formatting rules with clang-format."""

import argparse
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
FORMATTER_VERSION = "19.1.7"
SOURCE_SUFFIXES = (".c", ".cc", ".cpp", ".h", ".hpp")
SOURCE_EXCLUDES = ("third_party/", "analysis/experiments/", "docs/proposals/")
CONFIG_NAMES = {".clang-format", "_clang-format", ".clang-format-ignore"}


def is_source(name: str) -> bool:
    return name.endswith(SOURCE_SUFFIXES) and not name.startswith(SOURCE_EXCLUDES)


def git(root: Path, *args: str) -> bytes:
    return subprocess.check_output(["git", *args], cwd=root)


def formatter_path() -> str:
    wheel = importlib.util.find_spec("clang_format")
    executable = "clang-format.exe" if os.name == "nt" else "clang-format"
    bundled = Path(wheel.origin).parent / "data" / "bin" / executable if wheel and wheel.origin else None
    for candidate in (
        str(bundled) if bundled and bundled.is_file() else None,
        shutil.which("clang-format-19"),
        shutil.which("clang-format"),
    ):
        if candidate:
            version = subprocess.run([candidate, "--version"], capture_output=True, text=True, check=True).stdout
            if re.search(rf"\bversion {re.escape(FORMATTER_VERSION)}\b", version):
                return candidate
    raise RuntimeError(
        f"clang-format {FORMATTER_VERSION} is required. Run `python -m pip install -r requirements-dev.txt`."
    )


def format_files(root: Path, files: list[str], *, check: bool) -> int:
    if not files:
        return 0
    formatter = formatter_path()
    options = ["--dry-run", "--Werror"] if check else ["-i", "--Werror"]
    result = 0
    for first in range(0, len(files), 75):
        batch = files[first : first + 75]
        result |= subprocess.run([formatter, *options, "--", *batch], cwd=root).returncode
    return int(result != 0)


def check_revision(root: Path, revision: str) -> int:
    # Use the outgoing tree's sources and clang-format configuration, even from a dirty checkout.
    with tempfile.TemporaryDirectory(prefix="drakan-format-") as directory, tempfile.TemporaryFile() as data:
        subprocess.run(["git", "archive", "--format=zip", "-0", revision], cwd=root, stdout=data, check=True)
        with zipfile.ZipFile(data) as archive:
            names = archive.namelist()
            files = [name for name in names if is_source(name)]
            configs = [name for name in names if PurePosixPath(name).name in CONFIG_NAMES and not name.endswith("/")]
            archive.extractall(directory, files + configs)
        return format_files(Path(directory), files, check=True)


def check_push(root: Path) -> int:
    updates = (line.split() for line in sys.stdin if line.strip())
    revisions = dict.fromkeys(revision for _, revision, _, _ in updates if revision.strip("0"))
    for revision in revisions:
        if check_revision(root, revision):
            print(f"Push rejected: C/C++ formatting failed for {revision[:12]}.", file=sys.stderr)
            print("Run `python scripts/format_cpp.py --fix`, then commit the formatting changes.", file=sys.stderr)
            return 1
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true", help="check all tracked C/C++ files")
    mode.add_argument("--fix", action="store_true", help="format all tracked C/C++ files")
    mode.add_argument("--pre-push", action="store_true", help="check outgoing revisions from Git's pre-push input")
    args = parser.parse_args()
    try:
        if args.pre_push:
            return check_push(ROOT)
        names = git(ROOT, "ls-files", "-z").decode().split("\0")
        return format_files(ROOT, [name for name in names if is_source(name)], check=args.check)
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
