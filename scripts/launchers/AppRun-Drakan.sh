#!/bin/sh
set -eu

appdir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
state=${XDG_DATA_HOME:-$HOME/.local/share}/drakanpc/appimage
disc=${DRAKAN_ISO:-}
if [ -n "${1:-}" ] && [ "${1#-}" = "$1" ]; then
    disc=$1
    shift
elif [ -z "$disc" ] && [ -r "$state/iso-path" ]; then
    IFS= read -r disc < "$state/iso-path" || true
fi
if [ ! -f "$disc" ] || [ ! -r "$disc" ]; then
    if [ -t 0 ]; then
        printf 'Path to your PAL Drakan ISO: '
        IFS= read -r disc || exit 2
    fi
    if [ ! -f "$disc" ] || [ ! -r "$disc" ]; then
        printf 'Usage: %s /path/to/Drakan.iso\n' "${APPIMAGE:-$0}" >&2
        exit 2
    fi
fi

export DRAKAN_ISO
DRAKAN_ISO=$(realpath -- "$disc")
export DRAKAN_INI="${DRAKAN_INI:-$state/drakan.ini}"
export DRAKAN_INPUT_INI="${DRAKAN_INPUT_INI:-$state/drakan_input.ini}"
export DRAKAN_NATIVE_OPTIONS_INI="${DRAKAN_NATIVE_OPTIONS_INI:-$state/drakan_native_options.ini}"
export DRAKAN_MULTIPLAYER_INI="${DRAKAN_MULTIPLAYER_INI:-$state/multiplayer.ini}"
export DRAKAN_MEMCARD_DIR="${DRAKAN_MEMCARD_DIR:-$state/mc0}"
export DRAKAN_LOG_DIR="${DRAKAN_LOG_DIR:-$state}"
export DRAKAN_MODS="${DRAKAN_MODS:-$state/mods}"
export DRAKAN_CHECK_FOR_UPDATES=0

mkdir -p -- "$state" "$DRAKAN_MEMCARD_DIR" "$DRAKAN_MODS" "$DRAKAN_LOG_DIR"
scratch=$(mktemp -d -- "$state/.launch.XXXXXX")
cleanup() {
    rm -f -- "$scratch/iso-path" "$scratch/drakan-character-motion.zip" "$scratch/mods.ini" "$scratch/restart"
    rmdir -- "$scratch"
}
trap cleanup EXIT
printf '%s\n' "$DRAKAN_ISO" > "$scratch/iso-path"
mv -f -- "$scratch/iso-path" "$state/iso-path"

if [ "$DRAKAN_MODS" = "$state/mods" ] && [ -f "$appdir/mods/drakan-character-motion.zip" ]; then
    for name in drakan-character-motion.zip mods.ini; do
        if [ ! -e "$DRAKAN_MODS/$name" ]; then
            cp -- "$appdir/mods/$name" "$scratch/$name"
            ln -- "$scratch/$name" "$DRAKAN_MODS/$name" || [ -f "$DRAKAN_MODS/$name" ]
        fi
    done
fi
cd -- "$state"
# Keep AppRun alive across settings restarts so the runtime keeps the payload mounted or extracted.
export DRAKAN_APPIMAGE_RESTART="$scratch/restart"
while :; do
    "$appdir/drakan" "$@" || exit "$?"
    [ -f "$DRAKAN_APPIMAGE_RESTART" ] || exit 0
    rm -f -- "$DRAKAN_APPIMAGE_RESTART"
done
