#!/usr/bin/env python3
"""
1) Run word-level alignment (faster-whisper 'base') on Gemini TTS master_voiceover_fr_24k.wav
   to map all 28 scenes (SC00..SC27) to exact sentence-start timestamps (scenes_fr.json).
2) Synthesize the 5 live DSP acoustic demonstrations + quiz countdown ticks in Python/NumPy/SciPy
   (48 kHz stereo float32) synced precisely to the 5 demo gaps & 2 quiz pauses, with matched
   loudness, clean crossfades, zero-phase kicks, and enhanced binaural 360 deg HRTF/early reflections.
3) Assemble & seamlessly loop-crossfade the 4-movement Lyria 4 studio score (constant quiet bed,
   muting cleanly ONLY during the 5 live acoustic demonstrations) + master voiceover + DSP demos,
   then apply 2-pass EBU R128 loudnorm mastering (-14.0 LUFS, -1.5 dBTP) into
   output/master_audio_fr.wav & output/master_audio_fr.m4a (48 kHz stereo AAC 192 kbps).
"""
import json
import math
import re
import subprocess
import wave
from pathlib import Path

import numpy as np
from scipy import signal

BASE_DIR = Path("/home/antigravity/JohanBaskovec/educational_videos/videos/how-speakers-work")
VO_DIR = BASE_DIR / "voiceover_fr"
MUSIC_DIR = BASE_DIR / "music_lyria4"
OUT_DIR = BASE_DIR / "output"
SR = 48000


def load_audio_ffmpeg(path: Path, sr=SR, channels=2) -> np.ndarray:
    cmd = [
        "ffmpeg", "-v", "error", "-i", str(path),
        "-f", "f32le", "-acodec", "pcm_f32le", "-ar", str(sr), "-ac", str(channels), "pipe:1"
    ]
    raw = subprocess.check_output(cmd)
    arr = np.frombuffer(raw, dtype=np.float32)
    if channels == 2:
        return arr.reshape((-1, 2)).copy()
    return arr.copy()


def save_wav_s16(path: Path, stereo: np.ndarray, sr=SR):
    path.parent.mkdir(parents=True, exist_ok=True)
    clipped = np.clip(stereo, -0.99, 0.99)
    pcm = (clipped * 32767.0).astype(np.int16)
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        wf.writeframes(pcm.tobytes())


def make_env(n, attack_s=0.015, release_s=0.05, sr=SR):
    env = np.ones(n, dtype=np.float32)
    a = min(int(attack_s * sr), n // 3)
    r = min(int(release_s * sr), n // 3)
    if a > 0:
        env[:a] = np.linspace(0.0, 1.0, a, dtype=np.float32)
    if r > 0:
        env[-r:] = np.linspace(1.0, 0.0, r, dtype=np.float32)
    return env


def normalize_rms(sig: np.ndarray, target_dbfs: float = -17.0, peak_ceiling: float = 0.78) -> np.ndarray:
    """Normalize stereo/mono clip to a consistent perceived RMS level with soft peak protection."""
    rms = float(np.sqrt(np.mean(sig.astype(np.float64) ** 2)) + 1e-12)
    target_lin = 10.0 ** (target_dbfs / 20.0)
    out = sig.astype(np.float64) * (target_lin / rms)
    pk = float(np.max(np.abs(out)) + 1e-12)
    if pk > peak_ceiling:
        # Soft tanh saturation only on peaks above ceiling
        out = peak_ceiling * np.tanh(out / peak_ceiling)
    return out.astype(np.float32)


def synth_musical_groove(dur_s: float, sr=SR) -> np.ndarray:
    """Rich, warm musical loop (bass + warm chord synth + crisp hi-hat/kick) for Demos 2 & 3."""
    n = int(round(dur_s * sr))
    t = np.arange(n, dtype=np.float64) / sr
    out = np.zeros(n, dtype=np.float64)

    # Warm lush electric piano / brassy chord progression (D minor 9)
    chord_freqs = [146.83, 220.0, 261.63, 329.63, 440.0, 659.25]
    for i, f in enumerate(chord_freqs):
        out += 0.08 * np.sin(2 * np.pi * f * t)
        out += 0.04 * np.sin(2 * np.pi * 2 * f * t + 0.4 * i)
        out += 0.025 * np.sin(2 * np.pi * 3 * f * t)
        out += 0.012 * np.sin(2 * np.pi * 5 * f * t)

    # Deep sub-bass pulse for Woofer demo
    beat_hz = 2.0  # 120 BPM
    beat_phase = (t * beat_hz) % 1.0
    kick_env = np.exp(-beat_phase * 14.0)
    kick_f = 48.0 + 95.0 * np.exp(-beat_phase * 28.0)
    kick_phase = np.cumsum(2 * np.pi * kick_f / sr)
    out += 0.42 * kick_env * np.sin(kick_phase)

    # Bassline
    bass_f = np.where((t % 2.0) < 1.0, 73.42, 65.41)
    bass_ph = np.cumsum(2 * np.pi * bass_f / sr)
    out += 0.24 * (np.sin(bass_ph) + 0.35 * np.sin(2 * bass_ph))

    # Crisp shimmering 16th-note hi-hats (5.5 kHz+) for Tweeter demo
    rng = np.random.default_rng(42)
    noise = rng.standard_normal(n)
    sos_hp = signal.butter(4, 5500.0, btype="highpass", fs=sr, output="sos")
    hi_noise = signal.sosfilt(sos_hp, noise)
    hat_phase = (t * 8.0) % 1.0
    hat_env = np.exp(-hat_phase * 36.0)
    out += 0.28 * hat_env * hi_noise

    # Sparkling arpeggio bells (1.2 kHz - 2.4 kHz)
    arp_notes = [1174.66, 1318.51, 1760.0, 2349.32, 1760.0, 1318.51]
    arp_idx = (np.floor(t * 6.0).astype(int)) % len(arp_notes)
    arp_f = np.array([arp_notes[i] for i in arp_idx])
    arp_p = (t * 6.0) % 1.0
    arp_env = np.exp(-arp_p * 12.0)
    out += 0.14 * arp_env * np.sin(np.cumsum(2 * np.pi * arp_f / sr))

    out *= make_env(n, 0.03, 0.06, sr)
    out = np.tanh(out * 0.9) * 0.72
    return np.column_stack([out, out]).astype(np.float32)


def synth_demo1_fourier_additive(dur_s: float) -> np.ndarray:
    """Demo 1 (3.8s): 220 Hz pure sine -> +H2 -> +H3 -> +H4/H5 rich timbre -> +zero-phase bass kicks."""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    f0 = 220.0
    g1 = np.clip(t / 0.08, 0, 1)
    g2 = np.clip((t - 0.75) / 0.12, 0, 1)
    g3 = np.clip((t - 1.40) / 0.12, 0, 1)
    g4 = np.clip((t - 2.00) / 0.12, 0, 1)
    g5 = np.clip((t - 2.45) / 0.12, 0, 1)

    sig = (
        0.42 * g1 * np.sin(2 * np.pi * f0 * t)
        + 0.24 * g2 * np.sin(2 * np.pi * 2 * f0 * t)
        + 0.16 * g3 * np.sin(2 * np.pi * 3 * f0 * t)
        + 0.11 * g4 * np.sin(2 * np.pi * 4 * f0 * t)
        + 0.08 * g5 * np.sin(2 * np.pi * 5 * f0 * t)
    )
    # Zero-phase punchy bass kicks at t=2.85s and t=3.30s (no attack click!)
    for kt in (2.85, 3.30):
        dt = t - kt
        mask = dt >= 0
        if np.any(mask):
            dtm = dt[mask]
            kf = 52.0 + 80.0 * np.exp(-dtm * 24.0)
            kph = np.cumsum(2 * np.pi * kf / SR)
            att = np.clip(dtm / 0.004, 0.0, 1.0)
            sig[mask] += 0.45 * att * np.exp(-dtm * 9.0) * np.sin(kph)

    sig *= make_env(n, 0.04, 0.14, SR)
    stereo = np.column_stack([sig, sig])
    return normalize_rms(stereo, target_dbfs=-19.5, peak_ceiling=0.52)


def synth_demo2_aliasing_bitcrush(dur_s: float) -> np.ndarray:
    """Demo 2 (4.8s): Clean 48kHz/16-bit (1.6s) -> 6 kHz aliasing (1.6s) -> 3-bit quantization (1.6s)."""
    clean_full = synth_musical_groove(dur_s, SR)
    n = len(clean_full)
    s1 = int(n / 3)
    s2 = int(2 * n / 3)

    # Full-length tracks for clean boundary crossfades
    step = 8  # 48000 / 8 = 6000 Hz zero-order hold downsample without anti-aliasing filter
    aliased_full = np.repeat(clean_full[::step], step, axis=0)[:n]

    levels = 3.5  # ~8 discrete steps across [-1, 1] (3-bit)
    crushed_full = np.round(clean_full * levels) / levels

    # Match each track's loudness so switching modes never shocks the listener's ears
    clean_norm = normalize_rms(clean_full, target_dbfs=-19.0, peak_ceiling=0.55)
    alias_norm = normalize_rms(aliased_full, target_dbfs=-19.5, peak_ceiling=0.55)
    crush_norm = normalize_rms(crushed_full, target_dbfs=-20.5, peak_ceiling=0.52)

    out = np.zeros_like(clean_norm)
    out[:s1] = clean_norm[:s1]
    out[s1:s2] = alias_norm[s1:s2]
    out[s2:] = crush_norm[s2:]

    # Real 25 ms equal-power crossfades across boundaries (fixes unused-w bug)
    cf = int(0.025 * SR)
    half = cf // 2
    u = np.linspace(0.0, 1.0, cf, dtype=np.float32)[:, None]
    w_out = np.cos(u * (0.5 * math.pi))
    w_in = np.sin(u * (0.5 * math.pi))

    a1, b1 = s1 - half, s1 - half + cf
    out[a1:b1] = clean_norm[a1:b1] * w_out + alias_norm[a1:b1] * w_in

    a2, b2 = s2 - half, s2 - half + cf
    out[a2:b2] = alias_norm[a2:b2] * w_out + crush_norm[a2:b2] * w_in

    out *= make_env(n, 0.03, 0.08, SR)[:, None]
    return out.astype(np.float32)


def synth_demo3_crossover_split(dur_s: float) -> np.ndarray:
    """Demo 3 (4.5s): Woofer LP < 250 Hz (1.5s) -> Tweeter HP > 2.5 kHz (1.5s) -> Full Range (1.5s)."""
    full = synth_musical_groove(dur_s, SR)
    n = len(full)
    s1 = int(n / 3)
    s2 = int(2 * n / 3)

    sos_lp = signal.butter(4, 240.0, btype="lowpass", fs=SR, output="sos")
    sos_hp = signal.butter(4, 2500.0, btype="highpass", fs=SR, output="sos")

    woofer = normalize_rms(signal.sosfilt(sos_lp, full, axis=0), target_dbfs=-18.5, peak_ceiling=0.55)
    tweeter = normalize_rms(signal.sosfilt(sos_hp, full, axis=0), target_dbfs=-20.0, peak_ceiling=0.52)
    full_n = normalize_rms(full, target_dbfs=-18.2, peak_ceiling=0.55)

    out = np.zeros_like(full_n)
    out[:s1] = woofer[:s1]
    out[s1:s2] = tweeter[s1:s2]
    out[s2:] = full_n[s2:]

    cf = int(0.04 * SR)
    u = np.linspace(0.0, 1.0, cf, dtype=np.float32)[:, None]
    w_out = np.cos(u * (0.5 * math.pi))
    w_in = np.sin(u * (0.5 * math.pi))
    out[s1 - cf : s1] = woofer[s1 - cf : s1] * w_out + tweeter[s1 - cf : s1] * w_in
    out[s2 - cf : s2] = tweeter[s2 - cf : s2] * w_out + full_n[s2 - cf : s2] * w_in
    out *= make_env(n, 0.03, 0.08, SR)[:, None]
    return np.clip(out, -0.85, 0.85).astype(np.float32)


def synth_demo4_anc_cancellation(dur_s: float) -> np.ndarray:
    """Demo 4 (3.8s): Airplane cabin drone (1.35s) -> ANC anti-wave sweeps to 180 deg -> calm near-silence."""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    rng = np.random.default_rng(7)

    raw_noise = rng.standard_normal(n)
    sos_bp = signal.butter(3, [45.0, 260.0], btype="bandpass", fs=SR, output="sos")
    rumble = signal.sosfilt(sos_bp, raw_noise) * 1.4
    engine = (
        0.32 * np.sin(2 * np.pi * 92.0 * t)
        + 0.18 * np.sin(2 * np.pi * 184.0 * t + 0.5)
        + 0.10 * np.sin(2 * np.pi * 138.0 * t)
        + 0.35 * rumble
    )
    # Normalize the pre-ANC engine noise cleanly to -16.5 dBFS so it's clear without blasting
    eng_rms = float(np.sqrt(np.mean(engine ** 2)) + 1e-12)
    engine = engine * ((10.0 ** (-16.5 / 20.0)) / eng_rms)

    # Smooth ANC activation from t=1.35s to t=2.10s
    anc_mix = np.clip((t - 1.35) / 0.75, 0.0, 1.0)
    anc_mix = 0.5 - 0.5 * np.cos(np.pi * anc_mix)

    # Soft activation chime right as ANC engages at 1.35s
    chime_dt = t - 1.35
    chime = np.where(
        chime_dt > 0,
        np.exp(-np.maximum(chime_dt, 0) * 10.0) * np.sin(2 * np.pi * 880.0 * np.maximum(chime_dt, 0)),
        0.0,
    ) * 0.075

    # Subtle high-freq cabin air hiss (barely affected by ANC, realistic!)
    sos_air = signal.butter(2, [1800.0, 6000.0], btype="bandpass", fs=SR, output="sos")
    air = signal.sosfilt(sos_air, rng.standard_normal(n)) * 0.012

    sig = engine * (1.0 - 0.94 * anc_mix) + air + chime
    sig *= make_env(n, 0.08, 0.15, SR)
    return np.column_stack([sig, sig]).astype(np.float32)


def synth_demo5_binaural_360(dur_s: float) -> np.ndarray:
    """Demo 5 (4.2s): True Binaural ITD + ILD + Head-Shadow + Rear Pinna Notch + Early Reflections (360 deg)."""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR

    # Rhythmic warm wooden marimba/chime pulses every ~0.24s for crisp azimuth tracking
    pulse_rate = 4.2
    p = (t * pulse_rate) % 1.0
    notes = [523.25, 659.25, 783.99, 1046.50]
    idx = np.floor(t * pulse_rate).astype(int) % len(notes)
    f = np.array([notes[i] for i in idx])

    # Controlled band-limited percussive attack (helps ITD without 0 dB spike clipping!)
    rng = np.random.default_rng(99)
    raw_click = rng.standard_normal(n)
    sos_clk = signal.butter(2, [1400.0, 7500.0], btype="bandpass", fs=SR, output="sos")
    click = signal.sosfilt(sos_clk, raw_click) * np.exp(-p * 95.0) * 0.18
    attack = np.clip(p / 0.012, 0.0, 1.0)
    mono = attack * (
        0.52 * np.exp(-p * 10.0) * np.sin(np.cumsum(2 * np.pi * f / SR))
        + 0.26 * np.exp(-p * 16.0) * np.sin(np.cumsum(2 * np.pi * 2.0 * f / SR))
        + 0.12 * np.exp(-p * 24.0) * np.sin(np.cumsum(2 * np.pi * 3.0 * f / SR))
    ) + click
    mono = np.tanh(mono * 1.1) * 0.85

    # 1) Contralateral head-shadow filter (warm lowpass ~1.8 kHz)
    sos_shadow = signal.butter(2, 1800.0, btype="lowpass", fs=SR, output="sos")
    mono_shadow = signal.sosfilt(sos_shadow, mono)

    # 2) Rear pinna spectral cue: characteristic 7.2 kHz pinna notch + gentle 3.8 kHz darkening
    b_notch, a_notch = signal.iirnotch(7200.0, 2.2, SR)
    mono_rear = signal.lfilter(b_notch, a_notch, mono)
    sos_rear_lp = signal.butter(2, 3600.0, btype="lowpass", fs=SR, output="sos")
    mono_rear = 0.45 * mono_rear + 0.55 * signal.sosfilt(sos_rear_lp, mono_rear)

    # Azimuth sweeps 0 (front) -> +pi/2 (right) -> pi (back) -> 3*pi/2 (left) -> 2*pi (front)
    az = (t / dur_s) * 2.0 * np.pi
    sin_az = np.sin(az)   # +1 = right, -1 = left
    cos_az = np.cos(az)   # +1 = front, -1 = back

    # Max Interaural Time Difference ~0.68 ms (~33 samples at 48 kHz)
    max_itd_samp = 0.00068 * SR
    idx_base = np.arange(n, dtype=np.float64)

    # When sin_az > 0 (sound on RIGHT), LEFT ear is delayed & shadowed
    delay_L = np.maximum(0.0, sin_az) * max_itd_samp
    delay_R = np.maximum(0.0, -sin_az) * max_itd_samp

    # Blend front vs rear pinna coloration before ear-specific head shadow
    rear_w = np.clip(-cos_az, 0.0, 1.0) * 0.85
    src_base = (1.0 - rear_w) * mono + rear_w * mono_rear

    bright_L = np.interp(idx_base - delay_L, idx_base, src_base)
    dark_L = np.interp(idx_base - delay_L, idx_base, mono_shadow)
    bright_R = np.interp(idx_base - delay_R, idx_base, src_base)
    dark_R = np.interp(idx_base - delay_R, idx_base, mono_shadow)

    shadow_L = np.clip(np.maximum(0.0, sin_az) * 0.78, 0.0, 0.88)
    shadow_R = np.clip(np.maximum(0.0, -sin_az) * 0.78, 0.0, 0.88)

    # Interaural Level Difference (ILD)
    gain_L = 0.85 - 0.52 * np.maximum(0.0, sin_az) + 0.15 * np.maximum(0.0, -sin_az)
    gain_R = 0.85 - 0.52 * np.maximum(0.0, -sin_az) + 0.15 * np.maximum(0.0, sin_az)

    left = ((1.0 - shadow_L) * bright_L + shadow_L * dark_L) * gain_L
    right = ((1.0 - shadow_R) * bright_R + shadow_R * dark_R) * gain_R

    # 3) Subtle stereo early reflections (9 ms & 15 ms cross-fed warm room taps for externalization!)
    tap1 = int(0.009 * SR)
    tap2 = int(0.015 * SR)
    sos_er = signal.butter(2, 2600.0, btype="lowpass", fs=SR, output="sos")
    er_L = signal.sosfilt(sos_er, right)
    er_R = signal.sosfilt(sos_er, left)
    left[tap1:] += 0.11 * er_L[:-tap1]
    right[tap1:] += 0.11 * er_R[:-tap1]
    left[tap2:] += 0.07 * er_R[:-tap2]
    right[tap2:] += 0.07 * er_L[:-tap2]

    env = make_env(n, 0.05, 0.12, SR)
    stereo = np.column_stack([left * env, right * env])
    return normalize_rms(stereo, target_dbfs=-18.5, peak_ceiling=0.48)


def synth_quiz_ticks(dur_s: float) -> np.ndarray:
    """Crisp soft wooden countdown ticks at 0.35s, 1.35s, 2.35s + subtle reveal chime."""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    sig = np.zeros(n, dtype=np.float64)
    for idx, tick_t in enumerate([0.35, 1.35, 2.35]):
        dt = t - tick_t
        m = dt >= 0
        f = 740.0 if idx < 2 else 880.0
        sig[m] += 0.20 * np.exp(-dt[m] * 35.0) * np.sin(2 * np.pi * f * dt[m])
    dt = t - max(0.1, dur_s - 0.28)
    m = dt >= 0
    sig[m] += 0.18 * np.exp(-dt[m] * 14.0) * (
        np.sin(2 * np.pi * 660.0 * dt[m]) + 0.5 * np.sin(2 * np.pi * 990.0 * dt[m])
    )
    return np.column_stack([sig, sig]).astype(np.float32)


def _norm_tokens(text: str) -> list[str]:
    return re.findall(r"[a-z0-9àâéèêëîïôùûüç]+", text.lower())


def align_scenes_with_whisper(seg_offsets: dict):
    """Run faster-whisper ('base') on master_voiceover_fr_24k.wav for exact sentence-start scene sync."""
    from faster_whisper import WhisperModel

    vo_wav = VO_DIR / "master_voiceover_fr_24k.wav"
    ts_path = VO_DIR / "vo_timestamps_fr.json"

    if ts_path.exists():
        print(f"[cache] Loading existing word timestamps from {ts_path}")
        ts_data = json.loads(ts_path.read_text(encoding="utf-8"))
    else:
        print("Running faster-whisper (base, French, word_timestamps=True) for exact scene sync...")
        vo_16k = load_audio_ffmpeg(vo_wav, sr=16000, channels=1)
        model = WhisperModel("base", device="cpu", compute_type="int8")
        segs, info = model.transcribe(vo_16k, language="fr", word_timestamps=True, beam_size=2)
        words = []
        for s in segs:
            for w in (s.words or []):
                words.append({"s": round(w.start, 3), "e": round(w.end, 3), "w": w.word.strip()})
        ts_data = {"duration": seg_offsets["total_dur"], "word_count": len(words), "words": words}
        ts_path.write_text(json.dumps(ts_data, ensure_ascii=False, indent=2), encoding="utf-8")
        print(f"Aligned {len(words)} French words -> {ts_path}")

    words = ts_data["words"]
    segs = seg_offsets["segments"]

    def find_sentence_start(seg_id, keywords, min_frac=0.0, fallback_frac=0.0, backtrack_to=None):
        """Token-exact search within a segment, snapping strictly to sentence start (never crossing punctuation!)."""
        st = segs[seg_id]["start"]
        en = segs[seg_id]["end"]
        min_t = st + (en - st) * min_frac
        seg_words = [w for w in words if st - 0.25 <= w["s"] <= en + 0.25]
        seg_toks = [_norm_tokens(w["w"]) for w in seg_words]

        def tok_match(kw, toks):
            if len(kw) <= 3:
                return kw in toks
            return any(t == kw or t.startswith(kw) for t in toks)

        for i in range(len(seg_words)):
            if seg_words[i]["s"] < min_t:
                continue
            # Ensure keywords[0] hits AT i (not 5 words later!) and all remaining keywords appear in [i..i+7]
            if not tok_match(keywords[0], seg_toks[i]):
                continue
            win_toks = []
            for j in range(i, min(len(seg_words), i + 7)):
                win_toks.extend(seg_toks[j])
            if all(tok_match(kw, win_toks) for kw in keywords[1:]):
                # Walk backwards from i up to 8 words, stopping IMMEDIATELY after any sentence-ending punctuation
                anchor = i
                for b in range(i - 1, max(-1, i - 9), -1):
                    if seg_words[b]["w"].rstrip().endswith((".", "?", "!")):
                        anchor = b + 1
                        break
                    anchor = b
                # If backtrack_to specified, prefer matching start word within [anchor..i]
                if backtrack_to is not None:
                    for b in range(anchor, i + 1):
                        if any(t in backtrack_to for t in seg_toks[b]):
                            anchor = b
                            break
                return round(max(st, seg_words[anchor]["s"] - 0.15), 3)
        print(f"  [WARN] Fallback used for {seg_id} keywords={keywords}")
        return round(st + (en - st) * fallback_frac, 3)

    # Exact 28-scene sentence-start anchors:
    # (scene_id, segment_id, keywords, min_frac, fallback_frac, backtrack_to)
    scene_anchors = [
        ("SC00_HOOK",                    "seg01_hook_act1",       None,                           0.00, 0.00, None),
        ("SC01_AIR_MOLECULES",           "seg01_hook_act1",       ["matière", "invisib"],         0.28, 0.35, {"le"}),
        ("SC02_FREQ_AMP",                "seg01_hook_act1",       ["paramètr"],                   0.55, 0.63, None),
        ("SC03_FOURIER_SUPERPOSITION",   "seg01_hook_act1",       ["seule", "courbe"],            0.75, 0.82, {"mais"}),
        ("SC04_SAMPLING_NYQUIST",        "seg03_act2_sampling",   None,                           0.00, 0.00, None),
        ("SC05_QUANTIZATION_BITS",       "seg03_act2_sampling",   ["ensuite", "quantif"],         0.48, 0.56, {"ensuite"}),
        ("SC06_PCM_MEMORY",              "seg04_act2_formats",    None,                           0.00, 0.00, None),
        ("SC07_COMPRESSION_MP3",         "seg04_act2_formats",    ["streaming", "compress"],      0.15, 0.21, {"pour"}),
        ("SC08_OS_MIXER_QUIZ1",          "seg04_act2_formats",    ["lecture", "logiciel"],        0.52, 0.60, {"à", "a"}),
        ("SC09_RING_BUFFER_DMA",         "seg05_act2_quiz1_ans",  ["tampon", "circul"],           0.22, 0.32, {"dernière", "derniere"}),
        ("SC10_I2S_CLOCK",               "seg06_act3_dac",        None,                           0.00, 0.00, None),
        ("SC11_DAC_RECONSTRUCTION",      "seg06_act3_dac",        ["voici", "traduct"],           0.08, 0.12, {"voici"}),
        ("SC12_AMP_CLASS_AB",            "seg06_act3_dac",        ["signal", "minuscul"],         0.44, 0.52, {"ce"}),
        ("SC13_AMP_CLASS_D",             "seg06_act3_dac",        ["pourquoi", "smartphon"],      0.62, 0.72, {"c"}),
        ("SC14_SPEAKER_EXPLODED",        "seg07_act4_speaker",    None,                           0.00, 0.00, None),
        ("SC15_LORENTZ_VOICE_COIL",      "seg07_act4_speaker",    ["voici", "magie"],             0.18, 0.24, {"voici"}),
        ("SC16_SUSPENSION_CONE",         "seg07_act4_speaker",    ["éviter", "bobine"],           0.40, 0.49, {"pour"}),
        ("SC17_WOOFER_TWEETER_CROSSOVER","seg07_act4_speaker",    ["peine", "couvrir"],           0.64, 0.73, {"un"}),
        ("SC18_ACOUSTIC_SHORT_QUIZ2",    "seg08_act4_quiz2_ask",  None,                           0.00, 0.00, None),
        ("SC19_ENCLOSURE_BASS_REFLEX",   "seg09_act4_enclosure",  ["utilité", "caisson"],         0.30, 0.39, {"d"}),
        ("SC20_PRESSURE_CHAMBER",        "seg10_act5_headphones", None,                           0.00, 0.00, None),
        ("SC21_PLANAR_MAGNETIC",         "seg10_act5_headphones", ["échelle", "exotiqu"],         0.26, 0.33, {"cette"}),
        ("SC22_BALANCED_ARMATURE",       "seg10_act5_headphones", ["armature"],                   0.48, 0.57, {"dans"}),
        ("SC23_OPEN_VS_CLOSED",          "seg10_act5_headphones", ["enfin", "coque"],             0.70, 0.78, {"enfin"}),
        ("SC24_ANC_PHASE",               "seg11_act6_anc",        None,                           0.00, 0.00, None),
        ("SC25_BLUETOOTH_CODECS",        "seg12_act6_bt_spatial", ["casque", "double"],           0.10, 0.16, {"dans"}),
        ("SC26_SPATIAL_HRTF",            "seg12_act6_bt_spatial", ["dernière", "illusion"],       0.40, 0.48, {"dernière", "derniere"}),
        ("SC27_FINALE_JOURNEY",          "seg13_finale",          None,                           0.00, 0.00, None),
    ]

    starts = []
    for sid, seg_id, kw, min_f, fb, bt in scene_anchors:
        if kw is None:
            t0 = round(segs[seg_id]["start"], 3)
        else:
            t0 = find_sentence_start(seg_id, kw, min_frac=min_f, fallback_frac=fb, backtrack_to=bt)
        starts.append((sid, t0))

    total_dur = seg_offsets["total_dur"]
    scenes = []
    for i, (sid, t0) in enumerate(starts):
        if i > 0 and t0 <= scenes[-1]["start"] + 1.0:
            t0 = round(scenes[-1]["start"] + 2.0, 3)
        scenes.append({"idx": i, "id": sid, "start": t0})
    for i in range(len(scenes)):
        scenes[i]["end"] = scenes[i + 1]["start"] if i + 1 < len(scenes) else round(total_dur, 3)
        scenes[i]["dur"] = round(scenes[i]["end"] - scenes[i]["start"], 3)

    events = {}
    for seg_id, info in segs.items():
        gt = info["gap_type"]
        if gt.startswith("demo") or gt.startswith("quiz"):
            events[gt] = {"start": info["gap_start"], "end": info["gap_end"], "dur": info["gap_after"]}

    sc_out = {"total_dur": round(total_dur, 3), "scenes": scenes, "events": events}
    sc_path = VO_DIR / "scenes_fr.json"
    sc_path.write_text(json.dumps(sc_out, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"Saved 28-scene timeline -> {sc_path}")
    for sc in scenes:
        print(f"  {sc['idx']:02d} {sc['id']:30s} {sc['start']:7.2f}s -> {sc['end']:7.2f}s ({sc['dur']:5.2f}s)")
    return sc_out


def loop_with_crossfade(track: np.ndarray, target_len: int, xfade_s: float = 4.0) -> np.ndarray:
    """Seamlessly loop an audio track to target_len using equal-power crossfades (no hard seams!)."""
    n_t = len(track)
    if n_t >= target_len:
        return track[:target_len].copy()
    xf = min(int(xfade_s * SR), n_t // 4)
    step = n_t - xf
    out = np.zeros((target_len, track.shape[1]), dtype=np.float32)
    u = np.linspace(0.0, 1.0, xf, dtype=np.float32)[:, None]
    fade_in = np.sin(u * (0.5 * math.pi))
    fade_out = np.cos(u * (0.5 * math.pi))

    pos = 0
    first = True
    while pos < target_len:
        chunk = track.copy()
        if not first and xf > 0:
            chunk[:xf] *= fade_in
        end = min(pos + n_t, target_len)
        take = end - pos
        if pos + n_t < target_len and xf > 0:
            chunk[-xf:] *= fade_out
        out[pos:end] += chunk[:take]
        pos += step
        first = False
    return out


def mix_master_audio(seg_offsets: dict, sc_data: dict):
    total_dur = seg_offsets["total_dur"]
    n_tot = int(round(total_dur * SR))

    # 1. Load Gemini TTS voiceover at 48 kHz mono -> RMS-normalized stereo (-18.0 dBFS active RMS)
    vo_mono = load_audio_ffmpeg(VO_DIR / "master_voiceover_fr_24k.wav", sr=SR, channels=1)
    if len(vo_mono) < n_tot:
        vo_mono = np.pad(vo_mono, (0, n_tot - len(vo_mono)))
    else:
        vo_mono = vo_mono[:n_tot]
    # Measure RMS over active speech frames (ignoring demo/quiz silence gaps)
    active = np.abs(vo_mono) > 0.01
    vo_rms = float(np.sqrt(np.mean(vo_mono[active].astype(np.float64) ** 2)) + 1e-9)
    vo_mono = vo_mono * ((10.0 ** (-17.5 / 20.0)) / vo_rms)
    # Soft-clip extreme plosive spikes so speech loudness is rock-steady
    vo_mono = np.tanh(vo_mono / 0.88) * 0.88
    vo_stereo = np.column_stack([vo_mono, vo_mono]).astype(np.float32)

    # 2. Load & sequence 4 Lyria 4 movements across the 6 Acts with seamless loop crossfades
    m1 = load_audio_ffmpeg(MUSIC_DIR / "mov1_air_physics.mp3", sr=SR, channels=2)
    m2 = load_audio_ffmpeg(MUSIC_DIR / "mov2_digital_signal.mp3", sr=SR, channels=2)
    m3 = load_audio_ffmpeg(MUSIC_DIR / "mov3_hardware_mechanics.mp3", sr=SR, channels=2)
    m4 = load_audio_ffmpeg(MUSIC_DIR / "mov4_anc_spatial_finale.mp3", sr=SR, channels=2)

    t_act2 = sc_data["scenes"][4]["start"]   # SC04_SAMPLING_NYQUIST
    t_act4 = sc_data["scenes"][14]["start"]  # SC14_SPEAKER_EXPLODED
    t_act6 = sc_data["scenes"][24]["start"]  # SC24_ANC_PHASE

    music = np.zeros((n_tot, 2), dtype=np.float32)

    def place_track(buf, track, t_start, t_end, fade_in=2.0, fade_out=3.0):
        i0 = max(0, int(round(t_start * SR)))
        i1 = min(n_tot, int(round(t_end * SR)))
        L = i1 - i0
        if L <= 0:
            return
        src = loop_with_crossfade(track, L, xfade_s=4.0)
        # Constant, quiet documentary background bed (~-22 dB below voice)
        rms = float(np.sqrt(np.mean(src.astype(np.float64) ** 2)) + 1e-6)
        src = src * (0.017 / rms)
        env = np.ones(L, dtype=np.float32)
        fi = min(int(fade_in * SR), L // 3)
        fo = min(int(fade_out * SR), L // 3)
        if fi > 0:
            env[:fi] = np.linspace(0.0, 1.0, fi, dtype=np.float32)
        if fo > 0:
            env[-fo:] = np.linspace(1.0, 0.0, fo, dtype=np.float32)
        buf[i0:i1] += src * env[:, None]

    place_track(music, m1, 0.0, t_act2 + 3.0, fade_in=0.8, fade_out=3.5)
    place_track(music, m2, t_act2 - 1.0, t_act4 + 3.0, fade_in=3.5, fade_out=3.5)
    place_track(music, m3, t_act4 - 1.0, t_act6 + 3.0, fade_in=3.5, fade_out=3.5)
    place_track(music, m4, t_act6 - 1.0, total_dur, fade_in=3.5, fade_out=2.5)

    # 3. Constant quiet music bed (NO voice ducking), muting cleanly ONLY during the 5 live acoustic demos
    music_gain = np.ones(n_tot, dtype=np.float32)
    events = sc_data["events"]
    for ev_name, ev in events.items():
        if ev_name.startswith("demo"):
            a = max(0, int((ev["start"] - 0.25) * SR))
            b = min(n_tot, int((ev["end"] + 0.25) * SR))
            ramp = int(0.22 * SR)
            if b - a > 2 * ramp:
                music_gain[a : a + ramp] *= np.linspace(1.0, 0.0, ramp, dtype=np.float32)
                music_gain[a + ramp : b - ramp] = 0.0
                music_gain[b - ramp : b] *= np.linspace(0.0, 1.0, ramp, dtype=np.float32)

    music_bed = music * music_gain[:, None]

    # 4. Synthesize & insert the 5 live DSP acoustic demos + 2 quiz ticks
    sfx = np.zeros((n_tot, 2), dtype=np.float32)
    demo_builders = {
        "demo1_fourier_additive": synth_demo1_fourier_additive,
        "demo2_aliasing_bitcrush": synth_demo2_aliasing_bitcrush,
        "demo3_crossover_split": synth_demo3_crossover_split,
        "demo4_anc_cancellation": synth_demo4_anc_cancellation,
        "demo5_binaural_360": synth_demo5_binaural_360,
        "quiz1_clipping": synth_quiz_ticks,
        "quiz2_acoustic_short": synth_quiz_ticks,
    }
    for ev_name, ev in events.items():
        fn = demo_builders.get(ev_name)
        if not fn:
            continue
        clip = fn(ev["dur"])
        i0 = max(0, int(round(ev["start"] * SR)))
        i1 = min(n_tot, i0 + len(clip))
        sfx[i0:i1] += clip[: i1 - i0]
        print(f"  [DSP] Placed {ev_name:26s} @ {ev['start']:.2f}s .. {ev['end']:.2f}s ({ev['dur']:.2f}s)")

    # 5. Pre-master mix + 2-pass EBU R128 loudnorm (-14.0 LUFS, -1.5 dBTP True Peak)
    master = vo_stereo + music_bed + sfx
    master = np.clip(master, -0.95, 0.95).astype(np.float32)

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    raw_wav = OUT_DIR / "master_audio_fr_premaster.wav"
    wav_out = OUT_DIR / "master_audio_fr.wav"
    m4a_out = OUT_DIR / "master_audio_fr.m4a"
    save_wav_s16(raw_wav, master, SR)

    print("Running 2-pass EBU R128 loudness mastering (-14.0 LUFS, TP=-1.8 dBTP + lookahead limiter)...")
    p1 = subprocess.run(
        ["ffmpeg", "-y", "-i", str(raw_wav), "-af", "loudnorm=I=-14:TP=-2.0:LRA=9:print_format=json", "-f", "null", "-"],
        stderr=subprocess.PIPE,
        text=True,
        check=True,
    )
    stats = json.loads(p1.stderr[p1.stderr.rfind("{"):])
    ln_filter = (
        f"loudnorm=I=-14:TP=-2.0:LRA=9:linear=true"
        f":measured_I={stats['input_i']}:measured_LRA={stats['input_lra']}"
        f":measured_TP={stats['input_tp']}:measured_thresh={stats['input_thresh']}"
        f":offset={stats['target_offset']},"
        f"alimiter=limit=-1.8dB:attack=2:release=40:level=disabled"
    )
    subprocess.check_call([
        "ffmpeg", "-y", "-v", "error", "-i", str(raw_wav),
        "-af", ln_filter, "-ar", str(SR), "-ac", "2", "-c:a", "pcm_s16le", str(wav_out)
    ])
    subprocess.check_call([
        "ffmpeg", "-y", "-v", "error", "-i", str(wav_out),
        "-c:a", "aac", "-b:a", "192k", "-ar", str(SR), str(m4a_out)
    ])
    raw_wav.unlink(missing_ok=True)
    print(f"\nMASTER AUDIO READY: {m4a_out} ({total_dur:.2f}s, 48 kHz Stereo AAC 192 kbps, -14 LUFS / <= -1.5 dBTP)")


def main():
    seg_offsets = json.loads((VO_DIR / "seg_offsets.json").read_text(encoding="utf-8"))
    sc_data = align_scenes_with_whisper(seg_offsets)
    mix_master_audio(seg_offsets, sc_data)


if __name__ == "__main__":
    main()
