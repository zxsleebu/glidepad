#!/usr/bin/env bash
# Build in a private copy. Never install or change the supplied libinput tree.
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
usage() {
    echo 'Usage: bash tools/build.sh LIBINPUT_SOURCE [--elan-309f] [--patch PATH]...' >&2
    exit 2
}
(( $# )) || usage
source_dir=$(cd -- "$1" && pwd -P)
shift
patches=("$root/glidepad.patch")
while (( $# )); do
    case $1 in
        --elan-309f) patches+=("$root/patches/elan-309f.patch") ;;
        --patch) (( $# > 1 )) || usage; shift; patches+=("$1") ;;
        *) usage ;;
    esac
    shift
done
grep -Eq "^[[:space:]]*version[[:space:]]*:[[:space:]]*'1[.]31[.]3'" "$source_dir/meson.build" &&
    [[ -f $source_dir/src/evdev-mt-touchpad.c ]] ||
    { echo 'Expected a clean libinput 1.31.3 source tree.' >&2; exit 1; }
for file in "${patches[@]}"; do
    [[ -f $file && -r $file ]] || { echo "Cannot read $file" >&2; exit 1; }
done
case "$root/" in "$source_dir/"*) echo 'Keep Glidepad outside the libinput tree.' >&2; exit 1 ;; esac
work=$(mktemp -d "$root/result-build-XXXXXXXX")
echo "Build directory: $work"
cp -R "$source_dir" "$work/source"
chmod -R u+w "$work/source"
for file in "${patches[@]}"; do
    patch --batch --forward --fuzz=0 -p1 -d "$work/source" < "$file"
done
python3 "$root/tests/run.py" "$work/source"
meson setup "$work/build" "$work/source" -Dtests=false -Ddebug-gui=false -Ddocumentation=false
meson compile -C "$work/build" input
