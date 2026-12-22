#!/usr/bin/env bash
set -euo pipefail

# Resumable parallel 16-chunk Vulkan 1080p render & lossless audio mux pipeline.
# Usage:
#   bash render_all.sh              # render all missing chunks (4 concurrent workers) + mux final MP4
#   bash render_all.sh 0 7          # render chunks 0..7 only (no mux yet)
#   bash render_all.sh 8 15 --mux   # render chunks 8..15 + concat & mux final MP4

REPO_DIR="/home/antigravity/JohanBaskovec/educational_videos"
VID_DIR="$REPO_DIR/videos/how-speakers-work"
OUT_DIR="$VID_DIR/output"
SCENES_JSON="$VID_DIR/voiceover_fr/scenes_fr.json"
ASSETS_DIR="$VID_DIR/assets"
AUDIO_M4A="$OUT_DIR/master_audio_fr.m4a"
FINAL_MP4="$OUT_DIR/how_speakers_work_16x9_youtube_fr.mp4"

FPS=30
MSAA=2
CRF=19
MAXRATE=4200
TOTAL_CHUNKS=16
MAX_JOBS=4

C_START="${1:-0}"
C_END="${2:-$((TOTAL_CHUNKS - 1))}"
DO_MUX="${3:-auto}"

TOTAL_DUR=$(python3 -c "import json; print(json.load(open('$SCENES_JSON'))['total_dur'])")
TOTAL_FRAMES=$(python3 -c "import math; print(int(round($TOTAL_DUR * $FPS)))")
CHUNK_SIZE=$(( (TOTAL_FRAMES + TOTAL_CHUNKS - 1) / TOTAL_CHUNKS ))

TMP_DIR="/tmp/spk_chunks_persist"
mkdir -p "$TMP_DIR" "$OUT_DIR"

echo "Timeline: ${TOTAL_DUR}s (${TOTAL_FRAMES} frames @ ${FPS}fps, ${MSAA}x MSAA) | Chunks ${C_START}..${C_END} of ${TOTAL_CHUNKS}"

cd "$REPO_DIR/c_vulkan"

run_chunk() {
    local c=$1
    local sf=$(( c * CHUNK_SIZE ))
    local ef=$(( (c + 1) * CHUNK_SIZE ))
    if (( ef > TOTAL_FRAMES )); then ef=$TOTAL_FRAMES; fi
    if (( sf >= ef )); then return 0; fi
    local out_c
    out_c=$(printf "%s/chunk_%02d.mp4" "$TMP_DIR" "$c")
    local done_flag="${out_c}.done"
    if [[ -f "$done_flag" && -s "$out_c" ]]; then
        echo "[skip] chunk $c already complete"
        return 0
    fi
    rm -f "$out_c" "$done_flag"
    echo "[start] chunk $c: frames [$sf..$ef)"
    LP_NUM_THREADS=1 ./speakers_vk \
        --scenes-json "$SCENES_JSON" \
        --assets-dir "$ASSETS_DIR" \
        --out "$out_c" \
        --fps "$FPS" --msaa "$MSAA" --crf "$CRF" --maxrate "$MAXRATE" \
        --start-frame "$sf" --end-frame "$ef" > "${out_c}.log" 2>&1
    touch "$done_flag"
    echo "[done]  chunk $c: $(tail -n 1 "${out_c}.log")"
}

# Run up to MAX_JOBS chunks concurrently
ACTIVE_PIDS=()
for ((c=C_START; c<=C_END; c++)); do
    run_chunk "$c" &
    ACTIVE_PIDS+=($!)
    if (( ${#ACTIVE_PIDS[@]} >= MAX_JOBS )); then
        wait "${ACTIVE_PIDS[0]}"
        ACTIVE_PIDS=("${ACTIVE_PIDS[@]:1}")
    fi
done
for pid in "${ACTIVE_PIDS[@]}"; do
    wait "$pid"
done

if [[ "$DO_MUX" == "--mux" ]] || [[ "$DO_MUX" == "auto" && "$C_START" == "0" && "$C_END" == "$((TOTAL_CHUNKS - 1))" ]]; then
    CONCAT_LIST="$TMP_DIR/concat.txt"
    : > "$CONCAT_LIST"
    for ((c=0; c<TOTAL_CHUNKS; c++)); do
        local_c=$(printf "%s/chunk_%02d.mp4" "$TMP_DIR" "$c")
        if [[ ! -f "${local_c}.done" ]]; then
            echo "ERROR: missing chunk $c ($local_c) before mux!" >&2
            exit 1
        fi
        echo "file '$local_c'" >> "$CONCAT_LIST"
    done
    echo "Concatenating ${TOTAL_CHUNKS} chunks & muxing with 48 kHz Stereo master audio -> $FINAL_MP4"
    ffmpeg -y -loglevel warning \
        -f concat -safe 0 -i "$CONCAT_LIST" \
        -i "$AUDIO_M4A" \
        -map 0:v:0 -map 1:a:0 \
        -c:v copy -c:a copy \
        -shortest -movflags +faststart \
        "$FINAL_MP4"
    ls -lh "$FINAL_MP4"
    echo "SUCCESS! Final YouTube 16:9 FR master ready: $FINAL_MP4"
fi
