"""Check the AppImage payload and persistent state with synthetic files."""

import importlib.util
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("linux_appimage", ROOT / "scripts/buildtool/linux_appimage.py")
appimage = importlib.util.module_from_spec(spec)
spec.loader.exec_module(appimage)


class LinuxAppImageTests(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.generated = self.root / "generated"
        (self.generated / "mods").mkdir(parents=True)
        self.game = self.generated / "drakan"
        self.game.write_text("#!/bin/sh\nexit 0\n", encoding="utf-8")
        self.game.chmod(0o755)
        (self.generated / "mods/drakan-character-motion.zip").write_bytes(b"built-in mod")

    def test_stage_includes_generated_resources_and_excludes_user_files(self):
        for name in ("game.iso", "drakan.ini", "mc0/save.rsg", "mods/user.zip", "previews/user.png"):
            path = self.generated / name
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(b"private")
        (self.generated / "libwgpu_native.so").write_bytes(b"renderer")
        (self.generated / "previews/game-d2.png").write_bytes(b"generated preview")
        stage = self.root / "AppDir"
        appimage.stage_appdir(self.generated, stage)
        self.assertEqual((stage / "drakan").read_bytes(), self.game.read_bytes())
        self.assertEqual((stage / "libwgpu_native.so").read_bytes(), b"renderer")
        self.assertTrue((stage / "licenses/wgpu-native/LICENSE.MIT").is_file())
        self.assertEqual((stage / "previews/game-d2.png").read_bytes(), b"generated preview")
        self.assertEqual((stage / "mods/drakan-character-motion.zip").read_bytes(), b"built-in mod")
        self.assertEqual(
            set(p.name for p in stage.iterdir()),
            {
                "AppRun",
                "disc-region",
                "drakan",
                "drakan.desktop",
                "drakan.png",
                "libwgpu_native.so",
                "licenses",
                "mods",
                "mp_maps.ini",
                "previews",
            },
        )
        self.assertEqual(set(p.name for p in (stage / "mods").iterdir()), {"drakan-character-motion.zip", "mods.ini"})
        self.assertEqual((stage / "disc-region").read_text(encoding="ascii").strip(), "pal")
        self.assertFalse((stage / "previews/user.png").exists())

    def test_package_replaces_the_existing_image_after_success(self):
        output = self.root / "Drakan.AppImage"
        output.write_bytes(b"usable image")
        tool = self.root / "appimagetool"
        tool.write_bytes(b"boot" + b"hsqs")

        def pack(command, **kwargs):
            self.assertEqual(command[4].read_bytes(), b"boot")
            command[-1].write_bytes(b"candidate image")
            raise subprocess.CalledProcessError(1, command)

        with mock.patch.object(appimage.subprocess, "check_output", return_value="4"):
            with mock.patch.object(appimage.subprocess, "run", side_effect=pack):
                with self.assertRaises(subprocess.CalledProcessError):
                    appimage.package(self.generated, output, tool)
            self.assertEqual(output.read_bytes(), b"usable image")
            self.assertFalse(list(self.root.glob(".appimage-*")))

            def pack_success(command, **kwargs):
                command[-1].write_bytes(b"new image")

            with mock.patch.object(appimage.subprocess, "run", side_effect=pack_success):
                appimage.package(self.generated, output, tool)
        self.assertEqual(output.read_bytes(), b"new image")

    @unittest.skipUnless(os.name == "posix", "AppRun uses Linux shell tools")
    def test_launcher_retains_iso_and_mods_and_restarts_in_the_same_payload(self):
        self.game.write_text(
            '#!/bin/sh\nset -eu\nprintf "%s|%s|%s\\n" "$DRAKAN_ISO" "$DRAKAN_MEMCARD_DIR" "$1"\n'
            'if [ "$1" = --restart ] && [ ! -e restarted ]; then\n'
            '    touch restarted "$DRAKAN_APPIMAGE_RESTART"\nfi\n',
            encoding="utf-8",
        )
        stage = self.root / "AppDir"
        appimage.stage_appdir(self.generated, stage, region="usa")
        iso = self.root / "My Drakan.iso"
        iso.touch()
        data = self.root / "data"
        state = data / "drakanpc/appimage-usa"

        def launch(*args):
            return subprocess.check_output(
                ["sh", stage / "AppRun", *args],
                cwd=self.root,
                env={"PATH": os.defpath, "HOME": str(self.root), "XDG_DATA_HOME": str(data)},
                text=True,
            ).splitlines()

        first = f"{iso.resolve()}|{state / 'mc0'}|--restart"
        self.assertEqual(launch(iso.name, "--restart"), [first, first])
        self.assertEqual((state / "iso-path").read_text().strip(), str(iso.resolve()))
        self.assertEqual((state / "mods/drakan-character-motion.zip").read_bytes(), b"built-in mod")
        config = state / "mods/mods.ini"
        config.write_text("custom settings", encoding="utf-8")
        self.assertEqual(launch("--resume"), [f"{iso.resolve()}|{state / 'mc0'}|--resume"])
        self.assertEqual(config.read_text(), "custom settings")
        self.assertFalse(list(state.glob(".launch.*")))
        self.assertFalse((data / "drakanpc/appimage").exists())

    @unittest.skipUnless(os.name == "posix", "AppRun uses Linux shell tools")
    def test_launcher_without_a_terminal_asks_for_the_iso_with_the_desktop_picker(self):
        self.game.write_text('#!/bin/sh\nprintf "%s\\n" "$DRAKAN_ISO"\n', encoding="utf-8")
        stage = self.root / "AppDir"
        appimage.stage_appdir(self.generated, stage)
        iso = self.root / "Picked.iso"
        iso.touch()
        tools = self.root / "tools"
        tools.mkdir()
        picker = tools / "zenity"
        picker.write_text(f'#!/bin/sh\nprintf "%s\\n" "$*" >> "{self.root}/picker.log"\necho "{iso}"\n')
        picker.chmod(0o755)
        env = {"PATH": f"{tools}{os.pathsep}{os.defpath}", "HOME": str(self.root), "XDG_DATA_HOME": str(self.root)}
        result = subprocess.run(
            ["sh", stage / "AppRun"], env=env, stdin=subprocess.DEVNULL, capture_output=True, text=True, check=True
        )
        self.assertEqual(result.stdout.splitlines(), [str(iso.resolve())])
        self.assertIn("--file-selection", (self.root / "picker.log").read_text())

        picker.write_text("#!/bin/sh\nexit 1\n")
        (self.root / "drakanpc/appimage/iso-path").unlink()
        cancelled = subprocess.run(["sh", stage / "AppRun"], env=env, stdin=subprocess.DEVNULL, capture_output=True)
        self.assertEqual(cancelled.returncode, 2)


if __name__ == "__main__":
    unittest.main()
