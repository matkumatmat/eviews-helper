#!/usr/bin/env bash
# Reproduction test: clipboard copied from EViews must offer a web-consumable
# image type so Firefox / Google Docs can paste it with identical appearance.
# Precondition: user has just copied a table from EViews (either copy mode).
set -u
types="$(wl-paste --list-types 2>/dev/null)"
echo "Clipboard types:"
echo "$types"
if grep -qx "image/png" <<<"$types"; then
  echo "PASS: image/png available for paste"
  exit 0
fi
if grep -qx "WCF_ENHMETAFILE" <<<"$types"; then
  echo "FAIL: EViews EMF present but no image/png; browser paste will be empty"
  exit 1
fi
echo "SKIP: clipboard holds neither EViews EMF nor PNG (copy a table in EViews first)"
exit 2
