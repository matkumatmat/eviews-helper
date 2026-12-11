#!/usr/bin/env bash
# eviews-clip-bridge: translate EViews (Wine) EMF clipboard copies into
# image/png so Wayland browsers (Firefox / Google Docs) can paste them
# with the exact displayed appearance. Generic: triggers on ANY
# WCF_ENHMETAFILE clipboard payload, not on app-specific content.
# Run it, then copy in EViews as usual; paste anywhere with Ctrl+V.
set -u
cd "$(dirname "$0")"
TMP="${TMPDIR:-/tmp}/eviews-clip-bridge"
mkdir -p "$TMP"
STATE="$TMP/last.hash"
: >"$STATE"

winpath() { printf 'Z:%s' "$(printf '%s' "$1" | sed 's|/|\\|g')"; }

while true; do
  types="$(wl-paste --list-types 2>/dev/null || true)"
  if grep -qx "WCF_ENHMETAFILE" <<<"$types"; then
    wl-paste --type "WCF_ENHMETAFILE" >"$TMP/clip.emf" 2>/dev/null
    if [ -s "$TMP/clip.emf" ]; then
      hash="$(sha256sum "$TMP/clip.emf" | cut -d' ' -f1)"
      if [ "$hash" != "$(cat "$STATE")" ]; then
        WINEDEBUG=-all wine emf2png.exe.so "$(winpath "$TMP/clip.emf")" "$(winpath "$TMP/clip.png")" 3 >/dev/null 2>&1
        rc=$?
        if [ "$rc" -eq 0 ] && [ -s "$TMP/clip.png" ]; then
          echo "$hash" >"$STATE"
          wl-copy --type image/png <"$TMP/clip.png"
          echo "bridge: EMF -> image/png ready ($(stat -c%s "$TMP/clip.png") bytes)"
        elif [ "$rc" -eq 2 ] && [ -s "$TMP/clip.png" ]; then
          echo "$hash" >"$STATE"
          wl-copy --type image/bmp <"$TMP/clip.png"
          echo "bridge: EMF -> image/bmp ready (PNG encoder fallback)"
        else
          echo "bridge: render failed (rc=$rc)" >&2
        fi
      fi
    fi
  else
    : >"$STATE"
  fi
  sleep 0.7
done
