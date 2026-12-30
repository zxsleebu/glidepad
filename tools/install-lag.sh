#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
umask 077
app="$HOME/.local/share/glidepad-lag"
units="$HOME/.local/share/systemd/user"
name=glidepad-lag.service
mkdir -p "$app" "$units/default.target.wants"
install -m 600 lag.py "$app/lag.py"
install -m 600 "$name" "$units/$name"
if [[ ! -L "$units/default.target.wants/$name" ]]; then
    ln -s "../$name" "$units/default.target.wants/$name"
fi
systemctl --user daemon-reload
systemctl --user restart "$name"
systemctl --user is-active "$name"
