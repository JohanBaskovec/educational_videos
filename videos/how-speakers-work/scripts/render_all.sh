#!/usr/bin/env bash
set -euo pipefail

# Thin wrapper for 'how-speakers-work' delegating to shared scripts/render_chunks.sh
REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
VID_DIR="$REPO_DIR/videos/how-speakers-work"
SCENES_JSON="$VID_DIR/voiceover_fr/scenes_fr.json"
DUR=$(python3 -c "import json; print(json.load(open('$SCENES_JSON'))['total_dur'])")

C_START="${1:-0}"
C_END="${2:-15}"
MUX_ARG="${3:-auto}"
[[ "$MUX_ARG" == "--mux" ]] && MUX_ARG="yes"

exec bash "$REPO_DIR/scripts/render_chunks.sh" \
    --binary speakers_vk \
    --duration "$DUR" \
    --audio "$VID_DIR/output/master_audio_fr.m4a" \
    --out "$VID_DIR/output/how_speakers_work_16x9_youtube_fr.mp4" \
    --extra-args "--scenes-json $SCENES_JSON --assets-dir $VID_DIR/assets" \
    --tmp-dir /tmp/spk_chunks_persist \
    --chunks 16 --jobs 4 --msaa 2 --crf 19 --maxrate 4200 \
    --start-chunk "$C_START" --end-chunk "$C_END" --mux "$MUX_ARG"
