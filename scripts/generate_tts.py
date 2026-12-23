#!/usr/bin/env python3
"""
Generic Gemini 3.8 Flash TTS narration generator for any video project.
Reads a segments JSON file ({segments: [{id, text, gap_after_sec}, ...]}),
synthesizes missing segments (cached per WAV), trims silence, concatenates
into a master 24 kHz WAV, and writes seg_offsets.json.

Usage:
  python3 scripts/generate_tts.py \
    --segments videos/how-speakers-work/narration_fr_segments.json \
    --out-dir videos/how-speakers-work/voiceover_fr \
    --master-wav master_voiceover_fr_24k.wav \
    --voice fr-fr-tutor-6
"""
import argparse
import base64
import json
import os
import struct
import sys
import time
import urllib.request
import wave
from pathlib import Path


def synth_segment(url: str, voice: str, seg_id: str, text: str, out_wav: Path, retries: int = 4) -> None:
    if out_wav.exists() and out_wav.stat().st_size > 8000:
        print(f"  [cache] {seg_id} already exists ({out_wav.stat().st_size} bytes)")
        return

    payload = {
        "contents": [{"parts": [{"text": text}]}],
        "generationConfig": {
            "responseModalities": ["AUDIO"],
            "speechConfig": {
                "voiceConfig": {"prebuiltVoiceConfig": {"voiceName": voice}}
            },
        },
    }
    body = json.dumps(payload).encode("utf-8")

    for attempt in range(1, retries + 1):
        try:
            req = urllib.request.Request(url, data=body, headers={"Content-Type": "application/json"})
            with urllib.request.urlopen(req, timeout=180) as resp:
                data = json.loads(resp.read().decode("utf-8"))
            inline = next((p["inlineData"] for p in data["candidates"][0]["content"]["parts"] if "inlineData" in p), None)
            if not inline:
                raise RuntimeError(f"No inlineData in response: {data}")
            raw = base64.b64decode(inline["data"])
            mime = inline.get("mimeType", "")
            if "wav" in mime or raw[:4] == b"RIFF":
                out_wav.write_bytes(raw)
            else:
                with wave.open(str(out_wav), "wb") as wf:
                    wf.setnchannels(1)
                    wf.setsampwidth(2)
                    wf.setframerate(24000)
                    wf.writeframes(raw)
            with wave.open(str(out_wav), "rb") as wf:
                dur = wf.getnframes() / wf.getframerate()
                sr = wf.getframerate()
            print(f"  [OK] {seg_id}: {dur:.2f}s @ {sr} Hz ({len(raw)} bytes)")
            return
        except Exception as e:
            print(f"  [retry {attempt}/{retries}] {seg_id} error: {e}", file=sys.stderr)
            if attempt == retries:
                raise
            time.sleep(3 * attempt)


def read_wav_s16_mono(path: Path):
    with wave.open(str(path), "rb") as wf:
        ch, sw, sr, n = wf.getnchannels(), wf.getsampwidth(), wf.getframerate(), wf.getnframes()
        raw = wf.readframes(n)
    assert sw == 2, f"Expected 16-bit WAV, got {sw * 8}-bit"
    samples = struct.unpack(f"<{n * ch}h", raw)
    if ch == 2:
        return sr, [int((samples[i] + samples[i + 1]) // 2) for i in range(0, len(samples), 2)]
    return sr, list(samples)


def trim_silence(samples, sr, thresh=260, pad_start_ms=40, pad_end_ms=90):
    n = len(samples)
    start = 0
    while start < n and abs(samples[start]) < thresh:
        start += 1
    end = n - 1
    while end > start and abs(samples[end]) < thresh:
        end -= 1
    s0 = max(0, start - int(sr * pad_start_ms / 1000.0))
    e0 = min(n, end + int(sr * pad_end_ms / 1000.0))
    out = samples[s0:e0]
    fade = min(int(sr * 0.008), len(out) // 4)
    for i in range(fade):
        g = i / float(fade)
        out[i] = int(out[i] * g)
        out[-(i + 1)] = int(out[-(i + 1)] * g)
    return out


def generate_voiceover(
    segments_json: Path,
    out_dir: Path,
    master_wav: str = "master_voiceover_24k.wav",
    voice: str = "fr-fr-tutor-6",
    model: str = "gemini-3.8-flash-tts",
) -> None:
    api_key = os.environ.get("GEMINI_API_KEY_RAW")
    if not api_key:
        print("ERROR: GEMINI_API_KEY_RAW not set!", file=sys.stderr)
        sys.exit(1)

    url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}"
    seg_dir = out_dir / "segments"
    seg_dir.mkdir(parents=True, exist_ok=True)

    meta = json.loads(segments_json.read_text(encoding="utf-8"))
    segments = meta["segments"]

    print(f"Synthesizing {len(segments)} TTS segments ({model} / {voice})...")
    for seg in segments:
        synth_segment(url, voice, seg["id"], seg["text"], seg_dir / f"{seg['id']}.wav")
        time.sleep(0.5)

    master = []
    offsets = {}
    sr_ref = None
    cursor_s = 0.0

    for seg in segments:
        sid = seg["id"]
        sr, samps = read_wav_s16_mono(seg_dir / f"{sid}.wav")
        if sr_ref is None:
            sr_ref = sr
        else:
            assert sr == sr_ref, f"Sample rate mismatch: {sr} vs {sr_ref}"
        samps = trim_silence(samps, sr)
        dur = len(samps) / float(sr)
        gap = float(seg.get("gap_after_sec", 0.45))
        entry = {
            "start": round(cursor_s, 3),
            "dur": round(dur, 3),
            "end": round(cursor_s + dur, 3),
            "gap_after": gap,
            "gap_start": round(cursor_s + dur, 3),
            "gap_end": round(cursor_s + dur + gap, 3),
        }
        for key in ("part", "scenes", "gap_type"):
            if key in seg:
                entry[key] = seg[key]
        offsets[sid] = entry
        master.extend(samps)
        master.extend([0] * int(round(gap * sr)))
        cursor_s = len(master) / float(sr)

    master_path = out_dir / master_wav
    with wave.open(str(master_path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr_ref)
        wf.writeframes(struct.pack(f"<{len(master)}h", *master))

    (out_dir / "seg_offsets.json").write_text(
        json.dumps(
            {"total_dur": round(cursor_s, 3), "sample_rate": sr_ref, "voice": voice, "model": model, "segments": offsets},
            ensure_ascii=False,
            indent=2,
        ),
        encoding="utf-8",
    )
    print(f"Master voiceover: {master_path} ({cursor_s:.2f}s @ {sr_ref} Hz)")


def main():
    ap = argparse.ArgumentParser(description="Generate Gemini 3.8 Flash TTS narration & seg_offsets.json")
    ap.add_argument("--segments", required=True, type=Path)
    ap.add_argument("--out-dir", required=True, type=Path)
    ap.add_argument("--master-wav", default="master_voiceover_24k.wav")
    ap.add_argument("--voice", default="fr-fr-tutor-6")
    ap.add_argument("--model", default="gemini-3.8-flash-tts")
    args = ap.parse_args()
    generate_voiceover(args.segments, args.out_dir, args.master_wav, args.voice, args.model)


if __name__ == "__main__":
    main()
