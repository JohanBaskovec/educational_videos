#!/usr/bin/env bash
set -euo pipefail

# Generic resumable parallel multi-chunk Vulkan 1080p render & lossless audio mux runner.
# Usage:
#   bash scripts/render_chunks.sh \
#     --binary speakers_vk \
#     --duration 826.374 \
#     --audio videos/how-speakers-work/output/master_audio_fr.m4a \
#     --out videos/how-speakers-work/output/how_speakers_work_16x9_youtube_fr.mp4 \
#     [--extra-args "--scenes-json ... --assets-dir ..."] \
#     [--chunks 16] [--jobs 4] [--start-chunk 0] [--end-chunk 15] [--mux auto|yes|no] \
#     [--tmp-dir /tmp/vk_chunks] [--fps 30] [--msaa 2] [--crf 19] [--maxrate 4200]

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BINARY=""
DURATION=""
AUDIO_PATH=""
FINAL_MP4=""
EXTRA_ARGS=""
TOTAL_CHUNKS=16
MAX_JOBS=4
C_START=0
C_END=""
DO_MUX="auto"
TMP_DIR="/tmp/vk_chunks_persist"
FPS=30
MSAA=1
CRF=19
MAXRATE=4200

while [[ $# -gt 0 ]]; do
    case "$1" in
        --binary)      BINARY="$2"; shift 2 ;;
        --duration)    DURATION="$2"; shift 2 ;;
        --audio)       AUDIO_PATH="$2"; shift 2 ;;
        --out)         FINAL_MP4="$2"; shift 2 ;;
        --extra-args)  EXTRA_ARGS="$2"; shift 2 ;;
        --chunks)      TOTAL_CHUNKS="$2"; shift 2 ;;
        --jobs)        MAX_JOBS="$2"; shift 2 ;;
        --start-chunk) C_START="$2"; shift 2 ;;
        --end-chunk)   C_END="$2"; shift 2 ;;
        --mux)         DO_MUX="$2"; shift 2 ;;
        --tmp-dir)     TMP_DIR="$2"; shift 2 ;;
        --fps)         FPS="$2"; shift 2 ;;
        --msaa)        MSAA="$2"; shift 2 ;;
        --crf)         CRF="$2"; shift 2 ;;
        --maxrate)     MAXRATE="$2"; shift 2 ;;
        *) echo "Unknown arg: $1" >&2; exit 1 ;;
    esac
done

[[ -n "$BINARY" && -n "$DURATION" && -n "$FINAL_MP4" ]] || {
    echo "ERROR: --binary, --duration, and --out are required." >&2
    exit 1
}
[[ -n "$C_END" ]] || C_END=$((TOTAL_CHUNKS - 1))

TOTAL_FRAMES=$(python3 -c "import math; print(int(round(float('$DURATION') * int('$FPS'))))")
CHUNK_SIZE=$(( (TOTAL_FRAMES + TOTAL_CHUNKS - 1) / TOTAL_CHUNKS ))

mkdir -p "$TMP_DIR" "$(dirname "$FINAL_MP4")"
echo "Timeline: ${DURATION}s (${TOTAL_FRAMES} frames @ ${FPS}fps, ${MSAA}x MSAA) | Binary: ${BINARY} | Chunks ${C_START}..${C_END} of ${TOTAL_CHUNKS}"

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
    # shellcheck disable=SC2086
    LP_NUM_THREADS=1 "./$BINARY" \
        $EXTRA_ARGS \
        --out "$out_c" \
        --fps "$FPS" --msaa "$MSAA" --crf "$CRF" --maxrate "$MAXRATE" \
        --start-frame "$sf" --end-frame "$ef" > "${out_c}.log" 2>&1
    touch "$done_flag"
    echo "[done]  chunk $c: $(tail -n 1 "${out_c}.log")"
}

# Dynamic worker pool using Bash wait -n so any finished chunk frees its CPU slot immediately
RUNNING_JOBS=0
for ((c=C_START; c<=C_END; c++)); do
    run_chunk "$c" &
    RUNNING_JOBS=$((RUNNING_JOBS + 1))
    if (( RUNNING_JOBS >= MAX_JOBS )); then
        wait -n
        RUNNING_JOBS=$((RUNNING_JOBS - 1))
    fi
done
while (( RUNNING_JOBS > 0 )); do
    wait -n
    RUNNING_JOBS=$((RUNNING_JOBS - 1))
done

if [[ "$DO_MUX" == "yes" || "$DO_MUX" == "--mux" ]] || [[ "$DO_MUX" == "auto" && "$C_START" == "0" && "$C_END" == "$((TOTAL_CHUNKS - 1))" ]]; then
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
    if [[ -n "$AUDIO_PATH" ]]; then
        echo "Concatenating ${TOTAL_CHUNKS} chunks & muxing with $AUDIO_PATH -> $FINAL_MP4"
        ffmpeg -y -loglevel warning \
            -f concat -safe 0 -i "$CONCAT_LIST" \
            -i "$AUDIO_PATH" \
            -map 0:v:0 -map 1:a:0 \
            -c:v copy -c:a copy \
            -shortest -movflags +faststart \
            "$FINAL_MP4"
    else
        echo "Concatenating ${TOTAL_CHUNKS} video-only chunks -> $FINAL_MP4"
        ffmpeg -y -loglevel warning \
            -f concat -safe 0 -i "$CONCAT_LIST" \
            -c:v copy -movflags +faststart \
            "$FINAL_MP4"
    fi
    ls -lh "$FINAL_MP4"
    echo "SUCCESS! Final master ready: $FINAL_MP4"
fi
