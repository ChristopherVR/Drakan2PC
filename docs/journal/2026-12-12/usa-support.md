# USA saves, packs, foliage and converted encounters

## Windows tests

Both discs were rebuilt incrementally in their existing work folders. Runs used the deployed executables
and isolated cards. Evidence is under the ignored `build/harness` directory.

- `usa-wind-surdana` ran with foliage wind set to all. One interval counted 12,189 tree draws,
  1,344 plant draws and 379,240 leaf vertices. The engine wind vector changed between samples.
- `usa-campaign-active-07` loaded four crystal definitions and restored 91 Alwarren flame emitters.
  `usa-encounter-log-08` set both Rift Crystal switches to toggle mode.
- The first USA Rift World run found all four heads but two had no usable projectile. The PAL and USA packs
  assigned different IDs to the same named objects. The runtime now resolves their names during pack installation.
  `{pal,usa}-pack-lookup-12` found all four heads with valid projectile indices on each disc.
  These were direct level starts. Crystal use, gate progression, puzzle completion, attack behavior and the
  ending need separate checks.
- Address pairs for the world update and two item animation returns use offsets in matched functions.
  The active item field differs by four bytes and comes from each disc's combat observer layout.

## Imports

Simply renaming PAL slots produced a failed restore in two disposable runs. The serialized player record
has a variable prefix, a mapped controller vtable and an extra PAL word. The importer checks the prefix
and inventory sentinels, translates the vtable and removes the extra word in each RSG and RLT copy.
`usa-verified{1,13,2}-check` loaded Surdana, Shadowmire and Catacombs copies and wrote new quicksaves.
`usa-verified1-restart` reloaded the USA quicksave in a fresh process and saved again. Long-term quest
state, revisiting companion levels and other layouts remain unverified.

The texture importer compared both local ISOs with synthetic ZIP inputs. INTERFCE texture 9 sub 0 matched
and 97 sub 0 differed. The second conversion was rejected. This checks the original textures only.
Full campaigns must be converted from source for the selected ISO. Linux prompt and AppImage paths were
exercised with mocked builders.

USA to PAL imports passed quickload and quicksave in the Kragmor, Catacombs and Shadowmire
checks. The reverse conversion adds the PAL word. The editor tests opened both ISOs, loaded
every listed map present on each disc, checked item and journal catalogs and manifest targets,
round-tripped the player records and reopened edited stat.gold values on native and converted copies. USA has no English LEVELLST.TXT, so both editors use LVL headers there.

Of 98 interface texture entries, 92 matched. The generalized converter round-tripped a synthetic
wildcard override of entry 9 with both disc hashes and rejected entry 97. It checks the targeted
originals only. References inside new payloads still need in-game testing.
