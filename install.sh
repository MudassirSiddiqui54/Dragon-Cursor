#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
if [[ "$(kwin_wayland --version)" != "kwin 6.8.3" || "$(uname -m)" != x86_64 ]]; then
    echo "This build requires KWin 6.8.3 on x86-64." >&2
    exit 1
fi
sha256sum --check SHA256SUMS
root=/usr/lib/qt6/plugins/kwin/effects
if [[ "$#" == 2 && "$1" == --stage ]]; then
    root="$2"
    install_cmd=()
elif [[ "$#" == 0 ]]; then
    install_cmd=(sudo)
else
    echo "Usage: bash install.sh [--stage DIRECTORY]" >&2
    exit 1
fi
# Replace the on-disk files by rename so a running session retains its mapped binaries.
for file in configs/kwin_desktopdragon_config.so plugins/desktopdragon.so; do
    "${install_cmd[@]}" install -D -m 0644 "$file" "$root/$file.new"
    "${install_cmd[@]}" mv -fT -- "$root/$file.new" "$root/$file"
done
echo "Desktop Dragon 1.2.0 installed in $root"
