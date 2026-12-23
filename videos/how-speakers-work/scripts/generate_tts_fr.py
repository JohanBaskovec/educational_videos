#!/usr/bin/env python3
"""Thin wrapper invoking the shared Gemini 3.8 Flash TTS pipeline for how-speakers-work (FR)."""
import sys
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent.parent
REPO_ROOT = BASE_DIR.parent.parent
sys.path.insert(0, str(REPO_ROOT / "scripts"))

from generate_tts import generate_voiceover


def main():
    generate_voiceover(
        segments_json=BASE_DIR / "narration_fr_segments.json",
        out_dir=BASE_DIR / "voiceover_fr",
        master_wav="master_voiceover_fr_24k.wav",
        voice="fr-fr-tutor-6",
        model="gemini-3.8-flash-tts",
    )


if __name__ == "__main__":
    main()
