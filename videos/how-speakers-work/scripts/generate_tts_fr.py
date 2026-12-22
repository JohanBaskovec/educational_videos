#!/usr/bin/env python3
"""
Generate French narration voiceover using Gemini 3.8 Flash TTS (fr-fr-tutor-6)
for all 13 segments in narration_fr_segments.json, trim leading/trailing dead air,
assemble master_voiceover_fr.wav (48 kHz mono/stereo-ready) with exact gaps for
the 2 interactive quizzes and 5 live DSP audio demonstrations, and save seg_offsets.json.
"""
import base64
import io
import json
import os
import struct
import sys
import time
import urllib.error
import urllib.request
import wave
from pathlib import Path

BASE_DIR = Path("/home/antigravity/JohanBaskovec/educational_videos/videos/how-speakers-work")
SEG_JSON = BASE_DIR / "narration_fr_segments.json"
VO_DIR = BASE_DIR / "voiceover_fr"
SEG_DIR = VO_DIR / "segments"

API_KEY = os.environ.get("GEMINI_API_KEY_RAW")
if not API_KEY:
    print("ERROR: GEMINI_API_KEY_RAW not set!", file=sys.stderr)
    sys.exit(1)

MODEL = "gemini-3.8-flash-tts"
VOICE = "fr-fr-tutor-6"
URL = f"https://generativelanguage.googleapis.com/v1beta/models/{MODEL}:generateContent?key={API_KEY}"


def synth_segment(seg_id: str, text: str, style_prompt: str, out_wav: Path, retries: int = 4) -> None:
    if out_wav.exists() and out_wav.stat().st_size > 8000:
        print(f"  [cache] {seg_id} already exists ({out_wav.stat().st_size} bytes)")
        return

    payload = {
        "contents": [{"parts": [{"text": text}]}],
        "generationConfig": {
            "responseModalities": ["AUDIO"],
            "speechConfig": {
                "voiceConfig": {
                    "prebuiltVoiceConfig": {
                        "voiceName": VOICE
                    }
                }
            }
        }
    }
    body = json.dumps(payload).encode("utf-8")

    for attempt in range(1, retries + 1):
        try:
            req = urllib.request.Request(
                URL, data=body, headers={"Content-Type": "application/json"}
            )
            with urllib.request.urlopen(req, timeout=180) as resp:
                data = json.loads(resp.read().decode("utf-8"))
            parts = data["candidates"][0]["content"]["parts"]
            inline = None
            for p in parts:
                if "inlineData" in p:
                    inline = p["inlineData"]
                    break
            if not inline:
                raise RuntimeError(f"No inlineData in response: {data}")
            raw = base64.b64decode(inline["data"])
            mime = inline.get("mimeType", "")
            if "wav" in mime or raw[:4] == b"RIFF":
                out_wav.write_bytes(raw)
            else:
                # Raw PCM 24kHz 16-bit mono fallback
                with wave.open(str(out_wav), "wb") as wf:
                    wf.setnchannels(1)
                    wf.setsampwidth(2)
                    wf.setframerate(24000)
                    wf.writeframes(raw)
            # Validate duration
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
        ch = wf.getnchannels()
        sw = wf.getsampwidth()
        sr = wf.getframerate()
        n = wf.getnframes()
        raw = wf.readframes(n)
    assert sw == 2, f"Expected 16-bit WAV, got {sw*8}-bit"
    samples = struct.unpack(f"<{n * ch}h", raw)
    if ch == 2:
        samples = [int((samples[i] + samples[i + 1]) // 2) for i in range(0, len(samples), 2)]
    else:
        samples = list(samples)
    return sr, samples


def trim_silence(samples, sr, thresh=260, pad_start_ms=40, pad_end_ms=90):
    n = len(samples)
    start = 0
    while start < n and abs(samples[start]) < thresh:
        start += 1
    end = n - 1
    while end > start and abs(samples[end]) < thresh:
        end -= 1
    pad_s = int(sr * pad_start_ms / 1000.0)
    pad_e = int(sr * pad_end_ms / 1000.0)
    s0 = max(0, start - pad_s)
    e0 = min(n, end + pad_e)
    out = samples[s0:e0]
    # Tiny 8ms fade in/out to avoid any click
    fade = min(int(sr * 0.008), len(out) // 4)
    for i in range(fade):
        g = i / float(fade)
        out[i] = int(out[i] * g)
        out[-(i + 1)] = int(out[-(i + 1)] * g)
    return out


def main():
    VO_DIR.mkdir(parents=True, exist_ok=True)
    SEG_DIR.mkdir(parents=True, exist_ok=True)

    spec = json.loads(SEG_JSON.read_text(encoding="utf-8"))
    style = spec["style_prompt"]
    segments = spec["segments"]

    print(f"Synthesizing {len(segments)} French TTS segments ({MODEL} / {VOICE})...")
    for seg in segments:
        out_wav = SEG_DIR / f"{seg['id']}.wav"
        synth_segment(seg["id"], seg["text"], style, out_wav)
        time.sleep(0.5)

    # Assemble master voiceover with exact gaps
    master_samples = []
    master_sr = None
    offsets = {}
    cursor_sec = 0.0

    for seg in segments:
        sid = seg["id"]
        wav_path = SEG_DIR / f"{sid}.wav"
        sr, samps = read_wav_s16_mono(wav_path)
        if master_sr is None:
            master_sr = sr
        else:
            assert sr == master_sr, f"Sample rate mismatch: {sr} vs {master_sr}"

        trimmed = trim_silence(samps, sr)
        dur = len(trimmed) / float(sr)
        gap = float(seg["gap_after_sec"])

        offsets[sid] = {
            "part": seg["part"],
            "scenes": seg["scenes"],
            "start": round(cursor_sec, 3),
            "dur": round(dur, 3),
            "end": round(cursor_sec + dur, 3),
            "gap_after": gap,
            "gap_type": seg["gap_type"],
            "gap_start": round(cursor_sec + dur, 3),
            "gap_end": round(cursor_sec + dur + gap, 3),
        }

        master_samples.extend(trimmed)
        master_samples.extend([0] * int(round(gap * sr)))
        cursor_sec = len(master_samples) / float(sr)

    master_wav = VO_DIR / "master_voiceover_fr_24k.wav"
    with wave.open(str(master_wav), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(master_sr)
        wf.writeframes(struct.pack(f"<{len(master_samples)}h", *master_samples))

    total_dur = len(master_samples) / float(master_sr)
    out_meta = {
        "total_dur": round(total_dur, 3),
        "sample_rate": master_sr,
        "voice": VOICE,
        "model": MODEL,
        "segments": offsets,
    }
    meta_path = VO_DIR / "seg_offsets.json"
    meta_path.write_text(json.dumps(out_meta, ensure_ascii=False, indent=2), encoding="utf-8")

    print(f"\nDONE! Master voiceover: {master_wav} ({total_dur:.2f}s = {int(total_dur//60)}m {int(total_dur%60):02d}s)")
    print(f"Offsets saved to: {meta_path}")


if __name__ == "__main__":
    main()
