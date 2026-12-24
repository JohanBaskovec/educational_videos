#!/usr/bin/env python3
"""Mixes the full French v3 master soundtrack for 'Comment poussent vraiment les plantes ?':
- Gemini 3.8 Flash TTS narration (fr-fr-tutor-6, 26 segments) with warm, phone-speaker-safe EQ & gentle peak control
- 5 custom Lyria 4 orchestral movements crossfaded seamlessly per act at a CONSTANT lower volume (ZERO ducking!)
- Subtle vocal-pocket EQ carve (-2.5 dB @ 1.8 kHz) on music only so narration stays effortless without ducking
- Frame-accurate organic SFX synced to timeline_v3.json (8 laser wipes, spring rain, acorn crack,
  crisp xylem cavitation click, 2 quiz countdowns, autumn breeze & pollen wind)
- Two-pass EBU R128 mastering to -15.5 LUFS / -2.0 dBTP (clean, comfortable, zero phone-speaker clipping!)
Outputs 48 kHz stereo AAC: videos/how-plants-grow/output/how_plants_grow_master_audio_v3_fr.m4a
"""
import json
import math
import subprocess
import wave
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
VOX_WAV = ROOT / "voiceover_full_fr/master_voiceover_fr_24k.wav"
TIMELINE_JSON = ROOT / "voiceover_full_fr/timeline_v3.json"
MUS_DIR = ROOT / "music_lyria4"
OUT_DIR = ROOT / "output"
OUT_DIR.mkdir(parents=True, exist_ok=True)
OUT_M4A = OUT_DIR / "how_plants_grow_master_audio_v3_fr.m4a"
MIX_WAV = OUT_DIR / "_tmp_full_mix_v3_48k.wav"

SR = 48000


def load_pcm_f32_stereo(path: Path, sr: int = SR, af: str = "") -> np.ndarray:
    cmd = ["ffmpeg", "-y", "-loglevel", "error", "-i", str(path)]
    if af:
        cmd += ["-af", af]
    cmd += ["-ac", "2", "-ar", str(sr), "-f", "f32le", "pipe:1"]
    raw = subprocess.check_output(cmd)
    return np.frombuffer(raw, dtype=np.float32).reshape(-1, 2).copy()


def loop_fill(track: np.ndarray, n_samples: int, xf_sec: float = 3.5) -> np.ndarray:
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


def add_laser_sweep(buf: np.ndarray, t_sec: float, dur: float = 1.65, gain: float = 0.028):
    """Subtle crystalline harmonic sweep synced to pixel-matched cutaway wipes."""
    s0 = int(t_sec * SR)
    n = int(dur * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    p = t / dur
    env = np.maximum(0.0, np.sin(p * math.pi)) ** 1.4
    freq = 320.0 + 520.0 * p
    phase = 2.0 * math.pi * np.cumsum(freq) / SR
    sig = (0.55 * np.sin(phase) + 0.30 * np.sin(phase * 1.5) + 0.15 * np.sin(phase * 2.0)) * env * gain
    pan_l = np.cos(p * math.pi * 0.5)
    pan_r = np.sin(p * math.pi * 0.5)
    buf[s0:s0 + n, 0] += sig * (0.45 + 0.55 * pan_l)
    buf[s0:s0 + n, 1] += sig * (0.45 + 0.55 * pan_r)


def add_acorn_crack(buf: np.ndarray, t_sec: float, gain: float = 0.15):
    """Crisp organic woody acorn shell split."""
    rng = np.random.default_rng(42)
    s0 = int(t_sec * SR)
    n = int(0.42 * SR)
    if s0 < 0 or s0 + n >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    noise = rng.standard_normal(n).astype(np.float32)
    e1 = np.exp(-t * 50.0) * (t < 0.14)
    t2 = np.maximum(t - 0.055, 0.0)
    e2 = np.exp(-t2 * 38.0) * (t >= 0.055)
    wood_res = np.sin(2 * math.pi * 580.0 * t) * 0.45 + np.sin(2 * math.pi * 1340.0 * t) * 0.35
    sig = (noise * 0.60 + wood_res * 0.40) * (e1 * 0.85 + e2 * 1.0) * gain
    buf[s0:s0 + n, 0] += sig
    buf[s0:s0 + n, 1] += sig * 0.94


def add_cavitation_click(buf: np.ndarray, t_sec: float, gain: float = 0.24):
    """Unmistakable crisp double hydraulic cavitation snap inside dry oak xylem bark!"""
    rng = np.random.default_rng(99)
    for dt, g in ((0.0, gain), (0.14, gain * 0.55)):
        s0 = int((t_sec + dt) * SR)
        n = int(0.14 * SR)
        if s0 < 0 or s0 + n >= len(buf):
            continue
        t = np.arange(n, dtype=np.float32) / SR
        noise = rng.standard_normal(n).astype(np.float32)
        env = np.exp(-t * 115.0)
        ping = (np.sin(2 * math.pi * 2350.0 * t) * 0.52 +
                np.sin(2 * math.pi * 3900.0 * t) * 0.32 +
                np.sin(2 * math.pi * 1180.0 * t) * 0.16)
        sig = (noise * 0.32 + ping * 0.68) * env * g
        buf[s0:s0 + n, 0] += sig * 1.02
        buf[s0:s0 + n, 1] += sig * 0.96


def add_spring_rain(buf: np.ndarray, t0: float, t1: float, gain: float = 0.022):
    """Soft spring rain patter on moss (gentle filtered droplets, zero harshness)."""
    rng = np.random.default_rng(17)
    s0 = int(t0 * SR)
    s1 = int(t1 * SR)
    n = s1 - s0
    if s0 < 0 or n <= 0 or s1 >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    fade = np.minimum(t / 1.0, 1.0) * np.minimum((t[-1] - t) / 1.2, 1.0)
    # Soft rain wash via simple 1-pole smoothed noise difference (band-limited)
    raw = rng.standard_normal(n).astype(np.float32)
    wash = np.convolve(raw, np.ones(12, dtype=np.float32) / 12.0, mode="same")
    wash -= np.convolve(wash, np.ones(80, dtype=np.float32) / 80.0, mode="same")
    sig_l = wash * gain * fade
    raw_r = rng.standard_normal(n).astype(np.float32)
    wash_r = np.convolve(raw_r, np.ones(12, dtype=np.float32) / 12.0, mode="same")
    wash_r -= np.convolve(wash_r, np.ones(80, dtype=np.float32) / 80.0, mode="same")
    sig_r = wash_r * gain * fade
    # Add ~22 tiny water-drop pings
    for _ in range(22):
        di = int(rng.integers(int(0.4 * SR), max(int(0.5 * SR), n - int(0.15 * SR))))
        dn = int(0.06 * SR)
        dt = np.arange(dn, dtype=np.float32) / SR
        f0 = float(rng.uniform(1100.0, 2100.0))
        drop = np.sin(2 * math.pi * (f0 + 600.0 * dt / 0.06) * dt) * np.exp(-dt * 65.0) * (gain * 0.9)
        pan = float(rng.uniform(0.25, 0.75))
        sig_l[di:di + dn] += drop * (1.0 - pan)
        sig_r[di:di + dn] += drop * pan
    buf[s0:s1, 0] += sig_l
    buf[s0:s1, 1] += sig_r


def add_soft_breeze(buf: np.ndarray, t0: float, t1: float, gain: float = 0.020):
    """Gentle warm forest breeze / autumn leaf rustle."""
    rng = np.random.default_rng(73)
    s0 = int(t0 * SR)
    s1 = int(t1 * SR)
    n = s1 - s0
    if s0 < 0 or n <= 0 or s1 >= len(buf):
        return
    t = np.arange(n, dtype=np.float32) / SR
    env = np.maximum(0.0, np.sin(np.clip(t / max(t[-1], 0.1), 0.0, 1.0) * math.pi)) ** 1.3
    for ch in range(2):
        w = rng.standard_normal(n).astype(np.float32)
        lp = np.convolve(w, np.ones(36, dtype=np.float32) / 36.0, mode="same")
        bp = lp - np.convolve(lp, np.ones(240, dtype=np.float32) / 240.0, mode="same")
        buf[s0:s1, ch] += bp * env * gain


def add_quiz_countdown(buf: np.ndarray, gap_start: float):
    """Gentle wooden marimba 3-2-1 countdown ticks + warm reveal harmonic during 3.5s quiz pause."""
    add_shimmer(buf, gap_start + 0.35, 523.25, 0.45, 0.042)
    add_shimmer(buf, gap_start + 1.35, 587.33, 0.45, 0.042)
    add_shimmer(buf, gap_start + 2.35, 659.25, 0.45, 0.046)
    add_shimmer(buf, gap_start + 3.25, 783.99, 0.85, 0.052)


def main():
    meta = json.loads(TIMELINE_JSON.read_text(encoding="utf-8"))

    # Phone-speaker-safe, velvety documentary voice chain:
    # - highpass 80 Hz removes rumble
    # - gentle -2.2 dB @ 2.8 kHz & -1.5 dB @ 4.8 kHz eliminates harshness/sibilance on phone speakers
    # - gentle transparent compressor (2.2:1) evens out sudden loud peaks without sounding squashed
    vox_af = (
        "highpass=f=80,"
        "equalizer=f=2800:t=q:w=1.4:g=-2.2,"
        "equalizer=f=4800:t=q:w=1.8:g=-1.5,"
        "acompressor=threshold=-18dB:ratio=2.2:attack=15:release=140:makeup=1"
    )
    vox = load_pcm_f32_stereo(VOX_WAV, af=vox_af)
    total_n = len(vox)
    dur_s = total_n / float(SR)
    print(f"Loaded full French voiceover: {dur_s:.2f}s ({total_n:,} samples @ {SR} Hz)")

    # Smooth balanced voice RMS (~ -19.8 dBFS) with ultra-clean soft headroom above 0.58
    vox_rms = float(np.sqrt(np.mean(vox ** 2)) + 1e-8)
    vox *= (0.102 / vox_rms)
    vox = np.where(np.abs(vox) > 0.58, np.sign(vox) * (0.58 + 0.16 * np.tanh((np.abs(vox) - 0.58) / 0.16)), vox)

    # Assemble 5 Lyria 4 movements aligned cleanly to timeline_v3.json acts with 4.0s equal-power crossfades
    # ZERO DUCKING! Constant gentle lowered music volume + subtle vocal-pocket EQ carve (-2.5 dB @ 1.8 kHz)
    mus_af = "highpass=f=45,equalizer=f=1800:t=q:w=1.0:g=-2.5,equalizer=f=3400:t=q:w=1.2:g=-1.5"
    mus = np.zeros((total_n, 2), dtype=np.float32)
    xf_s = 4.0
    xf_n = int(xf_s * SR)
    movements = meta["movements"]

    for idx, (t0, t1, fname) in enumerate(movements):
        path = MUS_DIR / fname
        raw = load_pcm_f32_stereo(path, af=mus_af)
        rms = float(np.sqrt(np.mean(raw ** 2)) + 1e-8)
        # Constant quiet documentary bed (~ -9.5 dB below narrator RMS, ZERO ducking!)
        raw *= (0.034 / rms)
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
        print(f"  [score] {fname:28s} {t0:6.2f}s -> {t1:6.2f}s (constant bed, zero ducking)")

    # Smooth intro fade-in (1.4s) & outro fade-out (3.0s) only — ZERO dynamic ducking!
    fi = int(1.4 * SR)
    fo = int(3.0 * SR)
    mus[:fi] *= np.linspace(0.0, 1.0, fi, dtype=np.float32)[:, None]
    mus[-fo:] *= np.linspace(1.0, 0.0, fo, dtype=np.float32)[:, None]

    # Synced organic SFX cues from timeline_v3.json!
    sfx = np.zeros((total_n, 2), dtype=np.float32)
    sc = meta["sfx"]
    for t_las, dur_las in sc["lasers"]:
        add_laser_sweep(sfx, t_las, dur_las, 0.028)

    add_spring_rain(sfx, sc["spring_rain"][0], sc["spring_rain"][1], 0.020)
    add_acorn_crack(sfx, sc["acorn_crack"], 0.15)
    add_quiz_countdown(sfx, sc["quiz1"])
    add_cavitation_click(sfx, sc["cavitation_click"], 0.24)
    add_shimmer(sfx, sc["shimmer_chloro"], 659.25, 1.30, 0.032)
    add_shimmer(sfx, sc["shimmer_atp"], 783.99, 1.30, 0.034)
    add_quiz_countdown(sfx, sc["quiz2"])
    add_soft_breeze(sfx, sc["leaf_drop"], sc["leaf_drop"] + 5.0, 0.018)
    add_soft_breeze(sfx, sc["pollen_wind"][0], sc["pollen_wind"][1], 0.020)
    add_shimmer(sfx, sc["shimmer_finale"], 523.25, 1.60, 0.034)

    mix = vox + mus + sfx
    peak = float(np.max(np.abs(mix)))
    if peak > 0.85:
        mix *= (0.85 / peak)

    pcm16 = np.clip(mix * 32767.0, -32768, 32767).astype(np.int16)
    with wave.open(str(MIX_WAV), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm16.tobytes())

    # Two-pass EBU R128 mastering to -15.5 LUFS / -2.0 dBTP (comfortable YouTube level, zero mobile distortion!)
    p1 = subprocess.run([
        "ffmpeg", "-hide_banner", "-nostats", "-i", str(MIX_WAV),
        "-af", "loudnorm=I=-15.5:TP=-2.0:LRA=8:print_format=json",
        "-f", "null", "-"
    ], capture_output=True, text=True, check=True)
    j_start = p1.stderr.rfind("{")
    stats = json.loads(p1.stderr[j_start:])
    ln_af = (
        f"loudnorm=I=-15.5:TP=-2.0:LRA=8:linear=true:"
        f"measured_I={stats['input_i']}:measured_LRA={stats['input_lra']}:"
        f"measured_TP={stats['input_tp']}:measured_thresh={stats['input_thresh']}:"
        f"offset={stats['target_offset']}"
    )
    subprocess.check_call([
        "ffmpeg", "-y", "-loglevel", "error",
        "-i", str(MIX_WAV),
        "-af", ln_af,
        "-c:a", "aac", "-b:a", "192k", "-ar", str(SR),
        str(OUT_M4A),
    ])
    MIX_WAV.unlink(missing_ok=True)
    print(f"[AUDIO v3] Master ready: {OUT_M4A} ({OUT_M4A.stat().st_size / 1024:.0f} KB, {dur_s:.2f}s)")
    print(f"           Pre-master: {stats['input_i']} LUFS, TP={stats['input_tp']} dBTP -> Target: -15.5 LUFS, TP=-2.0 dBTP (zero ducking)")


if __name__ == "__main__":
    main()
