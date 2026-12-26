#!/usr/bin/env bash
# Usage: ./sweep.sh capture.dat [baud] [sample_rate]
set -euo pipefail

file="${1:-capture.dat}"
baud="${2:-500}"
fs="${3:-44100}"

BIN="${BIN:-./replay_capture}"
if [[ ! -x "$BIN" ]]; then
    echo "replay_capture not built; run cmake --build build first (or set BIN=/path/to/replay_capture)" >&2
    exit 1
fi

echo "sweep: $file baud=$baud fs=$fs"
for th in 0.02 0.05 0.08 0.10 0.15 0.20 0.25 0.30 0.40 0.50; do
    out=$("$BIN" "$file" "$baud" "$fs" 0 "$th" 2>/dev/null | grep '^RESULT:' || true)
    printf 'threshold %.2f : %s\n' "$th" "${out:-0 packets}"
done