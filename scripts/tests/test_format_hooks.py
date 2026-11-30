"""Exercise the formatting hooks with Git and synthetic C/C++ files."""

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
UNFORMATTED = b"int value=1;\n"
FORMATTED = b"int value = 1;\n"


class FormattingHookTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        result = subprocess.run(
            [sys.executable, "-c", "from format_cpp import formatter_path; formatter_path()"],
            cwd=ROOT / "scripts",
            capture_output=True,
        )
        if result.returncode and b"is required. Run `python -m pip install -r requirements-dev.txt`" in result.stderr:
            raise unittest.SkipTest("The pinned clang-format is required for the hook integration tests")
        result.check_returncode()

    def setUp(self):
        folder = self.enterContext(tempfile.TemporaryDirectory())
        self.repo = Path(folder) / "repo with spaces"
        self.repo.mkdir()
        self.git("init")
        self.git("config", "core.hooksPath", ".git/hooks")
        self.git("config", "core.autocrlf", "false")
        self.git("config", "commit.gpgsign", "false")
        self.git("config", "user.name", "Formatting Hook Test")
        self.git("config", "user.email", "format-hook@example.invalid")
        self.write(".clang-format", b"BasedOnStyle: LLVM\n")

    def git(self, *args, check=True):
        return subprocess.run(["git", *args], cwd=self.repo, capture_output=True, text=True, check=check)

    def write(self, path, data):
        target = self.repo / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)

    def hook(self, event):
        payload = {"hook_event_name": event, "session_id": "test", "tool_use_id": "call", "cwd": str(self.repo)}
        result = subprocess.run(
            [sys.executable, str(ROOT / "scripts/agent_format_hook.py")],
            input=json.dumps(payload),
            capture_output=True,
            text=True,
            check=True,
        )
        self.assertEqual(result.stdout, "", result.stderr)

    def test_agent_formats_only_sources_changed_during_the_tool_call(self):
        self.write(".gitignore", b"/build/\n")
        self.write("runtime/edited.c", FORMATTED)
        self.write("runtime/unrelated.hpp", FORMATTED)
        self.git("add", ".")
        self.git("commit", "-m", "base")
        self.write("runtime/unrelated.hpp", UNFORMATTED)

        self.hook("PreToolUse")
        self.write("runtime/edited.c", UNFORMATTED)
        self.git("add", "runtime/edited.c")
        self.write("runtime/new file.cpp", UNFORMATTED)
        self.write("third_party/vendor.cpp", UNFORMATTED)
        self.write("build/generated.cpp", UNFORMATTED)
        self.hook("PostToolUse")

        for path in ("runtime/edited.c", "runtime/new file.cpp"):
            self.assertEqual((self.repo / path).read_bytes(), FORMATTED)
        for path in ("runtime/unrelated.hpp", "third_party/vendor.cpp", "build/generated.cpp"):
            self.assertEqual((self.repo / path).read_bytes(), UNFORMATTED)
        self.assertEqual(self.git("show", ":runtime/edited.c").stdout, UNFORMATTED.decode())

    def test_pre_push_rejects_a_bad_outgoing_revision_with_a_clean_checkout(self):
        for path in (".githooks/pre-push", "scripts/repository_guard.py", "scripts/format_cpp.py"):
            destination = self.repo / path
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / path, destination)
        self.git("config", "core.hooksPath", ".githooks")
        self.git("init", "--bare", str(self.repo.parent / "remote.git"))
        self.git("remote", "add", "origin", str(self.repo.parent / "remote.git"))
        self.write("runtime/edited.c", UNFORMATTED)
        self.git("add", ".")
        self.git("commit", "-m", "unformatted")
        malformed = self.git("rev-parse", "HEAD").stdout.strip()
        self.write("runtime/edited.c", FORMATTED)
        self.git("commit", "-am", "formatted")

        rejected = self.git("push", "origin", f"{malformed}:refs/heads/main", check=False)
        self.assertNotEqual(rejected.returncode, 0)
        self.assertIn("C/C++ formatting failed", rejected.stderr)
        self.assertIn("runtime/edited.c", rejected.stderr)
        self.assertEqual(self.git("ls-remote", "origin", "refs/heads/main").stdout, "")
        self.git("push", "origin", "HEAD:refs/heads/main")
