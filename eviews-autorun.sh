#!/usr/bin/env bash
# eviews-autorun: supervisor for eviews-clip-bridge.
# Starts the bridge only while an EViews Windows process is alive, and
# stops it when EViews exits. Detection matches the process command line
# by program name pattern, never by install path or Wine prefix, so any
# EViews version in any prefix works.
set -u
cd "$(dirname "$0")"
PIDFILE="${TMPDIR:-/tmp}/eviews-clip-bridge.pid"
LOG="${TMPDIR:-/tmp}/eviews-clip-bridge.log"
PATTERN='[Ee][Vv]iews[^ ]*\.exe'

bridge_alive() { [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; }

while true; do
  if pgrep -f "$PATTERN" >/dev/null 2>&1; then
    if ! bridge_alive; then
      setsid -f sh -c 'echo $$ >"$1"; exec bash "$2"' _ "$PIDFILE" "$PWD/eviews-clip-bridge.sh" </dev/null >>"$LOG" 2>&1
      echo "autorun: EViews detected, bridge started"
    fi
  else
    if bridge_alive; then
      kill -- -"$(cat "$PIDFILE")" 2>/dev/null || true
      rm -f "$PIDFILE"
      echo "autorun: EViews closed, bridge stopped"
    fi
  fi
  sleep 2
done
