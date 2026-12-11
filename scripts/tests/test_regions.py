"""Disc region profiles (docs/reference/regions.md): regions.json, the USA recompiler config and the runtime table.

Public metadata only; no ELF or ISO is read.
"""

import copy
import csv
import importlib.util
import json
import subprocess
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("prepare_iso", ROOT / "scripts/buildtool/prepare_iso.py")
prepare_iso = importlib.util.module_from_spec(spec)
spec.loader.exec_module(prepare_iso)
spec = importlib.util.spec_from_file_location("runtime_profile", ROOT / "scripts/buildtool/generate_runtime_profile.py")
runtime_profile = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runtime_profile)

REGIONS = json.loads((ROOT / "scripts/buildtool/regions.json").read_text(encoding="utf-8"))


class RegionProfileTests(unittest.TestCase):
    def test_pal_profile_matches_the_toolchain_lock(self):
        lock = json.loads((ROOT / "scripts/buildtool/toolchain.lock.json").read_text())["supported_game"]
        pal = REGIONS["regions"]["pal"]
        self.assertEqual(REGIONS["default"], "pal")
        self.assertEqual((pal["boot"], pal["elf_sha256"]), (lock["boot"], lock["elf_sha256"]))
        self.assertEqual(pal["config"], "configs/drakan.toml")
        self.assertEqual(pal["functions_csv"], "analysis/functions.csv")

    def test_every_profile_points_at_tracked_metadata(self):
        for region, profile in REGIONS["regions"].items():
            for key in ("config", "functions_csv", "jump_tables_csv", "runtime_profile"):
                self.assertTrue((ROOT / profile[key]).is_file(), f"{region} {key}")
            self.assertRegex(profile["boot"], r"^S[CL](?:ES|US)_\d{3}\.\d{2}$")
            self.assertEqual(len(profile["vu_chunks"]), 6)

    def test_boot_name_selects_the_region(self):
        self.assertEqual(prepare_iso.region_for_boot("SCES_500.06")[0], "pal")
        self.assertEqual(prepare_iso.region_for_boot("scus_971.28 ")[0], "usa")
        self.assertIsNone(prepare_iso.region_for_boot("SLUS_123.45"))

    def test_default_template_follows_the_region(self):
        usa = REGIONS["regions"]["usa"]
        self.assertEqual(prepare_iso.region_template(ROOT / "configs/drakan.toml", ROOT, usa), ROOT / usa["config"])
        other = ROOT / "configs/custom.toml"
        self.assertEqual(prepare_iso.region_template(other, ROOT, usa), other)

    def test_usa_config_is_a_relative_public_template(self):
        config = tomllib.loads((ROOT / "configs/drakan-usa.toml").read_text(encoding="utf-8"))
        general = config["general"]
        for key in ("input", "output", "functions_csv", "jump_tables_csv"):
            self.assertFalse(Path(general[key]).is_absolute())
            self.assertNotIn(":", general[key])
        self.assertIn("SCUS_971.28", general["input"])
        self.assertIn("regions/usa", general["functions_csv"])
        pal = tomllib.loads((ROOT / "configs/drakan.toml").read_text(encoding="utf-8"))["general"]
        names = lambda entries: {e.split("@")[0] for e in entries}
        # Only the four SDK 2.3 entries missing from the USA SDK 2.2 libraries are dropped.
        self.assertEqual(
            names(pal["stubs"]) - names(general["stubs"]),
            {"sceSifAllocSysMemory"},
        )
        self.assertEqual(
            names(pal["entry_points"]) - names(general["entry_points"]),
            {"sceSifUnloadModule", "sceSifSearchModuleByName", "sceSifSearchModuleByAddress"},
        )

    def test_usa_stubs_start_usa_functions(self):
        config = tomllib.loads((ROOT / "configs/drakan-usa.toml").read_text(encoding="utf-8"))["general"]
        with (ROOT / "analysis/regions/usa/functions.csv").open(newline="") as f:
            starts = {int(r["start_addr_hex"], 16) for r in csv.DictReader(f)}
        for entry in config["stubs"]:
            self.assertIn(int(entry.split("@0x")[1], 16), starts, entry)

    def test_usa_config_carries_the_verified_water_patches(self):
        pal = tomllib.loads((ROOT / "configs/drakan.toml").read_text(encoding="utf-8"))
        usa = tomllib.loads((ROOT / "configs/drakan-usa.toml").read_text(encoding="utf-8"))
        sites = {0x161C10, 0x161C14, 0x161C60, 0x161C64, 0x162E6C, 0x162E70, 0x162EC0, 0x162EC4}
        self.assertEqual(
            {int(patch["address"], 0): patch["value"] for patch in usa["patches"]["instructions"]},
            {
                int(patch["address"], 0) - 0x60: patch["value"]
                for patch in pal["patches"]["instructions"]
                if int(patch["address"], 0) in sites
            },
        )

    def test_usa_config_carries_the_verified_wide_terrain_variant(self):
        pal = tomllib.loads((ROOT / "configs/drakan.toml").read_text(encoding="utf-8"))
        usa = tomllib.loads((ROOT / "configs/drakan-usa.toml").read_text(encoding="utf-8"))
        name = "wide_terrain_chunks"
        reference = next(variant for variant in pal["variants"] if variant["name"] == name)
        expected = [{**patch, "address": f"{int(patch['address'], 0) - 0x60:#x}"} for patch in reference["patches"]]
        self.assertEqual(usa["variants"], [{"name": name, "patches": expected}])

    def test_runtime_usa_table_agrees_with_the_maps(self):
        profile = json.loads((ROOT / REGIONS["regions"]["usa"]["runtime_profile"]).read_text())
        pairs = [(int(a, 16), int(b, 16)) for a, b in profile["addresses"].items()]
        self.assertGreater(len(pairs), 5)
        self.assertEqual(pairs, sorted(pairs))
        maps = {}
        for name, key, value in (
            ("function_map.csv", "pal_start_hex", "region_start_hex"),
            ("data_map.csv", "pal_addr_hex", "region_addr_hex"),
        ):
            with (ROOT / "analysis/regions/usa" / name).open(newline="") as f:
                for row in csv.DictReader(f):
                    if "conflicting_refs" in row and int(row[key], 16) in dict(pairs):
                        self.assertEqual(int(row["conflicting_refs"]), 0)
                    maps.setdefault(int(row[key], 16), int(row[value], 16))
        # PadMgr fields audited in both bodies; the maps pair the object base.
        for offset in (0x498, 0x4D4):
            maps[0x4E90C0 + offset] = maps[0x4E90C0] + offset
        # The matched transition contains these three call returns beyond its indexed entry.
        for pc in (0x363DEC, 0x363E6C, 0x3640B8):
            maps[pc] = maps[0x362D38] + (pc - 0x362D38)
        for pc, caller in ((0x1468A0, 0x146880), (0x1C2574, 0x1C1E90), (0x43A330, 0x439B28)):
            maps[pc] = maps[caller] + (pc - caller)
        for pc, caller in ((0x42B4A0, 0x42B308), (0x435F9C, 0x435B00)):
            maps[pc] = maps[caller] + (pc - caller)
        for pc, caller in (
            (0x103890, 0x103268),
            (0x11A32C, 0x1198D0),
            (0x11A424, 0x1198D0),
            (0x218794, 0x218350),
            (0x2F9610, 0x2F9520),
            (0x301B7C, 0x3016E8),
            (0x311314, 0x311220),
            (0x314ED0, 0x314AB0),
            (0x31DE5C, 0x31DA90),
            (0x1392EC, 0x139010),
            (0x139344, 0x139010),
            (0x148710, 0x1485C8),
            (0x18A700, 0x189B38),
            (0x18A854, 0x189B38),
            (0x1ED76C, 0x1ED508),
        ):
            maps[pc] = maps[caller] + (pc - caller)
        for pc, caller in (
            (0x34525C, 0x344DE0),
            (0x434720, 0x4346D0),
            (0x438D64, 0x438BE8),
            (0x438D90, 0x438BE8),
            (0x438E40, 0x438BE8),
            (0x438EE8, 0x438BE8),
            (0x438F10, 0x438BE8),
            (0x44AA0C, 0x44A678),
            (0x44AA94, 0x44A678),
        ):
            maps[pc] = maps[caller] + (pc - caller)
        # World flush and the two item-use motion returns in matched functions.
        for pc, caller in ((0x1410FC, 0x140BA8), (0x30386C, 0x3016E8), (0x325500, 0x3253A0)):
            maps[pc] = maps[caller] + (pc - caller)
        # The hosted inventory intercepts these direct and indirect draw returns in the paired functions.
        for pc, caller in (
            (0x2BD388, 0x2BD1B0),
            (0x2C4444, 0x2C4400),
            (0x3AC2D0, 0x3AC008),
            (0x3AC504, 0x3AC008),
            (0x427FC8, 0x427C40),
            (0x430230, 0x42FD18),
            (0x4335E0, 0x4331E8),
            (0x433A2C, 0x433850),
            (0x439D80, 0x439B28),
            (0x439F00, 0x439B28),
            (0x439FBC, 0x439B28),
            (0x43A22C, 0x439B28),
            (0x43A498, 0x439B28),
            (0x43A4E0, 0x439B28),
        ):
            maps[pc] = maps[caller] + (pc - caller)
        maps[0x512660] = maps[0x5126B8] - 0x58  # Details renderer argument in the map-region data block.
        maps[0x23CB64] = maps[0x23CAE0] + (0x23CB64 - 0x23CAE0)
        # Ghost audio and character-shadow strip returns, paired at their native JAL sites.
        maps[0x10D1C0] = maps[0x10D100] + (0x10D1C0 - 0x10D100)
        maps[0x1AB71C] = maps[0x1AB530] + (0x1AB71C - 0x1AB530)
        for pc in (0x124400, 0x124498, 0x1244FC, 0x124900):
            maps[pc] = maps[0x1242D8] + (pc - 0x1242D8)
        maps[0x4FD184] = maps[0x4FCA40] + (0x4FD184 - 0x4FCA40)  # same 155 class records
        # Rows the maps cannot confirm were read from both bodies by hand (regions.md "Runtime address table").
        hand_checked = {
            0x004BC080,  # SleepThread SDK stub, verified from the worker's direct call and syscall selector.
            0x004BC180,  # SignalSema SDK stub, verified by syscall selector 66.
            0x00516F80,  # sceSdRemote's end-function slot
            0x0056DF00,  # sceSdRemote's RPC buffer
            0x0054E3A0,  # load-slot caption format, verified against the native slot builders
            0x0044E680,  # axis getter return after the USA camera look routine's changed prologue
            0x0051E3C8,  # the same shaman string and surrounding debug-menu data
        }
        for pal, usa in pairs:
            if pal in hand_checked:
                continue
            self.assertEqual(maps.get(pal), usa, f"{pal:#x}")

    def test_all_runtime_profiles_validate(self):
        for region in REGIONS["regions"]:
            runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, region)

    def test_ootf_requires_active_item_layout(self):
        identity, profile = runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, "usa")
        profile["combat_observer"]["player_active_weapon"] = 0
        with self.assertRaisesRegex(ValueError, "active item"):
            runtime_profile.validate("usa", identity, profile)

    def test_missing_mapping_and_layout_fail_closed(self):
        identity, profile = runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, "usa")
        for address in (
            0x101710,
            0x4FB60C,
            0x1767A0,
            0x440610,
            0x4FB600,
            0x4DB4F0,
            0x4FB6D0,
            0x1E3970,
            0x4424E0,
            0x4FBAFC,
            0x5565D4,
            *runtime_profile.REQUIREMENTS["DirectMouseLook"],
            *runtime_profile.REQUIREMENTS["DebugMenu"],
            0x440080,
            *runtime_profile.REQUIREMENTS["PolyClip"],
            *runtime_profile.REQUIREMENTS["TerrainDistance"],
            *runtime_profile.REQUIREMENTS["TitleQuit"],
            *runtime_profile.REQUIREMENTS["SavePages"],
            *runtime_profile.REQUIREMENTS["NativeMenuMouse"],
            *runtime_profile.REQUIREMENTS["InventoryGridMouse"],
            *runtime_profile.REQUIREMENTS["InventoryContentMouse"],
            *runtime_profile.REQUIREMENTS["BowAim"],
            *runtime_profile.REQUIREMENTS["ParryAudit"],
            *runtime_profile.REQUIREMENTS["DragonTargetLock"],
            *runtime_profile.REQUIREMENTS["InventoryViews"],
            *runtime_profile.REQUIREMENTS["GhostActors"],
            *runtime_profile.REQUIREMENTS["PeerSessions"],
            *runtime_profile.REQUIREMENTS["CampaignCoop"],
            *runtime_profile.REQUIREMENTS["Arena"],
            *runtime_profile.REQUIREMENTS["FoliageWind"],
            *runtime_profile.REQUIREMENTS["OotfEncounters"],
            *runtime_profile.REQUIREMENTS["DualWield"],
            *runtime_profile.REQUIREMENTS["NativeOptions"],
            *runtime_profile.REQUIREMENTS["ControlsMenu"],
            *runtime_profile.REQUIREMENTS["DialoguePresentation"],
            *runtime_profile.REQUIREMENTS["AudioMix"],
            *runtime_profile.REQUIREMENTS["SoundDebug"],
            *runtime_profile.REQUIREMENTS["SubtitleTest"],
            *runtime_profile.REQUIREMENTS["Lifecycle"],
            *runtime_profile.REQUIREMENTS["LevelChange"],
            *runtime_profile.REQUIREMENTS["MapMouse"],
            *runtime_profile.REQUIREMENTS["QuickSlots"],
            *runtime_profile.REQUIREMENTS["TextureBudget"],
            *runtime_profile.REQUIREMENTS["PonytailCloth"],
            *runtime_profile.REQUIREMENTS["ExtendedHeap"],
            *runtime_profile.REQUIREMENTS["EngineLimits"],
            *runtime_profile.REQUIREMENTS["ModernTitle"],
            *runtime_profile.REQUIREMENTS["ModernSave"],
            *runtime_profile.REQUIREMENTS["ModernPause"],
            *runtime_profile.REQUIREMENTS["SceneCamera"],
            *runtime_profile.REQUIREMENTS["SceneHooks"],
            *runtime_profile.REQUIREMENTS["ModelDetail"],
            *runtime_profile.REQUIREMENTS["DragonLookAhead"],
            *runtime_profile.REQUIREMENTS["ViewDistance"],
            *runtime_profile.REQUIREMENTS["ItemOverlay"],
            *runtime_profile.REQUIREMENTS["ViewLayer"],
            *runtime_profile.REQUIREMENTS["MenuTypography"],
            *runtime_profile.REQUIREMENTS["FrameRate"],
            *runtime_profile.REQUIREMENTS["Widescreen"],
        ):
            incomplete = copy.deepcopy(profile)
            del incomplete["addresses"][f"0x{address:08x}"]
            with self.assertRaisesRegex(ValueError, "Missing verified addresses"):
                runtime_profile.validate("usa", identity, incomplete)
        incomplete = copy.deepcopy(profile)
        del incomplete["audio"]
        with self.assertRaisesRegex(ValueError, "explicit audio layout"):
            runtime_profile.validate("usa", identity, incomplete)
        incomplete = copy.deepcopy(profile)
        incomplete["features"].remove("Lifecycle")
        with self.assertRaisesRegex(ValueError, "require Lifecycle"):
            runtime_profile.validate("usa", identity, incomplete)
        incomplete = copy.deepcopy(profile)
        incomplete["features"].remove("NativeMenuMouse")
        with self.assertRaisesRegex(ValueError, "MapMouse requires"):
            runtime_profile.validate("usa", identity, incomplete)
        incomplete = copy.deepcopy(profile)
        del incomplete["quick_slot_move_flags"]
        with self.assertRaisesRegex(ValueError, "explicit player movement flags offset"):
            runtime_profile.validate("usa", identity, incomplete)
        for field in runtime_profile.MOVIE_FIELDS:
            incomplete = copy.deepcopy(profile)
            del incomplete["movie"][field]
            with self.assertRaisesRegex(ValueError, "explicit movie layout"):
                runtime_profile.validate("usa", identity, incomplete)

    def test_input_and_settings_layouts_fail_closed(self):
        identity, profile = runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, "usa")
        for layout in (
            "input_flow",
            "settings",
            "camera",
            "save_menu",
            "loading_menu",
            "inventory_content",
            "bow",
            "combat",
        ):
            for field in profile[layout]:
                invalid = copy.deepcopy(profile)
                del invalid[layout][field]
                with self.assertRaisesRegex(ValueError, "explicit"):
                    runtime_profile.validate("usa", identity, invalid)
        for layout, key, value in [
            ("input_flow", "pause_screen", 32),
            ("input_flow", "context_camera", 3),
            ("input_flow", "menu_screens", 0),
            ("input_flow", "gameplay_modes", 0),
            ("settings", "widget_id", 65536),
            ("camera", "camera_pitch", 3),
            ("camera", "player_target", 65536),
            ("camera", "resource_stride", 0),
            ("save_menu", "level_change_mode", 3),
            ("save_menu", "load_failure_property", 0),
            ("loading_menu", "draw_return", 0x4E8),
            ("loading_menu", "engine_mode_flags", 3),
        ]:
            invalid = copy.deepcopy(profile)
            invalid[layout][key] = value
            with self.assertRaises(ValueError):
                runtime_profile.validate("usa", identity, invalid)
        invalid = copy.deepcopy(profile)
        invalid["features"].remove("InputFlow")
        with self.assertRaisesRegex(ValueError, "require InputFlow"):
            runtime_profile.validate("usa", identity, invalid)

    def test_invalid_features_addresses_and_timing_rejected(self):
        identity, profile = runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, "usa")
        mutations = [
            lambda p: p["features"].append("Widescreen"),
            lambda p: p["features"].append("Typo"),
            lambda p: p["features"].append("MovieGuard"),
            lambda p: p.update(identity_addresses=True),
            lambda p: p["addresses"].update({"0x00101710": "0x0"}),
            lambda p: p["addresses"].update({"0x101710": "0x1016b0"}),
            lambda p: p["movie"].update(fps_numerator=0),
            lambda p: p["movie"].update(fps_denominator=0),
            lambda p: p["movie"].update(screen_count=257),
            lambda p: p["movie"].update(screen_count=30),
            lambda p: p["features"].remove("MovieGuard"),
            lambda p: p["movie"].update(frame_count="0x2d"),
            lambda p: p["audio"].update(manager_stereo=0),
            lambda p: p["addresses"].update({"0x004db4f0": "0x01fffffc"}),
        ]
        for mutation in mutations:
            invalid = copy.deepcopy(profile)
            mutation(invalid)
            with self.assertRaises(ValueError):
                runtime_profile.validate("usa", identity, invalid)

    def test_movement_and_combat_observer_fail_closed(self):
        identity, profile = runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, "usa")
        mutations = [
            lambda p: p["addresses"].pop("0x004e90c0"),
            lambda p: p["addresses"].pop("0x00131fa8"),
            lambda p: p["addresses"].pop("0x004af7f8"),
            lambda p: p["features"].remove("DirectMouseLook"),
            lambda p: p["features"].remove("MovementInput"),
            lambda p: p["addresses"].pop("0x004fbac8"),
            lambda p: p["combat_observer"].pop("player_guard_flags"),
            lambda p: p["combat_observer"].update(player_weapon=3),
        ]
        for mutation in mutations:
            invalid = copy.deepcopy(profile)
            mutation(invalid)
            with self.assertRaises(ValueError):
                runtime_profile.validate("usa", identity, invalid)

    def test_debug_menu_requires_an_input_integration(self):
        identity, profile = runtime_profile.load_profile(ROOT / "scripts/buildtool/regions.json", ROOT, "usa")
        invalid = copy.deepcopy(profile)
        for feature in (
            "BasicInput",
            "DirectMouseLook",
            "MovementInput",
            "QuickSlots",
            "DirectCommands",
            "BowEmptyQuiver",
            "BowAim",
            "MountedRiderRecovery",
            "DragonPitchHold",
            "ParryAudit",
            "DragonTargetLock",
            "InventoryViews",
            "GhostActors",
            "PeerSessions",
            "CampaignCoop",
            "Arena",
            "DualWield",
            "InventoryContentMouse",
        ):
            invalid["features"].remove(feature)
        with self.assertRaisesRegex(ValueError, "DebugMenu requires an input integration"):
            runtime_profile.validate("usa", identity, invalid)

    def test_new_disc_generates_without_region_specific_code(self):
        registry = copy.deepcopy(REGIONS)
        registry["regions"]["test-disc"] = dict(REGIONS["regions"]["usa"], boot="SCUS_999.99", save_id="BASCUS-99999")
        with tempfile.TemporaryDirectory() as tmp:
            registry_path = Path(tmp) / "regions.json"
            registry_path.write_text(json.dumps(registry))
            output = Path(tmp) / "profile.h"
            command = [
                sys.executable,
                str(ROOT / "scripts/buildtool/generate_runtime_profile.py"),
                "--registry",
                str(registry_path),
                "--root",
                str(ROOT),
                "--region",
                "test-disc",
                "--output",
                str(output),
            ]
            subprocess.run(command, check=True, capture_output=True)
            self.assertIn('"test-disc", "SCUS_999.99"', output.read_text())
            self.assertIn('"BASCUS-99999"', output.read_text())
            timestamp = output.stat().st_mtime_ns
            subprocess.run(command, check=True, capture_output=True)
            self.assertEqual(output.stat().st_mtime_ns, timestamp)
            command[command.index("test-disc")] = "missing"
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("Unknown disc profile", result.stderr)

    def test_usa_config_is_current_and_new_missing_exports_fail(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "usa.toml"
            command = [
                sys.executable,
                "-I",
                "analysis/scripts/region_config.py",
                "--map",
                "analysis/regions/usa",
                "--pal-functions",
                "analysis/functions.csv",
                "--template",
                "configs/drakan.toml",
                "--boot",
                "SCUS_971.28",
                "--functions-csv",
                "../analysis/regions/usa/functions.csv",
                "--jump-tables-csv",
                "../analysis/regions/usa/jumptables.csv",
                "--out",
                str(output),
            ]
            subprocess.run(command, cwd=ROOT, check=True, capture_output=True)
            expected = (ROOT / "configs/drakan-usa.toml").read_text(encoding="utf-8")
            self.assertEqual(output.read_text(encoding="utf-8"), expected)
            template = Path(tmp) / "future.toml"
            template.write_text(
                (ROOT / "configs/drakan.toml")
                .read_text(encoding="utf-8")
                .replace('"sceSifAllocSysMemory@0x004C2DF8"', '"FutureExport@0x00900000"'),
                encoding="utf-8",
            )
            command[command.index("configs/drakan.toml")] = str(template)
            result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("FutureExport@0x00900000", result.stderr)
            self.assertEqual(output.read_text(encoding="utf-8"), expected)


if __name__ == "__main__":
    unittest.main()
