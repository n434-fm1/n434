#!/bin/sh
# ijk.sh - fixed test set: run all host scripts and make a fingerprint (md5) of the sound and the screens.
#   sh tools/n434/ijk.sh maak       -> tools/n434/ijk.txt (the reference)
#   sh tools/n434/ijk.sh vergelijk  -> what sounds or looks different from the reference
# Expects build/host/n434 (make it with tests/run_host.sh).
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
IJK="$ROOT/tools/n434/ijk.txt"
OUT=$(mktemp -d)
for t in "$ROOT"/tests/n434/scripts/*.txt; do
    n=$(basename "$t" .txt)
    "$ROOT/build/host/n434" "$OUT/$n" "$t" > "$OUT/$n.log" 2>&1
    echo "$n wav $(md5sum < "$OUT/$n.wav" | cut -c1-12)"
    for p in "$OUT/$n"-*.ppm; do [ -f "$p" ] && echo "$n $(basename "$p" .ppm | sed "s/^$n-//") $(md5sum < "$p" | cut -c1-12)"; done
done > "$OUT/nu.txt"
case "$1" in
    maak) cp "$OUT/nu.txt" "$IJK"; echo "reference: $(wc -l < "$IJK") fingerprints" ;;
    *) if diff "$IJK" "$OUT/nu.txt" > "$OUT/d.txt"; then echo "same as the reference"; else grep '^[<>]' "$OUT/d.txt" | awk '{print "DIFFERENT: " $2 " " $3}' | sort -u; fi ;;
esac
rm -rf "$OUT"
