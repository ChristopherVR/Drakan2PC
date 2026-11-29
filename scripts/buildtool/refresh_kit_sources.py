"""Make timestamp-preserving kit overlays visible to incremental C++ builds."""

import argparse
import os
import sqlite3
import time
from contextlib import closing
from datetime import datetime
from hashlib import file_digest
from pathlib import Path

SOURCE_DIRS = ("cmake", "configs", "deps", "ps2recomp", "runtime", "third_party")
ROOT_SOURCES = ("CMakeLists.txt", "CMakePresets.json")
# The ZIP writer gives every entry the same DOS timestamp (1980-01-01).
ZIP_TIMESTAMP_LIMIT_NS = int(datetime(1981, 1, 1).timestamp()) * 1_000_000_000


def source_files(root):
    for name in ROOT_SOURCES:
        path = root / name
        if path.is_file():
            yield path
    for directory in SOURCE_DIRS:
        for path in (root / directory).rglob("*"):
            if path.is_file():
                yield path


def refresh_sources(root):
    state = root / "build" / "kit-source-times.sqlite3"
    state.parent.mkdir(exist_ok=True)
    refreshed = 0
    # The timestamps belong to the kit, which can supply more than one WorkDir.
    with closing(sqlite3.connect(state, timeout=30)) as db, db:
        db.execute("BEGIN IMMEDIATE")
        db.execute("CREATE TABLE IF NOT EXISTS sources (path TEXT PRIMARY KEY, mtime_ns INTEGER, digest TEXT)")
        previous = {name: (mtime, digest) for name, mtime, digest in db.execute("SELECT * FROM sources")}
        current = {}
        for path in source_files(root):
            name = path.relative_to(root).as_posix()
            stat = path.stat()
            mtime = stat.st_mtime_ns
            from_zip = mtime < ZIP_TIMESTAMP_LIMIT_NS
            old = previous.get(name)
            if old and mtime == old[0] and not from_zip:
                current[name] = old
                continue
            with path.open("rb") as stream:
                digest = file_digest(stream, "sha256").hexdigest()
            if from_zip:
                if old and old[1] == digest:
                    mtime = old[0]
                else:
                    mtime = time.time_ns()
                    refreshed += 1
                os.utime(path, ns=(stat.st_atime_ns, mtime))
                mtime = path.stat().st_mtime_ns
            current[name] = (mtime, digest)
        if current != previous:
            db.execute("DELETE FROM sources")
            db.executemany("INSERT INTO sources VALUES (?, ?, ?)", ((name, *data) for name, data in current.items()))
    return refreshed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="builder kit directory")
    count = refresh_sources(parser.parse_args().root)
    if count:
        print(f"Refreshed C++ build timestamps for {count} files from the builder ZIP.")
