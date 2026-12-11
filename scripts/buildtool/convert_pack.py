"""Convert an English override ZIP between PAL and USA after checking both discs."""

import argparse
import json
import re
import struct
import tomllib
import zipfile
from contextlib import ExitStack
from pathlib import Path

from prepare_iso import SECTOR, Iso, read_verified_boot

OVERRIDE = re.compile(r"overrides/([A-Z0-9_-]+\.[A-Z0-9]+)/([0-9a-f]{4})_(\d+)_(\d+|x)\.bin", re.I | re.ASCII)


def profile_hash(profile):
    h = 1469598103934665603  # Match ModPack.cpp and the editor's nonstandard FNV seed.
    for byte in (profile["serial"] + "|" + profile["save_id"]).encode("ascii"):
        h = ((h ^ byte) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return f"{h or 1:016x}"


def containers(iso):
    # Overrides are keyed by basename. Reject names with multiple possible originals.
    result = {}
    pending = [iso.lookup("ENGLISH")]
    visited = set()
    while pending:
        node = pending.pop()
        if node[1] in visited or len(visited) >= 4096:
            raise ValueError("Invalid ISO directory tree")
        visited.add(node[1])
        for child in iso.children(node):
            if child[3]:
                pending.append(child)
            else:
                result[child[0]] = None if child[0] in result else child
    return result


def entry_index(iso, node):
    if not node:
        raise ValueError("Missing or ambiguous container")
    name, sector, size, _ = node
    base = sector * SECTOR
    magic, version, offset, count = struct.unpack("<4sHII", iso.read(base, 14))
    if size < 14 or magic != b"SRSC" or version != 0x101 or count > 65536 or offset + count * 14 > size:
        raise ValueError(f"Invalid {name} index")
    entries = {}
    for kind, item, sub, start, length in struct.iter_unpack("<HHHII", iso.read(base + offset, count * 14)):
        key = kind, item, sub
        if start + length > size:
            raise ValueError(f"Invalid {name} entry")
        entries[key] = None if key in entries or not length else (base + start, length)
    return entries


def check_override(path, discs, files, indexes, seen):
    match = OVERRIDE.fullmatch(path)
    if not match:
        raise ValueError("Unsupported pack member")
    name, kind, item, sub = match.groups()
    name = name.upper()
    prefix = int(kind, 16), int(item)
    sub = None if sub.lower() == "x" else int(sub)
    if (name, prefix, sub) in seen:
        raise ValueError("Duplicate override")
    seen.add((name, prefix, sub))
    if name not in indexes:
        indexes[name] = [entry_index(d, f.get(name)) for d, f in zip(discs, files, strict=True)]
    left, right = indexes[name]
    if sub is None:
        keys = {k for k in left if k[:2] == prefix}
        if not keys or keys != {k for k in right if k[:2] == prefix}:
            raise ValueError("Wildcard matches different entries")
    else:
        keys = {(*prefix, sub)}
    for key in keys:
        a, b = left.get(key), right.get(key)
        if not a or not b:
            raise ValueError("Missing or ambiguous original")
        if a[1] != b[1]:
            raise ValueError("Original sizes differ")
        for offset in range(0, a[1], 65536):
            size = min(65536, a[1] - offset)
            if discs[0].read(a[0] + offset, size) != discs[1].read(b[0] + offset, size):
                raise ValueError("Original entries differ")


def convert(source, output, discs):
    with zipfile.ZipFile(source) as pack:
        members = [m for m in pack.infolist() if not m.is_dir()]
        manifests = [m for m in members if m.filename in ("mod.json", "mod.toml")]
        if len(manifests) != 1 or len(members) < 2 or sum(m.file_size for m in members) > 256 * 1024**2:
            raise ValueError("Expected an override ZIP with one root manifest and up to 256 MiB of data")
        manifest = manifests[0]
        parse = tomllib.loads if manifest.filename == "mod.toml" else json.loads
        meta = parse(pack.read(manifest).decode("utf-8-sig"))
        profiles = json.loads(Path(__file__).with_name("regions.json").read_text("utf8"))["regions"]
        target = meta.get("target") if isinstance(meta, dict) else None
        if not isinstance(target, dict) or set(target) - {"profile", "hash"} or "campaign" in meta:
            raise ValueError("Expected a single-disc override pack")
        region = target.get("profile")
        if region not in ("pal", "usa") or ("hash" in target and target["hash"] != profile_hash(profiles[region])):
            raise ValueError("Expected a matching PAL or USA profile and disc hash")
        other = "usa" if region == "pal" else "pal"
        files = [containers(d) for d in discs]
        indexes = {}
        seen = set()
        errors = []
        for member in members:
            if member is manifest:
                continue
            try:
                check_override(member.filename, discs, files, indexes, seen)
            except ValueError as exc:
                errors.append(f"{member.filename}: {exc}")
        if errors:
            raise ValueError("Rebuild these entries against the destination ISO:\n" + "\n".join(errors))
        meta["target"] = {"profile": other, "hash": profile_hash(profiles[other])}
        with output.open("xb") as stream:
            try:
                with zipfile.ZipFile(stream, "w", zipfile.ZIP_DEFLATED) as dest:
                    dest.writestr("mod.json", json.dumps(meta, ensure_ascii=False))
                    for member in members:
                        if member is not manifest:
                            dest.writestr(member.filename, pack.read(member))
            except Exception:
                stream.close()
                output.unlink()
                raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("pal_iso", "usa_iso", "source", "output"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    try:
        with ExitStack() as stack:
            discs = []
            for region, path in (("pal", args.pal_iso), ("usa", args.usa_iso)):
                if read_verified_boot(path)[0] != region:
                    raise ValueError(f"Expected {region} disc at {path}")
                disc = Iso(path)
                stack.callback(disc.file.close)
                discs.append(disc)
            convert(args.source, args.output, discs)
    except (OSError, ValueError, TypeError, zipfile.BadZipFile, RuntimeError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
