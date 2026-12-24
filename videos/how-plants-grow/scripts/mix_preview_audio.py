#!/usr/bin/env python3
"""Mixes the 2-minute French preview master audio:
- Gemini 3.8 Flash TTS narration (fr-fr-tutor-6) -> clean broadcast voice presence
- Lyria 4 BBC-style orchestral chamber score -> smooth dynamic voice ducking
- Subtle procedural organic SFX (morning chime, wooden acorn crack, crystalline statolith ping)
Outputs 48 kHz stereo AAC: videos/how-plants-grow/output/preview_2min_audio_fr.m4a
"""
import math
import subprocess
from pathlib import Path
import numpy as np
import wave

ROOT = Path(__file__).resolve().parents[1]
VOX_WAV = ROOT / "voiceover_preview_fr/master_preview_2min_24k.wav"
MUS_MP3 = ROOT / "music_lyria4/mov1_forest_wonder.mp3"
OUT_DIR = ROOT / "output"
OUT_DIR.mkdir(parents=True, exist_ok=True)
OUT_M4A = OUT_DIR / "preview_2min_audio_fr.m4a"
SFX_WAV = OUT_DIR / "_tmp_sfx_48k.wav"
MIX_WAV = OUT_DIR / "_tmp_mix_48k.wav"

SR = 48000


def load_pcm_f32_stereo(path: Path, sr: int = SR) -> np.ndarray:
    cmd = [
        "ffmpeg", "-y", "-loglevel", "error",
        "-i", str(path),
        "-ac", "2", "-ar", str(sr), "-f", "f32le", "pipe:1"
    ]
    raw = subprocess.check_output(cmd)
    return np.frombuffer(raw, dtype=np.float32).reshape(-1, 2).copy()


def add_shimmer(buf: np.ndarray, t_sec: float, freq_hz: float, dur: float, gain: float):
    s0 = int(t_sec * SR)
    n = int(dur * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    env = np.sin(np.minimum(t / 0.08, 1.0) * (math.pi * 0.5)) * np.exp(-t * (4.2 / dur))
    sig = (0.65 * np.sin(2 * math.pi * freq_hz * t) +
           0.25 * np.sin(2 * math.pi * freq_hz * 1.5 * t) +
           0.10 * np.sin(2 * math.pi * freq_hz * 2.0 * t)) * env * gain
    buf[s0:s0 + n, 0] += sig * 0.96
    buf[s0:s0 + n, 1] += sig * 1.04


def add_acorn_crack(buf: np.ndarray, t_sec: float, gain: float = 0.22):
    """Crisp organic woody shell crack + subtle earthy snap."""
    rng = np.random.default_rng(42)
    s0 = int(t_sec * SR)
    n = int(0.42 * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    noise = rng.standard_normal(n).astype(np.float32)
    # Two micro-cracks 55 ms apart like a real taut nutshell splitting!
    e1 = np.exp(-t * 48.0) * (t < 0.14)
    t2 = np.maximum(t - 0.058, 0.0)
    e2 = np.exp(-t2 * 36.0) * (t >= 0.058)
    wood_res = np.sin(2 * math.pi * 620.0 * t) * 0.45 + np.sin(2 * math.pi * 1380.0 * t) * 0.35
    sig = (noise * 0.60 + wood_res * 0.40) * (e1 * 0.85 + e2 * 1.0) * gain
    buf[s0:s0 + n, 0] += sig
    buf[s0:s0 + n, 1] += sig * 0.94


def main():
    vox = load_pcm_f32_stereo(VOX_WAV)
    total_n = len(vox)
    dur_s = total_n / float(SR)
    print(f"Loaded voiceover: {dur_s:.2f}s ({total_n} samples @ {SR} Hz)")

    # Normalize voiceover cleanly to ~ -16 LUFS peak-controlled presence
    vox_rms = float(np.sqrt(np.mean(vox ** 2)) + 1e-8)
    vox *= (0.145 / vox_rms)
    vox = np.tanh(vox * 1.15) / 1.15

    # Load & smoothly loop Lyria 4 orchestral score with 3s crossfade if shorter than dur_s
    mus_raw = load_pcm_f32_stereo(MUS_MP3)
    mus = np.zeros((total_n, 2), dtype=np.float32)
    if len(mus_raw) >= total_n:
        mus[:] = mus_raw[:total_n]
    else:
        xf = int(3.0 * SR)
        pos = 0
        first = True
        while pos < total_n:
            chunk = mus_raw.copy()
            take = min(len(chunk), total_n - pos)
            if first:
                mus[pos:pos + take] = chunk[:take]
                first = False
            else:
                ov = min(xf, take, pos)
                w = np.linspace(0.0, 1.0, ov, dtype=np.float32)[:, None]
                mus[pos - ov:pos] = mus[pos - ov:pos] * (1.0 - w) + chunk[:ov] * w
                rem = min(len(chunk) - ov, total_n - pos)
                if rem > 0:
                    mus[pos:pos + rem] = chunk[ov:ov + rem]
            pos += max(1, len(chunk) - xf)

    # Normalize music baseline & apply smooth dynamic voice-envelope ducking!
    mus_rms = float(np.sqrt(np.mean(mus ** 2)) + 1e-8)
    mus *= (0.048 / mus_rms)  # Gentle warm documentary underscore baseline (~ -26 dBFS RMS)

    # Smooth RMS speech detector (window ~350 ms) for silky ducking
    vox_mono = np.abs(vox[:, 0])
    win = int(0.35 * SR)
    kernel = np.ones(win, dtype=np.float32) / float(win)
    speech_env = np.convolve(vox_mono, kernel, mode="same")
    # When narrator speaks -> duck music to 0.52x; during pauses/transitions -> swell smoothly to 1.25x!
    duck = 1.22 - 0.72 * np.clip(speech_env / 0.045, 0.0, 1.0)
    # Extra gentle fade-in (1.2s) and closing fade-out (2.5s)
    fi = int(1.2 * SR)
    fo = int(2.5 * SR)
    duck[:fi] *= np.linspace(0.0, 1.0, fi, dtype=np.float32)
    duck[-fo:] *= np.linspace(1.0, 0.0, fo, dtype=np.float32)
    mus *= duck[:, None]

    # Delicate organic SFX cues matched to exact seg_offsets.json timestamps!
    sfx = np.zeros((total_n, 2), dtype=np.float32)
    add_shimmer(sfx, 11.75, 523.25, 1.35, 0.055)   # Oak clearing reveal chime
    add_shimmer(sfx, 51.40, 587.33, 1.10, 0.048)   # Dive into living worlds
    add_shimmer(sfx, 59.15, 783.99, 1.20, 0.052)   # ATP synthase sparkle
    add_shimmer(sfx, 63.50, 440.00, 1.25, 0.045)   # Acorn cutaway dive
    add_acorn_crack(sfx, 99.60, 0.16)              # Shell cracking open by osmosis!
    add_shimmer(sfx, 120.80, 659.25, 1.40, 0.050)  # Statoliths crystal ping

    mix = vox + mus + sfx
    # Soft brickwall safety limiter
    peak = float(np.max(np.abs(mix)))
    if peak > 0.94:
        mix *= (0.94 / peak)

    pcm16 = np.clip(mix * 32767.0, -32768, 32767).astype(np.int16)
    with wave.open(str(MIX_WAV), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm16.tobytes())

    subprocess.check_call([
        "ffmpeg", "-y", "-loglevel", "error",
        "-i", str(MIX_WAV),
        "-c:a", "aac", "-b:a", "192k", "-ar", str(SR),
        str(OUT_M4A),
    ])
    MIX_WAV.unlink(missing_ok=True)
    print(f"[AUDIO] Master 2-min preview audio ready: {OUT_M4A} ({OUT_M4A.stat().st_size / 1024:.0f} KB, {dur_s:.2f}s)")


if __name__ == "__main__":
    main()
