"""Format C/C++ files changed by a Claude Code or Codex tool call."""

import hashlib
import json
import subprocess
import sys
from pathlib import Path

from format_cpp import SOURCE_SUFFIXES, format_files, git, is_source


def dirty_sources(root: Path) -> dict[str, str]:
    status = git(
        root,
        "--no-optional-locks",
        "status",
        "--porcelain=v1",
        "--no-renames",
        "-z",
        "-uall",
        "--",
        *(f"*{suffix}" for suffix in SOURCE_SUFFIXES),
    )
    fingerprints = {}
    for entry in status.decode().split("\0"):
        name = entry[3:]
        if not is_source(name):
            continue
        source = root / name
        if source.is_symlink() or not source.is_file() or not source.resolve().is_relative_to(root):
            continue
        with source.open("rb") as stream:
            fingerprints[name] = hashlib.file_digest(stream, "sha256").hexdigest()
    return fingerprints


def run_hook(hook: dict) -> None:
    tool_use_id = hook.get("tool_use_id")
    if not tool_use_id:
        return
    cwd = Path(hook["cwd"])
    root = Path(git(cwd, "rev-parse", "--show-toplevel").decode().rstrip("\r\n")).resolve()
    git_dir = Path(git(root, "rev-parse", "--absolute-git-dir").decode().rstrip("\r\n"))
    key = hashlib.sha256(f"{hook['session_id']}\0{tool_use_id}".encode()).hexdigest()
    snapshot = git_dir / "agent-format" / key
    if hook["hook_event_name"] == "PreToolUse":
        snapshot.parent.mkdir(exist_ok=True)
        snapshot.write_text(json.dumps(dirty_sources(root)), encoding="utf-8")
        return
    if not snapshot.is_file():
        return
    before = json.loads(snapshot.read_text(encoding="utf-8"))
    snapshot.unlink(missing_ok=True)
    changed = [name for name, content in dirty_sources(root).items() if content != before.get(name)]
    if format_files(root, changed, check=False):
        raise RuntimeError("clang-format could not format C/C++ files changed by this tool call.")


def main() -> None:
    try:
        run_hook(json.load(sys.stdin))
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print(json.dumps({"systemMessage": f"C/C++ formatting hook: {error}"}))


if __name__ == "__main__":
    main()
