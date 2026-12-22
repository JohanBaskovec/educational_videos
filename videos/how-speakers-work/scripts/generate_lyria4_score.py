#!/usr/bin/env python3
"""
Generate a 4-movement studio soundtrack using Lyria 4 (models/lyria-4)
tailored to the 6 Acts of 'How Speakers & Headphones Work'.
"""
import base64
import json
import os
import sys
import time
import urllib.request
from pathlib import Path

BASE_DIR = Path("/home/antigravity/JohanBaskovec/educational_videos/videos/how-speakers-work")
MUSIC_DIR = BASE_DIR / "music_lyria4"
API_KEY = os.environ.get("GEMINI_API_KEY_RAW")
if not API_KEY:
    print("ERROR: GEMINI_API_KEY_RAW not set!", file=sys.stderr)
    sys.exit(1)

URL = f"https://generativelanguage.googleapis.com/v1beta/models/lyria-4:generateContent?key={API_KEY}"

MOVEMENTS = [
    (
        "mov1_air_physics",
        "Purely instrumental modern science documentary background music, no vocals, no singing, no speech. "
        "Warm airy analog synth pads, gentle felt piano, subtle glass marimba arpeggios, light brushed acoustic pulse at 100 BPM in D Major. "
        "Clean spacious studio mix with open midrange so a narrator's voice sits clearly on top. Wonder and curiosity mood."
    ),
    (
        "mov2_digital_signal",
        "Purely instrumental sleek technology documentary background music, no vocals, no speech. "
        "Crisp minimalist electronic groove at 112 BPM in B Minor transitioning smoothly to D Major. "
        "Soft Rhodes electric piano chords, clean plucky modular synth pulse, warm deep bassline, light tight hi-hats. "
        "Intelligent, focused, modern engineering feel with clean open midrange for voiceover."
    ),
    (
        "mov3_hardware_mechanics",
        "Purely instrumental engineering and acoustics documentary soundtrack, no vocals, no speech. "
        "Tactile electro-acoustic groove at 106 BPM in G Major. Warm picked acoustic bass, muted analog synth plucks, "
        "subtle cinematic cello harmonics, crisp understated rimshot percussion. Confident, intricate, studio hi-fi warmth."
    ),
    (
        "mov4_anc_spatial_finale",
        "Purely instrumental cinematic ambient-orchestral finale for a science documentary, no vocals, no speech. "
        "96 BPM in E Major. Wide ethereal stereo synthesizer pads, delicate grand piano ostinato, gentle swelling strings, "
        "gradual uplifting resolution and inspiring warm ending chord. Clean spacious production."
    ),
]


def gen_movement(name: str, prompt: str, retries: int = 3):
    out_mp3 = MUSIC_DIR / f"{name}.mp3"
    if out_mp3.exists() and out_mp3.stat().st_size > 200_000:
        print(f"  [cache] {name}.mp3 already exists ({out_mp3.stat().st_size} bytes)")
        return

    payload = {
        "contents": [{"parts": [{"text": prompt}]}],
        "generationConfig": {"responseModalities": ["AUDIO", "TEXT"]},
    }
    body = json.dumps(payload).encode("utf-8")

    for attempt in range(1, retries + 1):
        try:
            req = urllib.request.Request(
                URL, data=body, headers={"Content-Type": "application/json"}
            )
            with urllib.request.urlopen(req, timeout=240) as resp:
                data = json.loads(resp.read().decode("utf-8"))
            for p in data["candidates"][0]["content"]["parts"]:
                if "inlineData" in p:
                    raw = base64.b64decode(p["inlineData"]["data"])
                    out_mp3.write_bytes(raw)
                    print(f"  [OK] {name}.mp3 ({len(raw):,} bytes, {p['inlineData'].get('mimeType')})")
                    return
            raise RuntimeError("No audio returned")
        except Exception as e:
            print(f"  [retry {attempt}/{retries}] {name} error: {e}", file=sys.stderr)
            if attempt == retries:
                raise
            time.sleep(4 * attempt)


def main():
    MUSIC_DIR.mkdir(parents=True, exist_ok=True)
    print(f"Generating {len(MOVEMENTS)} Lyria 4 movements...")
    for name, prompt in MOVEMENTS:
        gen_movement(name, prompt)
        time.sleep(1.0)
    print("All Lyria 4 movements generated!")


if __name__ == "__main__":
    main()
