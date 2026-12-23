#!/usr/bin/env python3
"""Generate the 4-movement Lyria 4 soundtrack for 'How Speakers & Headphones Work' via scripts/generate_lyria4.py."""
import os
import sys
import time
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent.parent
REPO_ROOT = BASE_DIR.parent.parent
sys.path.insert(0, str(REPO_ROOT / "scripts"))

from generate_lyria4 import gen_movement

MOVEMENTS = [
    (
        "mov1_air_physics",
        "Purely instrumental modern science documentary background music, no vocals, no singing, no speech. "
        "Warm airy analog synth pads, gentle felt piano, subtle glass marimba arpeggios, light brushed acoustic pulse at 100 BPM in D Major. "
        "Clean spacious studio mix with open midrange so a narrator's voice sits clearly on top. Wonder and curiosity mood.",
    ),
    (
        "mov2_digital_signal",
        "Purely instrumental sleek technology documentary background music, no vocals, no speech. "
        "Crisp minimalist electronic groove at 112 BPM in B Minor transitioning smoothly to D Major. "
        "Soft Rhodes electric piano chords, clean plucky modular synth pulse, warm deep bassline, light tight hi-hats. "
        "Intelligent, focused, modern engineering feel with clean open midrange for voiceover.",
    ),
    (
        "mov3_hardware_mechanics",
        "Purely instrumental engineering and acoustics documentary soundtrack, no vocals, no speech. "
        "Tactile electro-acoustic groove at 106 BPM in G Major. Warm picked acoustic bass, muted analog synth plucks, "
        "subtle cinematic cello harmonics, crisp understated rimshot percussion. Confident, intricate, studio hi-fi warmth.",
    ),
    (
        "mov4_anc_spatial_finale",
        "Purely instrumental cinematic ambient-orchestral finale for a science documentary, no vocals, no speech. "
        "96 BPM in E Major. Wide ethereal stereo synthesizer pads, delicate grand piano ostinato, gentle swelling strings, "
        "gradual uplifting resolution and inspiring warm ending chord. Clean spacious production.",
    ),
]


def main():
    api_key = os.environ.get("GEMINI_API_KEY_RAW")
    if not api_key:
        print("ERROR: GEMINI_API_KEY_RAW not set!", file=sys.stderr)
        sys.exit(1)
    url = f"https://generativelanguage.googleapis.com/v1beta/models/lyria-4:generateContent?key={api_key}"
    music_dir = BASE_DIR / "music_lyria4"
    music_dir.mkdir(parents=True, exist_ok=True)
    print(f"Generating {len(MOVEMENTS)} Lyria 4 movements...")
    for name, prompt in MOVEMENTS:
        gen_movement(url, music_dir, name, prompt)
        time.sleep(1.0)
    print("All Lyria 4 movements generated!")


if __name__ == "__main__":
    main()
