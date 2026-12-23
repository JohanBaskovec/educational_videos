#!/usr/bin/env python3
"""
Generic Lyria 4 multi-movement studio soundtrack generator for any video project.
Accepts a JSON file mapping [{"name": "mov1_...", "prompt": "..."}, ...].

Usage:
  python3 scripts/generate_lyria4.py \
    --prompts videos/my-video/music_prompts.json \
    --out-dir videos/my-video/music_lyria4
"""
import argparse
import base64
import json
import os
import sys
import time
import urllib.request
from pathlib import Path


def gen_movement(url: str, out_dir: Path, name: str, prompt: str, retries: int = 3) -> None:
    out_mp3 = out_dir / f"{name}.mp3"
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
            req = urllib.request.Request(url, data=body, headers={"Content-Type": "application/json"})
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
    ap = argparse.ArgumentParser(description="Generate Lyria 4 multi-movement studio score")
    ap.add_argument("--prompts", required=True, type=Path)
    ap.add_argument("--out-dir", required=True, type=Path)
    ap.add_argument("--model", default="lyria-4")
    args = ap.parse_args()

    api_key = os.environ.get("GEMINI_API_KEY_RAW")
    if not api_key:
        print("ERROR: GEMINI_API_KEY_RAW not set!", file=sys.stderr)
        sys.exit(1)

    url = f"https://generativelanguage.googleapis.com/v1beta/models/{args.model}:generateContent?key={api_key}"
    args.out_dir.mkdir(parents=True, exist_ok=True)
    items = json.loads(args.prompts.read_text(encoding="utf-8"))
    print(f"Generating {len(items)} Lyria 4 movements -> {args.out_dir}...")
    for it in items:
        gen_movement(url, args.out_dir, it["name"], it["prompt"])
        time.sleep(1.0)
    print("All Lyria 4 movements generated!")


if __name__ == "__main__":
    main()
