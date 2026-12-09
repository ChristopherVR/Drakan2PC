"""fetch_formats.py with synthetic source trees and archives; no network."""

import importlib.util
import io
import json
import tarfile
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("fetch_formats", ROOT / "scripts/buildtool/fetch_formats.py")
fetch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fetch)

COMMIT = "a" * 40
PINNED = "b" * 40


def tarball(entries, top="drakan-formats-" + PINNED):
    data = io.BytesIO()
    with tarfile.open(fileobj=data, mode="w:gz") as archive:
        for name, contents in entries.items():
            if contents is None:
                info = tarfile.TarInfo(f"{top}/{name}")
                info.type = tarfile.SYMTYPE
                info.linkname = "../../outside"
                archive.addfile(info)
                continue
            info = tarfile.TarInfo(f"{top}/{name}")
            info.size = len(contents)
            archive.addfile(info, io.BytesIO(contents))
    return data.getvalue()


class Response(io.BytesIO):
    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


class FetchFormatsTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        (self.root / fetch.FORMATS).mkdir(parents=True)
        (self.root / ".gitmodules").write_text(
            '[submodule "editor/packages/formats"]\n\tpath = editor/packages/formats\n'
            "\turl = https://github.com/ChristopherVR/drakan-formats.git\n",
            encoding="utf-8",
        )

    def stamp(self, text):
        path = self.root / fetch.ARCHIVE_STAMP
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def serve(self, archive):
        def get(url, accept):
            if url.startswith("https://api.github.com/"):
                self.assertIn(f"ref={COMMIT}", url)
                return Response(json.dumps({"type": "submodule", "sha": PINNED}).encode())
            self.assertEqual(url, f"https://codeload.github.com/ChristopherVR/drakan-formats/tar.gz/{PINNED}")
            return Response(archive)

        return mock.patch.object(fetch, "_get", side_effect=get)

    def test_present_sources_need_no_git_or_network(self):
        for name in fetch.REQUIRED:
            path = self.root / fetch.FORMATS / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("x", encoding="utf-8")
        with mock.patch.object(fetch, "_get") as get, mock.patch.object(fetch.subprocess, "run") as run:
            self.assertEqual(fetch.ensure(self.root), "present")
        get.assert_not_called()
        run.assert_not_called()

    def test_source_archive_downloads_the_pinned_revision(self):
        self.stamp(f"commit: {COMMIT}\n")
        archive = tarball({"package.json": b"{}", "src/index.ts": b"export {};", "src/ootfanim.ts": b"anim"})
        with self.serve(archive):
            self.assertEqual(fetch.ensure(self.root), "download")
        self.assertEqual((self.root / fetch.FORMATS / "src/ootfanim.ts").read_bytes(), b"anim")
        self.assertEqual([p.name for p in (self.root / "editor/packages").iterdir()], ["formats"])

    def test_unsafe_archive_leaves_the_folder_untouched(self):
        self.stamp(f"commit: {COMMIT}\n")
        archive = tarball({"package.json": b"{}", "src/index.ts": b"", "link": None})
        with self.serve(archive), self.assertRaises(ValueError):
            fetch.ensure(self.root)
        self.assertEqual(list((self.root / fetch.FORMATS).iterdir()), [])

    def test_checkout_placeholder_or_no_stamp_explains_the_download_options(self):
        self.stamp("commit: $Format:%H$\n")
        with self.assertRaises(RuntimeError) as missing:
            fetch.ensure(self.root)
        self.assertIn("DrakanPC-Builder.zip", str(missing.exception))
        self.assertIn("--recursive", str(missing.exception))

    def test_git_checkout_initialises_the_submodule(self):
        (self.root / ".git").mkdir()

        def checkout(command, check):
            self.assertEqual(command[-1], fetch.FORMATS)
            for name in fetch.REQUIRED:
                path = self.root / fetch.FORMATS / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("x", encoding="utf-8")

        with mock.patch.object(fetch.subprocess, "run", side_effect=checkout), mock.patch.object(fetch, "_get") as get:
            self.assertEqual(fetch.ensure(self.root), "git")
        get.assert_not_called()

    def test_repository_stamps_archives_and_names_the_formats_repository(self):
        self.assertEqual((ROOT / fetch.ARCHIVE_STAMP).read_text(encoding="utf-8"), "commit: $Format:%H$\n")
        attributes = (ROOT / ".gitattributes").read_text(encoding="utf-8").splitlines()
        self.assertIn(f"{fetch.ARCHIVE_STAMP.as_posix()} export-subst", attributes)
        self.assertEqual(fetch.formats_repository(ROOT), "ChristopherVR/drakan-formats")


if __name__ == "__main__":
    unittest.main()
