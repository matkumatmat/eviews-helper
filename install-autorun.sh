#!/usr/bin/env bash
# Install (or refresh) the auto-run supervisor for this repo location.
# Safe to re-run after moving the repo: paths are generated, never stored.
set -eu
cd "$(dirname "$0")"

if [ ! -f emf2png.exe.so ]; then
  echo "Building emf2png helper..."
  winegcc -o emf2png.exe emf2png.c -lgdiplus -lgdi32
fi
chmod +x eviews-clip-bridge.sh eviews-autorun.sh test_clipboard.sh

UNIT="$HOME/.config/systemd/user/eviews-helper-autorun.service"
mkdir -p "$(dirname "$UNIT")"
sed "s|@REPO_DIR@|$PWD|g" eviews-helper-autorun.service >"$UNIT"
systemctl --user daemon-reload
systemctl --user enable --now eviews-helper-autorun.service
echo "Installed: $UNIT"
systemctl --user --no-pager status eviews-helper-autorun.service | head -n 8
