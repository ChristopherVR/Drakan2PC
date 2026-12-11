"""Generate one build's public C++ disc profile; never reads game content.

Identity comes from regions.json; audited runtime metadata comes from the profile
it names. Missing addresses/layouts are configuration errors, not PAL fallbacks.
"""

import argparse
import json
import re
from pathlib import Path

# The remaining features still contain PAL addresses/layouts. Move a feature to
# REQUIREMENTS only after its implementation uses translated addresses/layouts.
LEGACY_FEATURES = (
    "AdvancedInput",
    "Menus",
)
BASELINE = (0x101710, 0x4C3798, 0x4CE028, 0x518E94, 0x4B91D8, 0x516F80, 0x517000, 0x517050, 0x56DF00, 0x4FB60C)
REQUIREMENTS = {
    "DualWield": (
        0x103890,
        0x1165B0,
        0x11A32C,
        0x11A424,
        0x13B878,
        0x13B8C8,
        0x17E418,
        0x17EA70,
        0x31CA20,
        0x31E460,
        0x342F90,
        0x344CB8,
        0x34D068,
        0x34D1F8,
        0x49A538,
        0x49C590,
        0x4DA734,
        0x5565D4,
    ),
    "InventoryViews": (
        0x132F60,
        0x13EDD8,
        0x13F6A8,
        0x1B9FB0,
        0x1C1E90,
        0x286170,
        0x2BD388,
        0x2BEC48,
        0x2C4444,
        0x2C8E98,
        0x2C8FF8,
        0x2C94A8,
        0x33EAF8,
        0x3AC2D0,
        0x3AC504,
        0x3AC540,
        0x427FC8,
        0x42A2C0,
        0x42A4B0,
        0x42AE00,
        0x42B308,
        0x42B5C8,
        0x42B738,
        0x42B988,
        0x42FAA0,
        0x42FD18,
        0x430230,
        0x430D68,
        0x4314A0,
        0x4315B0,
        0x431A10,
        0x4330B0,
        0x4331E8,
        0x4335E0,
        0x433610,
        0x433850,
        0x433A2C,
        0x434080,
        0x434E80,
        0x435B00,
        0x436B78,
        0x437170,
        0x437760,
        0x4398F8,
        0x439D80,
        0x439F00,
        0x439FBC,
        0x43A22C,
        0x43A330,
        0x43A498,
        0x43A4E0,
        0x4E8C28,
        0x4FB60C,
        0x4FBAC8,
        0x4FBB70,
        0x4FE86C,
        0x512660,
        0x5126B8,
        0x54F1F0,
        0x5565C8,
        0x5565D4,
    ),
    "BasicInput": (0x4B0948, 0x4B0BA8, 0x4B0EF8, 0x4B0F78, 0x4B1490, 0x4B1548, 0x4FB60C),
    "FrameRate": (
        0x135C40,
        0x141D80,
        0x1433C0,
        0x143448,
        0x17E478,
        0x189288,
        0x1C3028,
        0x1D78F0,
        0x1D8660,
        0x1D86D0,
        0x1DBFA8,
        0x1E0048,
        0x2F90C8,
        0x2F9520,
        0x2FA328,
        0x2FE198,
        0x325D30,
        0x325F30,
        0x3E3610,
        0x3E4310,
        0x3E4A00,
        0x450CF0,
        0x4BC080,
        0x4DE604,
        0x4E8E98,
        0x4E8EE0,
        0x4FBB34,
        0x512DB4,
        0x51B8B0,
        0x5565D4,
    ),
    "MoviePacing": (0x1767A0,),
    "MovieGuard": (0x440610, 0x4FB600),
    "MovieSkip": (0x440080, 0x4FB600),
    "StereoSync": (0x4DB4F0, 0x4FB6D0),
    "InputFlow": (0x1E3970, 0x4FB60C, 0x4FB730, 0x4FBAFC, 0x5565D4),
    "OptionsSettings": (0x4424E0,),
    "UiPrompts": (),  # Resource IDs and texture layouts, no guest addresses.
    "MovementInput": (0x4E90C0, 0x131FA8, 0x4AF7F8),
    "DirectMouseLook": (0x44E4A8, 0x41F848, 0x13EE90, 0x4E8C48, 0x4E9594, 0x4E9558, 0x32CDA8, 0x276E40),
    "PolyClip": (0x146880,),
    "TerrainDistance": (0x158148, 0x5565C8),
    "WideTerrainChunks": (0x154060, 0x154D98, 0x158148, 0x159998, 0x15C948, 0x15CBA0, 0x15E418, 0x165840),
    "MapMouse": (0x1468A0, 0x1C1E90, 0x1C2574, 0x1D9DE8, 0x3937C8, 0x439B28, 0x43A330, 0x4FBB70),
    "QuickSlots": (0x23CB64, 0x33EAF8, 0x341388, 0x4E90C0, 0x4FBAFC, 0x5565D4),
    "DirectCommands": (0x131FA8, 0x4AF7F8, 0x4E90C0),
    "BowEmptyQuiver": (0x2113B8, 0x305460),
    "MountedRiderRecovery": (0x5565D4,),
    "ParryAudit": (0x192E48, 0x3016E8, 0x303FF8, 0x314578, 0x314ED0, 0x3D5710, 0x4FBAC8, 0x4FE86C, 0x5565D4),
    "DragonTargetLock": (0x1277F8, 0x1278A8, 0x127988, 0x127A48, 0x372B70, 0x45EF50, 0x4DAD58, 0x4FBAFC, 0x5565D4),
    "BowAim": (
        0x11A488,
        0x11A4E8,
        0x11A548,
        0x11A5A8,
        0x192E48,
        0x1E4C70,
        0x20E6C8,
        0x218794,
        0x2F9610,
        0x301B7C,
        0x307198,
        0x311220,
        0x311314,
        0x31DE5C,
        0x3253A0,
        0x325650,
        0x32A608,
        0x32CF30,
        0x421418,
        0x44E680,
        0x458090,
        0x49EC60,
        0x4FB730,
    ),
    "InventoryGridMouse": (0x2C8FF8, 0x33EAF8, 0x42A4B0, 0x42B308, 0x42B4A0, 0x435F9C, 0x437170, 0x51B8B0),
    "InventoryContentMouse": (
        0x283AC8,
        0x286170,
        0x33BE50,
        0x33E960,
        0x3422C8,
        0x344DE0,
        0x34525C,
        0x345290,
        0x434720,
        0x434E80,
        0x4380B0,
        0x4387B0,
        0x438BE8,
        0x438D64,
        0x438D90,
        0x438E40,
        0x438EE8,
        0x438F10,
        0x445B78,
        0x4481E8,
        0x44A678,
        0x44AA0C,
        0x44AA94,
        0x4FBAC8,
        0x4FBAFC,
        0x4FE86C,
        0x54E288,
        0x54F1F0,
        0x54F3A8,
        0x54F488,
    ),
    "LevelChange": (
        0x141578,
        0x141778,
        0x1E3970,
        0x27D0E0,
        0x32D760,
        0x361440,
        0x362310,
        0x362A60,
        0x362D38,
        0x363DEC,
        0x363E6C,
        0x3640B8,
        0x365138,
        0x44D6C8,
        0x4FB6FC,
        0x4FBAC8,
        0x4FBAFC,
        0x4FBBA4,
        0x51B8B0,
        0x5565D4,
        0x5B5D20,
    ),
    "Widescreen": (
        0x1480E0,
        0x132D68,
        0x132F60,
        0x139010,
        0x147690,
        0x199FF0,
        0x1535B8,
        0x133498,
        0x2C4400,
        0x5565C8,
        0x4FB60C,
        0x5565D4,
        0x4FBAFC,
    ),
    "TitleQuit": (0x43E4C8, 0x2BE528, 0x2C4458, 0x4FB600),
    "NativeOptions": (0x4424E0, 0x442CB0, 0x2BEBE8, 0x4FB6D0, 0x5565C8),
    "ControlsMenu": (0x441728, 0x2C8728, 0x5565C8),
    "NarrationSubtitles": (0x4FB6D0,),
    "DialoguePresentation": (0x3AFD18, 0x4149A0, 0x5565C8, 0x2865D8, 0x54CDA4),
    "AudioMix": (0x1E5470,),
    "SoundDebug": (0x1B1CF8, 0x1B7F30, 0x4DAD58, 0x4DE96C, 0x4E0B1C, 0x5565D4),
    "SubtitleTest": (0x4149A0, 0x510150, 0x5B5D20),
    "ClipSubtitles": (0x1E5470, 0x4149A0),
    "PonytailCloth": (0x11D368, 0x11EAD8, 0x11F1A0, 0x11FD58, 0x4DE604, 0x4DE608),
    "ExtendedHeap": (
        0x4AC628,
        0x4ACEF0,
        0x4ACC40,
        0x4BC7B8,
        0x517084,
        0x4AC1F0,
        0x154060,
        0x157DE8,
        0x15E5A0,
        0x4DFF0C,
    ),
    "EngineLimits": (
        0x1431E8,
        0x4E0AD4,
        0x4E0AD8,
        0x4E0ADC,
        0x12C850,
        0x4DAE20,
        0x4DB050,
        0x2DC718,
        0x48A4A0,
        0x5130B0,
    ),
    "ModernTitle": (
        0x2BD1B0,
        0x2BEA48,
        0x2BE9A8,
        0x2BE528,
        0x2BEC48,
        0x2BCF80,
        0x2C6C80,
        0x43F398,
        0x4E8C28,
        0x4FB600,
        0x4FB60C,
        0x4FB6D0,
        0x5565D4,
    ),
    "ModernSave": (0x23F170, 0x286170, 0x2885C8, 0x288658, 0x428568, 0x43BFB0, 0x43D028),
    "ModernPause": (0x431F00, 0x4FBAC8, 0x4FBB70, 0x4FE86C),
    "ModelDetail": (0x102C90, 0x189B38, 0x18B760, 0x18BA28, 0x4DAD58, 0x4DAE20, 0x4DE968, 0x519A00, 0x51B8B0, 0x5565D4),
    "DragonLookAhead": (0x274250, 0x372D38),
    "DragonPitchHold": (0x13EDD8, 0x271E18),
    "Lifecycle": (
        0x1042C8,
        0x1413C0,
        0x142E50,
        0x169C28,
        0x16ADB8,
        0x16D4F0,
        0x16DEF8,
        0x1C94C8,
        0x1E3970,
        0x51B8B0,
        0x5565D4,
        0x5B5D20,
    ),
    "GhostActors": (
        0x102E70,
        0x10D1C0,
        0x139010,
        0x139344,
        0x13B878,
        0x13B8C8,
        0x1413C0,
        0x147690,
        0x173658,
        0x181AD8,
        0x189B38,
        0x1AB71C,
        0x1AB890,
        0x1B7F30,
        0x2A3378,
        0x30EA30,
        0x4DF434,
        0x4FBAC8,
        0x4FE86C,
        0x51B8B0,
        0x5565D4,
    ),
    "PeerSessions": (0x4FBAC8, 0x4FE86C, 0x51B8B0, 0x5565D4),
    "CampaignCoop": (0x1413C0, 0x171150, 0x227D80, 0x227EC8, 0x314AB0, 0x4FBEE0, 0x518E94, 0x523150),
    "Arena": (
        0x11A32C,
        0x11A424,
        0x124400,
        0x124498,
        0x1244FC,
        0x124900,
        0x1413C0,
        0x169C28,
        0x17EA70,
        0x181AD8,
        0x1CCA68,
        0x314AB0,
        0x31E460,
        0x320F70,
        0x341058,
        0x3414A8,
        0x341510,
        0x341858,
        0x3422C8,
        0x38E330,
        0x3D5710,
        0x3D5A30,
        0x3DF550,
        0x44D3B0,
        0x4979A8,
        0x498020,
        0x4FCA40,
        0x4FD184,
    ),
    "TextureBudget": (0x1BF3E0, 0x4DB280),
    "ViewDistance": (
        0x142F70,
        0x153828,
        0x15CBA0,
        0x152330,
        0x14B6B8,
        0x4AC628,
        0x4ACC40,
        0x4BC180,
        0x4DAD58,
        0x4DC110,
        0x4DE5E0,
        0x515260,
    ),
    "ItemOverlay": (0x1342E0, 0x3AFF40, 0x4DAD58, 0x5565C8, 0x5565D4),
    "VertexLighting": (0x185A00, 0x186260, 0x51D664),
    "FoliageWind": (
        0x189B38,
        0x1ED8F0,
        0x1EC160,
        0x1EC8F0,
        0x5565D4,
        0x51B8B0,
        0x4DB4C0,
        0x4DAE20,
        0x51CC98,
        0x519A00,
        0x4DB280,
        0x51CFE8,
        0x4AC628,
        0x4BC180,
        0x515260,
    ),
    "OotfEncounters": (
        0x5565D4,
        0x51B8B0,
        0x4FBAC8,
        0x4FE86C,
        0x4DE604,
        0x153828,
        0x4DC110,
        0x1B8330,
        0x396C80,
        0x170310,
        0x4FBC48,
        0x31A048,
        0x17E418,
        0x17A540,
        0x17EA70,
        0x142E50,
        0x1410FC,
        0x2DC168,
        0x13DE88,
        0x49E638,
        0x2DF290,
        0x392AA0,
        0x30386C,
        0x325500,
        0x181AD8,
        0x314AB0,
    ),
    "ModelLights": (0x129370, 0x1C4148, 0x1E9FA0, 0x1EDF90, 0x56B6C0),
    "ViewLayer": (0x112488, 0x1499C8, 0x149D10, 0x14B6B8, 0x5565D4),
    "MenuTypography": (0x285AA8, 0x286170, 0x2885C8, 0x2C8728, 0x43D340, 0x4FB60C, 0x5565C8, 0x5565D4),
    "InventoryTypography": (0x286170, 0x4EAC30, 0x4FB60C, 0x5565C8, 0x56CAD8),
    "SceneCamera": (
        0x139010,
        0x147690,
        0x161A78,
        0x1E8C78,
        0x1E93B8,
        0x1E97A0,
        0x430D68,
        0x43D340,
        0x43E4C8,
        0x4DAD58,
        0x4FB60C,
        0x5565C8,
    ),
    "SceneHooks": (
        0x106AA8,
        0x1392EC,
        0x139344,
        0x147690,
        0x1485C8,
        0x148710,
        0x152330,
        0x159670,
        0x178D98,
        0x178F28,
        0x18A700,
        0x18A854,
        0x18BB90,
        0x1C7410,
        0x1EC160,
        0x1EC8F0,
        0x1ED76C,
        0x1ED8F0,
        0x1F1420,
        0x4ACC40,
        0x4DADE8,
        0x4DAE20,
        0x4DB280,
        0x4DB4C0,
        0x4DC110,
        0x519A00,
        0x51B8B0,
        0x51CC98,
        0x51CFE8,
    ),
    "NativeMenuMouse": (
        0x4FB60C,
        0x5565C8,
        0x5565D4,
        0x2CC7C0,
        0x2BEC48,
        0x4FB19C,
        0x4E8C28,
        0x2885C8,
        0x2BCF80,
        0x4FB3D0,
    ),
    "SavePages": (
        0x43B1E8,
        0x4CE688,
        0x37E810,
        0x4FE3B8,
        0x54E3A0,
        0x54F040,
        0x4FB60C,
        0x5565C8,
        0x288658,
        0x2885C8,
        0x2BE528,
    ),
    # Menu object, formatter, option runner, input callbacks, world state, player stats and landing damage.
    "DebugMenu": (
        0x4E8D48,
        0x1D49F0,
        0x1D4580,
        0x131FF0,
        0x4E90C0,
        0x23CE18,
        0x4FB730,
        0x4FBAC8,
        0x4FE86C,
        0x2FC330,
        0x3D5710,
    ),
}
FEATURES = (*LEGACY_FEATURES, *REQUIREMENTS)
MOVIE_FIELDS = ("fps_index", "frame_count", "screen_entries", "screen_count", "fps_numerator", "fps_denominator")
AUDIO_FIELDS = ("option_stereo", "manager_stereo")
BOW_FIELDS = ("stand_motion", "shot_channel")
COMBAT_FIELDS = ("equipment_slots", "parry_flags", "combo_step")
FLOW_FIELDS = (
    "screen_id",
    "title_screen",
    "pause_screen",
    "menu_screens",
    "cursor_screens",
    "context_camera",
    "handle_inner",
    "inner_data",
    "camera_mode",
    "gameplay_modes",
)
CAMERA_FIELDS = (
    "context_camera",
    "context_actor",
    "context_resources",
    "context_targets",
    "context_target_count",
    "handle_inner",
    "inner_data",
    "handle_resource",
    "resource_count",
    "resource_table",
    "resource_stride",
    "resource_class",
    "dragon_class",
    "camera_flags",
    "camera_pitch",
    "camera_alternate_pitch",
    "camera_alternate_yaw",
    "camera_pitch_rate",
    "camera_yaw_rate",
    "camera_roll_rate",
    "camera_transform",
    "camera_mode",
    "camera_swing",
    "camera_swing_target",
    "camera_alternate_view",
    "camera_follow_rate",
    "camera_blend_timer",
    "player_transform",
    "player_flags",
    "player_flags2",
    "dragon_grounded",
    "player_target",
    "player_aim_anchor",
    "player_anchor_y",
    "player_vtable",
    "vtable_turn",
    "vtable_turn_this",
    "vtable_pitch",
    "vtable_pitch_this",
    "transform_position",
    "transform_right",
    "transform_back",
    "camera_orbit",
    "player_summon_state",
    "player_right_holder",
    "player_left_holder",
)
OBSERVER_FIELDS = (
    "rynn_class",
    "npc_self",
    "npc_health",
    "npc_max_health",
    "player_weapon",
    "player_active_weapon",
    "player_attack_state",
    "player_guard_flags",
    "player_animation",
    "dragon_state",
    "stats_hp",
    "stats_max_hp",
    "walk_mask",
    "guard_block_mask",
    "dragon_primary_mask",
    "dragon_secondary_mask",
    "transform_back_y",
    "transform_back_z",
)
SETTINGS_FIELDS = ("widget_id", "adjust_screen_widget", "adjust_screen_text")
FRAME_FIELDS = ("player_motion_flags",)
INVENTORY_CONTENT_FIELDS = ("spell_list", "spell_count", "spell_selection", "spell_owner_link")
SAVE_MENU_FIELDS = ("level_change_mode", "load_failure_property")
LOADING_MENU_FIELDS = ("measure_return", "draw_return", "alternate_draw_return", "engine_mode_flags")


def load_profile(registry_path, root, region):
    registry = json.loads(registry_path.read_text(encoding="utf-8"))
    if region not in registry["regions"]:
        raise ValueError(f"Unknown disc profile {region!r}; choose from {', '.join(registry['regions'])}")
    identity = registry["regions"][region]
    runtime_path = root / identity["runtime_profile"]
    runtime = json.loads(runtime_path.read_text(encoding="utf-8"))
    validate(region, identity, runtime)
    return identity, runtime


def number(value):
    return int(value, 0) if isinstance(value, str) else value


def validate(region, identity, runtime):
    if not re.fullmatch(r"[a-z][a-z0-9_-]*", region):
        raise ValueError("Invalid disc profile id")
    if identity["vmode"] not in ("PAL", "NTSC"):
        raise ValueError("Unknown video mode")
    identity_addresses = runtime["identity_addresses"]
    if type(identity_addresses) is not bool:
        raise ValueError("identity_addresses must be a boolean")
    # Only this exact reference executable may use identity translation and the
    # unported features. A new disc cannot silently inherit PAL object layouts.
    if (
        identity_addresses
        and identity["elf_sha256"] != "7d790b35733e3e7204df8db84f0ce55a81aa667d9b75c5f121066fc565883b8e"
    ):
        raise ValueError("Identity addresses require the verified reference ELF")
    features = runtime["features"]
    if len(features) != len(set(features)) or set(features) - set(FEATURES):
        raise ValueError("Duplicate or unknown feature")
    if not identity_addresses and set(features) & set(LEGACY_FEATURES):
        raise ValueError("Unported features still require the reference ELF layouts")
    if "BasicInput" in features and "AdvancedInput" in features:
        raise ValueError("BasicInput and AdvancedInput install competing pad hooks")
    if (
        set(features) & {"BasicInput", "AdvancedInput", "OptionsSettings", "DirectMouseLook"}
        and "InputFlow" not in features
    ):
        raise ValueError("Settings and basic input require InputFlow")
    if "DirectMouseLook" in features and not set(features) & {"BasicInput", "AdvancedInput"}:
        raise ValueError("DirectMouseLook requires an input integration")
    if "MovementInput" in features and "DirectMouseLook" not in features:
        raise ValueError("MovementInput requires DirectMouseLook")
    if "DirectCommands" in features and "MovementInput" not in features:
        raise ValueError("DirectCommands requires the profiled PadMgr and timer")
    if "BowEmptyQuiver" in features and "DirectMouseLook" not in features:
        raise ValueError("BowEmptyQuiver requires the profiled player layout")
    if "BowAim" in features and not {"DirectMouseLook", "MovementInput"} <= set(features):
        raise ValueError("BowAim requires the profiled camera, player and PadMgr layouts")
    if "MountedRiderRecovery" in features and "DirectMouseLook" not in features:
        raise ValueError("MountedRiderRecovery requires the profiled gameplay input boundary")
    if "DragonPitchHold" in features and "DirectMouseLook" not in features:
        raise ValueError("DragonPitchHold requires DirectMouseLook")
    if "DragonTargetLock" in features and "DirectMouseLook" not in features:
        raise ValueError("DragonTargetLock requires the profiled gameplay input boundary")
    if "GhostActors" in features and "DirectMouseLook" not in features:
        raise ValueError("GhostActors requires the profiled player layout")
    if "PeerSessions" in features and "GhostActors" not in features:
        raise ValueError("PeerSessions requires GhostActors")
    if "CampaignCoop" in features and "PeerSessions" not in features:
        raise ValueError("CampaignCoop requires PeerSessions")
    if "Arena" in features and not {"PeerSessions", "QuickSlots", "InventoryContentMouse"} <= set(features):
        raise ValueError("Arena requires PeerSessions, QuickSlots and InventoryContentMouse")
    if "ParryAudit" in features and not {"BowAim", "FrameRate"} <= set(features):
        raise ValueError("ParryAudit requires the profiled player motion layout")
    if "DualWield" in features and "DirectMouseLook" not in features:
        raise ValueError("DualWield requires the profiled weapon holders")
    if "MapMouse" in features and not {"InputFlow", "NativeMenuMouse"} <= set(features):
        raise ValueError("MapMouse requires InputFlow and NativeMenuMouse")
    if "InventoryGridMouse" in features and "NativeMenuMouse" not in features:
        raise ValueError("InventoryGridMouse requires NativeMenuMouse")
    if "InventoryContentMouse" in features and not {"InventoryGridMouse", "DirectMouseLook"} <= set(features):
        raise ValueError("InventoryContentMouse requires inventory and player layouts")
    if "InventoryViews" in features and not {"InventoryContentMouse", "MapMouse", "DualWield", "SceneCamera"} <= set(
        features
    ):
        raise ValueError("InventoryViews requires the inventory, map, equipment and renderer profiles")
    if "QuickSlots" in features:
        if "DirectMouseLook" not in features:
            raise ValueError("QuickSlots requires the profiled player and PadMgr state")
        move_flags = runtime.get("quick_slot_move_flags")
        if type(move_flags) is not int or move_flags % 4 or not 0 < move_flags < 0x2000:
            raise ValueError("QuickSlots requires an explicit player movement flags offset")
    if "DebugMenu" in features and not set(features) & {"BasicInput", "AdvancedInput"}:
        raise ValueError("DebugMenu requires an input integration")
    if "MovieSkip" in features and "MovieGuard" not in features:
        raise ValueError("MovieSkip requires MovieGuard")
    if "ModernTitle" in features and not {"InputFlow", "MovieGuard", "NativeOptions", "SavePages"} <= set(features):
        raise ValueError("ModernTitle requires InputFlow, MovieGuard, NativeOptions and SavePages")
    if set(features) & {"ModernSave", "ModernPause"} and "ModernTitle" not in features:
        raise ValueError("ModernSave and ModernPause require the hosted menu integration")
    if "SceneCamera" in features and "Widescreen" not in features:
        raise ValueError("SceneCamera requires the shared world render scope")
    if "SceneHooks" in features and "SceneCamera" not in features:
        raise ValueError("SceneHooks requires the shared scene camera")
    if set(features) & {"ClipSubtitles", "TextureBudget"} and "Lifecycle" not in features:
        raise ValueError("ClipSubtitles and TextureBudget require Lifecycle")
    if "GhostActors" in features and "Lifecycle" not in features:
        raise ValueError("GhostActors requires Lifecycle")
    if "LevelChange" in features and "Lifecycle" not in features:
        raise ValueError("LevelChange requires Lifecycle")
    if "DragonTargetLock" in features and "Lifecycle" not in features:
        raise ValueError("DragonTargetLock requires Lifecycle")
    if "ClipSubtitles" in features and "NarrationSubtitles" not in features:
        raise ValueError("ClipSubtitles requires the narration subtitle overlay")
    if "SoundDebug" in features and "AudioMix" not in features:
        raise ValueError("SoundDebug requires AudioMix")
    if "ViewDistance" in features and not {"ExtendedHeap", "Lifecycle"} <= set(features):
        raise ValueError("ViewDistance requires ExtendedHeap and Lifecycle")
    if "MenuTypography" in features and "SceneCamera" not in features:
        raise ValueError("MenuTypography requires the loading screen renderer scope")
    if type(runtime.get("language_count")) is not int or not 1 <= runtime["language_count"] <= 5:
        raise ValueError("Invalid language count")
    for feature, name, fields in (
        ("InputFlow", "input_flow", FLOW_FIELDS),
        ("OptionsSettings", "settings", SETTINGS_FIELDS),
        ("DirectMouseLook", "camera", CAMERA_FIELDS),
        ("FrameRate", "frame", FRAME_FIELDS),
        ("InventoryContentMouse", "inventory_content", INVENTORY_CONTENT_FIELDS),
        ("BowAim", "bow", BOW_FIELDS),
        ("Combat", "combat", COMBAT_FIELDS),
        ("ModernSave", "save_menu", SAVE_MENU_FIELDS),
        ("MenuTypography", "loading_menu", LOADING_MENU_FIELDS),
    ):
        needs_layout = feature in features or (feature == "FrameRate" and "BowEmptyQuiver" in features)
        needs_layout = needs_layout or (
            feature == "Combat" and bool({"DualWield", "ParryAudit", "Arena"} & set(features))
        )
        if not needs_layout:
            continue
        layout = runtime.get(name, {})
        if set(layout) != set(fields):
            raise ValueError(f"{feature} requires an explicit {name} layout")
        values = {key: number(value) for key, value in layout.items()}
        if any(type(n) is not int or n < 0 or n > 0xFFFFFFFF for n in values.values()):
            raise ValueError(f"Invalid {name} layout")
        if feature == "InputFlow":
            for key in ("screen_id", "context_camera", "handle_inner", "inner_data", "camera_mode"):
                if values[key] > 65532 or values[key] % 4:
                    raise ValueError("Invalid input flow offset")
            for key in ("title_screen", "pause_screen"):
                if values[key] >= 32 or not values["menu_screens"] & (1 << values[key]):
                    raise ValueError("Title and pause must be interactive screens")
            if values["menu_screens"] & ~values["cursor_screens"] or not values["gameplay_modes"]:
                raise ValueError("Invalid input flow masks")
        elif feature == "DirectMouseLook":
            for key, value in values.items():
                if key == "dragon_class":
                    continue
                alignment = (
                    2 if key in ("player_target", "handle_resource", "vtable_turn_this", "vtable_pitch_this") else 4
                )
                if value > 65535 or value % alignment:
                    raise ValueError("Invalid camera offset")
            for key in ("context_camera", "handle_inner", "inner_data", "camera_mode"):
                if values[key] != number(runtime["input_flow"][key]):
                    raise ValueError("Camera and input flow layouts disagree")
            if not values["resource_stride"]:
                raise ValueError("Invalid resource stride")
        elif feature == "FrameRate":
            offset = values["player_motion_flags"]
            if not 0 < offset <= 65532 or offset % 4:
                raise ValueError("Invalid frame-rate offset")
        elif feature in {"InventoryContentMouse", "BowAim", "Combat"}:
            if any(not 0 < offset <= 65532 or offset % 4 for offset in values.values()):
                raise ValueError(f"Invalid {name} offset")
        elif feature == "ModernSave":
            offset = values["level_change_mode"]
            if offset > 65532 or offset % 4 or not 0 < values["load_failure_property"] <= 65535:
                raise ValueError("Invalid save menu layout")
        elif feature == "MenuTypography":
            returns = [values[key] for key in LOADING_MENU_FIELDS[:3]]
            if any(not 0 < offset <= 65532 or offset % 4 for offset in returns) or returns != sorted(set(returns)):
                raise ValueError("Invalid loading menu return offsets")
            flags = values["engine_mode_flags"]
            if flags > 65532 or flags % 4:
                raise ValueError("Invalid loading menu engine flags offset")
        elif (
            values["widget_id"] > 65534
            or values["widget_id"] % 2
            or not 0 < values["adjust_screen_widget"] <= 65535
            or not 0 < values["adjust_screen_text"] <= 65535
        ):
            raise ValueError("Invalid settings layout")
    addresses = runtime["addresses"]
    pairs = [(number(a), number(b)) for a, b in addresses.items()]
    if len({a for a, _ in pairs}) != len(pairs):
        raise ValueError("Duplicate canonical address")
    if any(type(n) is not int or n < 0x100000 or n >= 0x2000000 or n % 4 for pair in pairs for n in pair):
        raise ValueError("Addresses must be aligned nonzero EE addresses")
    fixture = runtime.get("save_fixture")
    if fixture is not None:
        if set(fixture) != {"player_class", "camera_classes"} or not isinstance(fixture["camera_classes"], list):
            raise ValueError("Invalid save fixture metadata")
        classes = [fixture["player_class"], *fixture["camera_classes"]]
        if any(type(n) is not int or not 0 < n <= 0xFFFFFFFF for n in classes) or len(set(classes)) != len(classes):
            raise ValueError("Invalid serialized actor classes")
    observer = runtime.get("combat_observer")
    if "OotfEncounters" in features and (
        not isinstance(observer, dict)
        or not number(observer.get("player_active_weapon", 0))
        or "Lifecycle" not in features
    ):
        raise ValueError("OotfEncounters requires Lifecycle and the active item offset")
    if observer is not None:
        if set(observer) != set(OBSERVER_FIELDS):
            raise ValueError("Incomplete combat observer layout")
        for key, value in observer.items():
            value = number(value)
            if type(value) is not int or value < 0 or value > 0xFFFFFFFF:
                raise ValueError("Invalid combat observer value")
            if key != "rynn_class" and not key.endswith("_mask") and (value > 65532 or value % 4):
                raise ValueError("Invalid combat observer offset")
    required = set(BASELINE)
    if observer is not None:
        required.update((0x4FBAC8, 0x4FE86C, 0x4FBB34))
    for feature in features:
        required.update(REQUIREMENTS.get(feature, ()))
    if not identity_addresses and (missing := required - {a for a, _ in pairs}):
        raise ValueError(f"Missing verified addresses: {', '.join(hex(a) for a in sorted(missing))}")
    movie = runtime.get("movie", {})
    if set(features) & {"MoviePacing", "MovieGuard"}:
        if set(movie) != set(MOVIE_FIELDS):
            raise ValueError("Movie features require an explicit movie layout and frame rate")
        values = {key: number(value) for key, value in movie.items()}
        if any(type(n) is not int or n <= 0 or n > 1000000 for n in values.values()):
            raise ValueError("Invalid movie layout or frame rate")
        if any(values[key] % 4 for key in ("fps_index", "frame_count", "screen_entries")):
            raise ValueError("Movie offsets must be word aligned")
        if (
            values["screen_count"] > 256
            or max(values[k] for k in ("fps_index", "frame_count", "screen_entries")) > 65536
        ):
            raise ValueError("Movie layout exceeds supported bounds")
        if not 1 <= values["fps_numerator"] / values["fps_denominator"] <= 120:
            raise ValueError("Movie rate must be between 1 and 120 fps")
        if "MovieSkip" in features and values["screen_count"] <= 0x1E:
            raise ValueError("MovieSkip requires the intro and logo screen slots")
    if "StereoSync" in features:
        audio = runtime.get("audio", {})
        if set(audio) != set(AUDIO_FIELDS):
            raise ValueError("StereoSync requires an explicit audio layout")
        if any(type(n := number(value)) is not int or n <= 0 or n > 65536 or n % 4 for value in audio.values()):
            raise ValueError("Invalid audio layout")
        mapping = dict(pairs)
        for canonical, field in ((0x4DB4F0, "manager_stereo"), (0x4FB6D0, "option_stereo")):
            base = canonical if identity_addresses else mapping[canonical]
            if base + number(audio[field]) + 4 > 0x2000000:
                raise ValueError("Audio field exceeds EE memory")


def render(region, identity, runtime):
    strings = [region, identity["boot"], identity["serial"], identity["save_id"], identity["label"]]
    fields = ", ".join(json.dumps(s, ensure_ascii=True) for s in strings)
    features = "enabledFeatures({" + ", ".join(f"Feature::{f}" for f in runtime["features"]) + "})"
    movie = ", ".join(str(number(runtime.get("movie", {}).get(key, 0))) + "u" for key in MOVIE_FIELDS)
    audio = ", ".join(str(number(runtime.get("audio", {}).get(key, 0))) + "u" for key in AUDIO_FIELDS)
    flow = ", ".join(str(number(runtime.get("input_flow", {}).get(key, 0))) + "u" for key in FLOW_FIELDS)
    settings = ", ".join(str(number(runtime.get("settings", {}).get(key, 0))) + "u" for key in SETTINGS_FIELDS)
    camera = ", ".join(str(number(runtime.get("camera", {}).get(key, 0))) + "u" for key in CAMERA_FIELDS)
    frame = ", ".join(str(number(runtime.get("frame", {}).get(key, 0))) + "u" for key in FRAME_FIELDS)
    bow = ", ".join(str(number(runtime.get("bow", {}).get(key, 0))) + "u" for key in BOW_FIELDS)
    combat = ", ".join(str(number(runtime.get("combat", {}).get(key, 0))) + "u" for key in COMBAT_FIELDS)
    inventory_content = ", ".join(
        str(number(runtime.get("inventory_content", {}).get(key, 0))) + "u" for key in INVENTORY_CONTENT_FIELDS
    )
    save_menu = ", ".join(str(number(runtime.get("save_menu", {}).get(key, 0))) + "u" for key in SAVE_MENU_FIELDS)
    loading_menu = ", ".join(
        str(number(runtime.get("loading_menu", {}).get(key, 0))) + "u" for key in LOADING_MENU_FIELDS
    )
    active_item = number(runtime.get("combat_observer", {}).get("player_active_weapon", 0))
    pairs = sorted((number(a), number(b)) for a, b in runtime["addresses"].items())
    rows = "\n".join(f"    {{0x{a:08x}u, 0x{b:08x}u}}," for a, b in pairs)
    return (
        "// Generated from public disc metadata by generate_runtime_profile.py. Do not edit.\n#pragma once\n"
        f'static_assert(sizeof(drakan_input::CameraLayout) == {len(CAMERA_FIELDS)} * sizeof(uint32_t), "Update disc camera fields");\n'
        "namespace drakan_region {\n"
        f"inline constexpr Profile kProfile{{{fields}, {str(identity['vmode'] == 'NTSC').lower()},\n"
        f"    {str(runtime['identity_addresses']).lower()}, {features}, {{{movie}}}, {{{audio}}},\n"
        f"    {{{flow}}}, {{{settings}}}, {runtime['language_count']}u, {{{camera}}}, {{{frame}}}, {{{save_menu}}},\n"
        f"    {{{loading_menu}}}, {runtime.get('quick_slot_move_flags', 0)}u, {{{inventory_content}}}, {{{bow}}}, {{{combat}}}, {active_item}u}};\n"
        f"inline constexpr std::array<AddressPair, {len(pairs)}> kAddressPairs = {{{{\n{rows}\n}}}};\n"
        "} // namespace drakan_region\n"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--registry", type=Path, required=True)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--region", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        identity, runtime = load_profile(args.registry, args.root, args.region)
        content = render(args.region, identity, runtime)
    except (ValueError, KeyError, TypeError, OSError) as error:
        parser.exit(1, f"Disc profile: {error}\n")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.output.exists() or args.output.read_text(encoding="utf-8") != content:
        args.output.write_text(content, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
