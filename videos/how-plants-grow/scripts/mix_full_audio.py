#!/usr/bin/env python3
"""Mixes the full 12m33s French master soundtrack for 'Comment poussent vraiment les plantes ?':
- Gemini 3.8 Flash TTS narration (fr-fr-tutor-6, 26 segments, 753.17s)
- 5 custom Lyria 4 BBC Earth / The Green Planet orchestral movements seamlessly crossfaded per act
- Dynamic voice-triggered RMS ducking
- Frame-accurate organic SFX: 8 laser cutaway shimmers, acorn shell crack, cavitation click, 2 quiz countdowns
Outputs 48 kHz stereo AAC: videos/how-plants-grow/output/how_plants_grow_master_audio_fr.m4a
"""
import math
import subprocess
from pathlib import Path
import numpy as np
import wave

ROOT = Path(__file__).resolve().parents[1]
VOX_WAV = ROOT / "voiceover_full_fr/master_voiceover_fr_24k.wav"
MUS_DIR = ROOT / "music_lyria4"
OUT_DIR = ROOT / "output"
OUT_DIR.mkdir(parents=True, exist_ok=True)
OUT_M4A = OUT_DIR / "how_plants_grow_master_audio_fr.m4a"
MIX_WAV = OUT_DIR / "_tmp_full_mix_48k.wav"

SR = 48000


def load_pcm_f32_stereo(path: Path, sr: int = SR, af: str = "") -> np.ndarray:
    cmd = ["ffmpeg", "-y", "-loglevel", "error", "-i", str(path)]
    if af:
        cmd += ["-af", af]
    cmd += ["-ac", "2", "-ar", str(sr), "-f", "f32le", "pipe:1"]
    raw = subprocess.check_output(cmd)
    return np.frombuffer(raw, dtype=np.float32).reshape(-1, 2).copy()


def loop_fill(track: np.ndarray, n_samples: int, xf_sec: float = 3.0) -> np.ndarray:
    out = np.zeros((n_samples, 2), dtype=np.float32)
    if len(track) >= n_samples:
        out[:] = track[:n_samples]
        return out
    xf = min(int(xf_sec * SR), len(track) // 4)
    pos = 0
    first = True
    while pos < n_samples:
        take = min(len(track), n_samples - pos)
        if first:
            out[pos:pos + take] = track[:take]
            first = False
            pos += take
        else:
            ov = min(xf, pos, len(track))
            w = 0.5 * (1.0 - np.cos(np.linspace(0.0, math.pi, ov, dtype=np.float32)))[:, None]
            out[pos - ov:pos] = out[pos - ov:pos] * (1.0 - w) + track[:ov] * w
            rem = min(len(track) - ov, n_samples - pos)
            if rem > 0:
                out[pos:pos + rem] = track[ov:ov + rem]
                pos += rem
            else:
                break
    return out


def add_shimmer(buf: np.ndarray, t_sec: float, freq_hz: float, dur: float, gain: float):
    s0 = int(t_sec * SR)
    n = int(dur * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    env = np.sin(np.minimum(t / 0.08, 1.0) * (math.pi * 0.5)) * np.exp(-t * (4.0 / dur))
    sig = (0.62 * np.sin(2 * math.pi * freq_hz * t) +
           0.26 * np.sin(2 * math.pi * freq_hz * 1.5 * t) +
           0.12 * np.sin(2 * math.pi * freq_hz * 2.0 * t)) * env * gain
    buf[s0:s0 + n, 0] += sig * 0.96
    buf[s0:s0 + n, 1] += sig * 1.04


def add_laser_sweep(buf: np.ndarray, t_sec: float, dur: float = 1.45, gain: float = 0.032):
    """Subtle crystalline harmonic sweep synced to pixel-matched X-ray/laser cutaway wipes."""
    s0 = int(t_sec * SR)
    n = int(dur * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    p = t / dur
    env = np.sin(p * math.pi) ** 1.4
    freq = 320.0 + 520.0 * p
    phase = 2.0 * math.pi * np.cumsum(freq) / SR
    sig = (0.55 * np.sin(phase) + 0.30 * np.sin(phase * 1.5) + 0.15 * np.sin(phase * 2.0)) * env * gain
    pan_l = np.cos(p * math.pi * 0.5)
    pan_r = np.sin(p * math.pi * 0.5)
    buf[s0:s0 + n, 0] += sig * (0.45 + 0.55 * pan_l)
    buf[s0:s0 + n, 1] += sig * (0.45 + 0.55 * pan_r)


def add_acorn_crack(buf: np.ndarray, t_sec: float, gain: float = 0.13):
    rng = np.random.default_rng(42)
    s0 = int(t_sec * SR)
    n = int(0.42 * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    noise = rng.standard_normal(n).astype(np.float32)
    e1 = np.exp(-t * 48.0) * (t < 0.14)
    t2 = np.maximum(t - 0.058, 0.0)
    e2 = np.exp(-t2 * 36.0) * (t >= 0.058)
    wood_res = np.sin(2 * math.pi * 620.0 * t) * 0.45 + np.sin(2 * math.pi * 1380.0 * t) * 0.35
    sig = (noise * 0.60 + wood_res * 0.40) * (e1 * 0.85 + e2 * 1.0) * gain
    buf[s0:s0 + n, 0] += sig
    buf[s0:s0 + n, 1] += sig * 0.94


def add_cavitation_click(buf: np.ndarray, t_sec: float, gain: float = 0.17):
    """Crisp sharp hydraulic cavitation snap/click inside a dry oak xylem vessel!"""
    rng = np.random.default_rng(99)
    s0 = int(t_sec * SR)
    n = int(0.18 * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    noise = rng.standard_normal(n).astype(np.float32)
    env = np.exp(-t * 95.0)
    ping = np.sin(2 * math.pi * 2450.0 * t) * 0.55 + np.sin(2 * math.pi * 4100.0 * t) * 0.30
    sig = (noise * 0.35 + ping * 0.65) * env * gain
    buf[s0:s0 + n, 0] += sig
    buf[s0:s0 + n, 1] += sig * 0.96


def add_quiz_countdown(buf: np.ndarray, gap_start: float):
    """Gentle wooden marimba 3-2-1 countdown ticks + warm reveal harmonic during 3.5s quiz pause."""
    add_shimmer(buf, gap_start + 0.35, 523.25, 0.45, 0.044)
    add_shimmer(buf, gap_start + 1.35, 587.33, 0.45, 0.044)
    add_shimmer(buf, gap_start + 2.35, 659.25, 0.45, 0.048)
    add_shimmer(buf, gap_start + 3.25, 783.99, 0.85, 0.054)


def main():
    # Gentle warm documentary voice EQ (tames harsh upper-mid presence)
    vox = load_pcm_f32_stereo(VOX_WAV, af="highpass=f=75,equalizer=f=3200:t=q:w=1.4:g=-1.8")
    total_n = len(vox)
    dur_s = total_n / float(SR)
    print(f"Loaded full French voiceover: {dur_s:.2f}s ({total_n:,} samples @ {SR} Hz)")

    # Cinema-balanced voice presence (~ -20.7 dBFS RMS, ~4 dB softer & smoother than v1!)
    vox_rms = float(np.sqrt(np.mean(vox ** 2)) + 1e-8)
    vox *= (0.092 / vox_rms)
    # Only soft peak control above 0.72 so normal speech stays 100% uncompressed and natural
    vox = np.where(np.abs(vox) > 0.72, np.sign(vox) * (0.72 + 0.18 * np.tanh((np.abs(vox) - 0.72) / 0.18)), vox)

    # Assemble 5 Lyria 4 movements aligned cleanly to our 6 narrative acts with 4.0s equal-power crossfades!
    movements = [
        (0.0,     188.61, MUS_DIR / "mov1_forest_wonder.mp3"),
        (188.61,  328.75, MUS_DIR / "mov2_subsoil_mystery.mp3"),
        (328.75,  453.63, MUS_DIR / "mov3_solar_cathedral.mp3"),
        (453.63,  653.30, MUS_DIR / "mov4_hydraulic_growth.mp3"),
        (653.30,  dur_s,  MUS_DIR / "mov5_seasons_finale.mp3"),
    ]

    mus = np.zeros((total_n, 2), dtype=np.float32)
    xf_s = 4.0
    xf_n = int(xf_s * SR)

    for idx, (t0, t1, path) in enumerate(movements):
        raw = load_pcm_f32_stereo(path)
        rms = float(np.sqrt(np.mean(raw ** 2)) + 1e-8)
        raw *= (0.056 / rms)  # Richer BBC Earth orchestral bed (~7.5 dB below voice when ducked)
        s0 = max(0, int((t0 - (xf_s * 0.5 if idx > 0 else 0.0)) * SR))
        s1 = min(total_n, int((t1 + (xf_s * 0.5 if idx < len(movements) - 1 else 0.0)) * SR))
        seg_n = s1 - s0
        filled = loop_fill(raw, seg_n, xf_sec=3.5)

        env = np.ones(seg_n, dtype=np.float32)
        if idx > 0:
            n_in = min(xf_n, seg_n)
            env[:n_in] *= 0.5 * (1.0 - np.cos(np.linspace(0.0, math.pi, n_in, dtype=np.float32)))
        if idx < len(movements) - 1:
            n_out = min(xf_n, seg_n)
            env[-n_out:] *= 0.5 * (1.0 + np.cos(np.linspace(0.0, math.pi, n_out, dtype=np.float32)))
        mus[s0:s1] += filled * env[:, None]
        print(f"  [score] {path.name:28s} {t0:6.2f}s -> {t1:6.2f}s")

    # Smooth dynamic speech-envelope ducking (350 ms O(N) cumsum moving average!)
    vox_mono = np.abs(vox[:, 0]).astype(np.float64)
    win = int(0.35 * SR)
    pad_l = (win - 1) // 2
    pad_r = (win - 1) - pad_l
    padded = np.pad(vox_mono, (pad_l, pad_r), mode="edge")
    cs = np.concatenate(([0.0], np.cumsum(padded)))
    speech_env = ((cs[win:] - cs[:-win]) / float(win)).astype(np.float32)
    # Gentle documentary ducking: 0.68x under narrator -> 1.15x during pauses/transitions!
    duck = 1.15 - 0.47 * np.clip(speech_env / 0.032, 0.0, 1.0)
    fi = int(1.2 * SR)
    fo = int(2.6 * SR)
    duck[:fi] *= np.linspace(0.0, 1.0, fi, dtype=np.float32)
    duck[-fo:] *= np.linspace(1.0, 0.0, fo, dtype=np.float32)
    mus *= duck[:, None]

    # Synced organic SFX cues across all 6 acts!
    sfx = np.zeros((total_n, 2), dtype=np.float32)
    add_laser_sweep(sfx, 75.50, 1.65, 0.032)
    add_laser_sweep(sfx, 140.50, 1.65, 0.032)
    add_laser_sweep(sfx, 209.50, 1.65, 0.032)
    add_laser_sweep(sfx, 332.80, 1.65, 0.032)
    add_laser_sweep(sfx, 458.80, 1.65, 0.032)
    add_laser_sweep(sfx, 540.60, 1.65, 0.032)
    add_laser_sweep(sfx, 606.20, 1.65, 0.032)
    add_laser_sweep(sfx, 667.20, 1.75, 0.032)

    add_acorn_crack(sfx, 114.20, 0.13)
    add_quiz_countdown(sfx, 275.10)
    add_cavitation_click(sfx, 324.20, 0.17)
    add_shimmer(sfx, 381.10, 659.25, 1.30, 0.038)
    add_shimmer(sfx, 405.50, 783.99, 1.30, 0.040)
    add_quiz_countdown(sfx, 598.55)
    add_shimmer(sfx, 718.80, 523.25, 1.60, 0.038)

    mix = vox + mus + sfx
    peak = float(np.max(np.abs(mix)))
    if peak > 0.92:
        mix *= (0.92 / peak)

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
    print(f"[AUDIO] Full master audio ready: {OUT_M4A} ({OUT_M4A.stat().st_size / 1024:.0f} KB, {dur_s:.2f}s)")


if __name__ == "__main__":
    main()
