#!/usr/bin/env bash
# One foreground ELAN1200 calibration on the NixOS test laptop.
set -euo pipefail
cd -- "$(dirname -- "$0")"
if (( EUID == 0 )); then
    echo 'Запусти без sudo. Если понадобится доступ, скрипт запросит его сам.' >&2
    exit 1
fi

demo=false
mode=
for option in "$@"; do
    case "$option" in
        --demo) demo=true ;;
        --noise|--cadence) [[ -z $mode ]] || { echo "Choose one mode." >&2; exit 1; }
                            mode=$option ;;
        *) echo "bash tools/calibrate.sh [--demo] [--noise | --cadence]" >&2; exit 1 ;;
    esac
done
nix build --impure -f calibrate.nix -o ../result-calibrate
[[ -n $mode ]] || mode=--noise
command=("$PWD/../result-calibrate/bin/glidepad-python" "$PWD/calibrate_gui.py" "$mode")
if [[ $demo == true ]]; then exec "${command[@]}" --demo; fi

sys=/sys/class/hidraw/hidraw0/device
grep -Fxq HID_ID=0018:000004F3:0000309F "$sys/uevent" ||
    { echo 'На hidraw0 не найден ELAN1200.' >&2; exit 1; }
events=()
for node in "$sys"/input/input*/event*; do
    if [[ -f $node/device/name && $(<"$node/device/name") == 'ELAN1200:00 04F3:309F Touchpad' ]]; then
        events+=("/dev/input/${node##*/}")
    fi
done
if (( ${#events[@]} != 1 )) || [[ ! -c ${events[0]} || -L ${events[0]} ]]; then
    echo 'Не найден однозначный узел ELAN Touchpad.' >&2
    exit 1
fi
event=${events[0]}
if [[ -r /dev/hidraw0 && -r $event ]]; then
    "${command[@]}" 3</dev/hidraw0 4<"$event"
else
    echo "sudo откроет ELAN и $event. Доступ нужен только на время диагностики."
    # Restore the user desktop environment only after dropping privileges.
    desktop=()
    for key in HOME USER LANG PATH XDG_RUNTIME_DIR WAYLAND_DISPLAY DISPLAY XAUTHORITY \
               DBUS_SESSION_BUS_ADDRESS XDG_DATA_DIRS XDG_CURRENT_DESKTOP; do
        if [[ -v $key ]]; then desktop+=("$key=${!key}"); fi
    done
    /run/wrappers/bin/sudo /run/current-system/sw/bin/sh -c '
        event=$1
        shift
        exec /run/current-system/sw/bin/setpriv --reuid="$SUDO_UID" --regid="$SUDO_GID" \
            --clear-groups --no-new-privs /run/current-system/sw/bin/env -i "$@" 3</dev/hidraw0 4<"$event"' \
        sh "$event" "${desktop[@]}" "${command[@]}"
fi
