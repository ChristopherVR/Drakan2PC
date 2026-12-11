"""Visual Studio instance and generator choice for the Windows build (scripts/buildtool/vs_toolchain.py)."""

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("vs_toolchain", REPO / "scripts/buildtool/vs_toolchain.py")
vs = importlib.util.module_from_spec(spec)
sys.modules["vs_toolchain"] = vs  # dataclasses look their module up
spec.loader.exec_module(vs)

VS2019 = vs.Instance(r"C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools", "16.11.37903.5", False)
VS2022 = vs.Instance(r"C:\Program Files\Microsoft Visual Studio\2022\Community", "17.14.36301.6", False)
VS2022_PREVIEW = vs.Instance(r"C:\Program Files\Microsoft Visual Studio\2022\Preview", "17.15.1.0", True)
INSIDERS = vs.Instance(r"C:\Program Files\Microsoft Visual Studio\18\Insiders", "18.13.12412.241", True)


def cache(folder, generator, instance, instance_type="INTERNAL"):
    Path(folder, "CMakeCache.txt").write_text(
        f"CMAKE_GENERATOR:INTERNAL={generator}\nCMAKE_GENERATOR_INSTANCE:{instance_type}={instance}\n",
        encoding="utf-8",
    )


class ChooseTests(unittest.TestCase):
    def test_generators(self):
        self.assertEqual(VS2019.generator, "Visual Studio 16 2019")
        self.assertEqual(VS2022.generator, "Visual Studio 17 2022")
        self.assertEqual(INSIDERS.generator, "Visual Studio 18 2026")
        self.assertIsNone(vs.Instance("C:/VS/2017", "15.9.1.0", False).generator)

    def test_prefers_2022_then_2026_then_2019(self):
        self.assertEqual(vs.choose([VS2019, INSIDERS, VS2022], []), VS2022)
        self.assertEqual(vs.choose([VS2019, INSIDERS], []), INSIDERS)
        self.assertEqual(vs.choose([VS2019], []), VS2019)

    def test_stable_channel_before_preview(self):
        self.assertEqual(vs.choose([VS2022_PREVIEW, VS2022], []), VS2022)

    def test_existing_tree_keeps_its_instance(self):
        caches = [("Visual Studio 16 2019", "C:/Program Files (x86)/Microsoft Visual Studio/2019/BuildTools")]
        self.assertEqual(vs.choose([VS2022, VS2019], caches), VS2019)

    def test_tree_keeps_instance_passed_as_an_untyped_cmake_option(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            cache(folder, VS2019.generator, VS2019.generator_instance, "UNINITIALIZED")
            self.assertEqual(vs.choose([VS2022, VS2019], [vs.cached(folder)]), VS2019)
            self.assertEqual(vs.stale([folder], VS2019), [])

    def test_tree_of_a_removed_instance_is_stale(self):
        with tempfile.TemporaryDirectory() as temp:
            cache(temp, "Visual Studio 17 2022", "C:/Program Files/Microsoft Visual Studio/2022/BuildTools")
            chosen = vs.choose([VS2019, INSIDERS], [vs.cached(Path(temp))])
            self.assertEqual(chosen, INSIDERS)
            self.assertEqual(vs.stale([Path(temp)], chosen), [temp])
            self.assertEqual(vs.stale([Path(temp) / "missing"], chosen), [])

    def test_prerelease_instance_names_its_version(self):
        self.assertEqual(
            INSIDERS.generator_instance, "C:/Program Files/Microsoft Visual Studio/18/Insiders,version=18.13.12412.241"
        )
        self.assertEqual(VS2019.generator_instance, "C:/Program Files (x86)/Microsoft Visual Studio/2019/BuildTools")
        with tempfile.TemporaryDirectory() as temp:
            cache(temp, INSIDERS.generator, INSIDERS.generator_instance)
            self.assertEqual(vs.stale([Path(temp)], INSIDERS), [])

    def test_override_and_missing_toolchain(self):
        self.assertEqual(vs.choose([VS2022, VS2019], [], VS2019.path.lower() + "\\"), VS2019)
        with self.assertRaises(RuntimeError):
            vs.choose([VS2022], [], "C:/elsewhere")
        with self.assertRaises(RuntimeError):
            vs.choose([], [])

    def test_vs2026_needs_cmake_4_2(self):
        self.assertEqual(vs.MIN_CMAKE[18], (4, 2))
        self.assertEqual(vs.MIN_CMAKE[16], (3, 21))


if __name__ == "__main__":
    unittest.main()
