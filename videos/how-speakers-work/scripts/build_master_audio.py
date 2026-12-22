#!/usr/bin/env python3
"""
1) Run word-level alignment (faster-whisper) on Gemini TTS master_voiceover_fr_24k.wav
   to map all 28 scenes (SC00..SC27) to exact second-accurate timestamps (scenes_fr.json).
2) Synthesize the 5 live DSP acoustic demonstrations + quiz countdown ticks in Python/NumPy/SciPy
   (48 kHz stereo float32) synced precisely to the 5 demo gaps & 2 quiz pauses.
3) Assemble & sidechain-duck the 4-movement Lyria 4 studio score (muting music cleanly
   during the 5 live acoustic demonstrations) + master voiceover + DSP demos into
   output/master_audio_fr.wav & output/master_audio_fr.m4a (48 kHz stereo AAC 192 kbps).
"""
import json
import math
import subprocess
import sys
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


def synth_musical_groove(dur_s: float, sr=SR) -> np.ndarray:
    """Rich, warm musical loop (bass + warm chord synth + crisp hi-hat/kick) for Demos 2 & 3."""
    n = int(round(dur_s * sr))
    t = np.arange(n, dtype=np.float64) / sr
    out = np.zeros(n, dtype=np.float64)

    # Warm lush electric piano / brassy chord progression (D minor 9 -> Bb maj 7)
    chord_freqs = [146.83, 220.0, 261.63, 329.63, 440.0, 659.25]
    for i, f in enumerate(chord_freqs):
        # Rich harmonic content so both low-pass and high-pass filters shine!
        out += 0.08 * np.sin(2 * np.pi * f * t)
        out += 0.04 * np.sin(2 * np.pi * 2 * f * t + 0.4 * i)
        out += 0.025 * np.sin(2 * np.pi * 3 * f * t)
        out += 0.012 * np.sin(2 * np.pi * 5 * f * t)

    # Deep sub-bass pulse (73.4 Hz & 58.3 Hz) for Woofer demo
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

    # Crisp shimmering 16th-note hi-hats & bell sparkle (4 kHz - 12 kHz) for Tweeter demo!
    rng = np.random.default_rng(42)
    noise = rng.standard_normal(n)
    sos_hp = signal.butter(4, 5500.0, btype="highpass", fs=sr, output="sos")
    hi_noise = signal.sosfilt(sos_hp, noise)
    hat_phase = (t * 8.0) % 1.0
    hat_env = np.exp(-hat_phase * 36.0)
    out += 0.28 * hat_env * hi_noise

    # Sparkling arpeggio bells (1.5 kHz - 3.5 kHz)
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
    """Demo 1 (3.8s): 220 Hz pure sine -> +H2 -> +H3 -> +H4/H5 rich timbre -> +kick bass sum!"""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    f0 = 220.0
    # Smoothly fade in each harmonic one by one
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
    # Add two punchy bass kicks at t=2.85s and t=3.30s to prove superposition!
    for kt in (2.85, 3.30):
        dt = t - kt
        mask = dt >= 0
        kd = np.zeros(n)
        kf = 52.0 + 80.0 * np.exp(-np.maximum(dt, 0) * 24.0)
        kph = np.cumsum(2 * np.pi * kf / SR) * mask
        kd[mask] = np.exp(-dt[mask] * 9.0) * np.sin(kph[mask])
        sig += 0.42 * kd

    sig *= make_env(n, 0.03, 0.12, SR) * 0.78
    return np.column_stack([sig, sig]).astype(np.float32)


def synth_demo2_aliasing_bitcrush(dur_s: float) -> np.ndarray:
    """Demo 2 (4.8s): Clean 48kHz/16-bit (1.6s) -> 6 kHz aliasing (1.6s) -> 3-bit quantization crunch (1.6s)."""
    clean = synth_musical_groove(dur_s, SR)
    n = len(clean)
    s1 = int(n / 3)
    s2 = int(2 * n / 3)
    out = clean.copy()

    # Segment 2: 6 kHz zero-order hold downsample WITHOUT anti-aliasing filter -> unmistakable metallic aliasing!
    step = 8  # 48000 / 8 = 6000 Hz
    seg2 = clean[s1:s2].copy()
    aliased = np.repeat(seg2[::step], step, axis=0)[: len(seg2)]
    out[s1:s2] = aliased * 0.92

    # Segment 3: 3-bit quantization (8 levels!) -> unmistakable crunchy quantization noise!
    seg3 = clean[s2:].copy()
    levels = 3.5  # ~8 discrete steps across [-1, 1]
    crushed = np.round(seg3 * levels) / levels
    out[s2:] = crushed * 0.85

    # Tiny 20ms crossfades at boundaries
    cf = int(0.02 * SR)
    for b in (s1, s2):
        w = np.linspace(0, 1, cf, dtype=np.float32)[:, None]
        # smooth out any DC jump
        out[b - cf // 2 : b + cf // 2] *= 0.96

    return out


def synth_demo3_crossover_split(dur_s: float) -> np.ndarray:
    """Demo 3 (4.5s): Woofer LP < 250 Hz (1.5s) -> Tweeter HP > 2.5 kHz (1.5s) -> Full Range (1.5s)."""
    full = synth_musical_groove(dur_s, SR)
    n = len(full)
    s1 = int(n / 3)
    s2 = int(2 * n / 3)

    sos_lp = signal.butter(4, 240.0, btype="lowpass", fs=SR, output="sos")
    sos_hp = signal.butter(4, 2500.0, btype="highpass", fs=SR, output="sos")

    woofer = signal.sosfilt(sos_lp, full, axis=0) * 1.35
    tweeter = signal.sosfilt(sos_hp, full, axis=0) * 1.45

    out = np.zeros_like(full)
    out[:s1] = woofer[:s1]
    out[s1:s2] = tweeter[s1:s2]
    out[s2:] = full[s2:]

    # Smooth 40ms transitions
    cf = int(0.04 * SR)
    w = np.linspace(0, 1, cf, dtype=np.float32)[:, None]
    out[s1 - cf : s1] = woofer[s1 - cf : s1] * (1 - w) + tweeter[s1 - cf : s1] * w
    out[s2 - cf : s2] = tweeter[s2 - cf : s2] * (1 - w) + full[s2 - cf : s2] * w
    return np.clip(out, -0.95, 0.95).astype(np.float32)


def synth_demo4_anc_cancellation(dur_s: float) -> np.ndarray:
    """Demo 4 (3.8s): Airplane cabin drone (1.5s) -> ANC anti-wave sweeps to 180 deg -> calm near-silence!"""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    rng = np.random.default_rng(7)

    # Realistic low-frequency jet cabin rumble (95 Hz + 190 Hz harmonics + filtered pink rumble)
    raw_noise = rng.standard_normal(n)
    sos_bp = signal.butter(3, [45.0, 260.0], btype="bandpass", fs=SR, output="sos")
    rumble = signal.sosfilt(sos_bp, raw_noise) * 1.4
    engine = (
        0.32 * np.sin(2 * np.pi * 92.0 * t)
        + 0.18 * np.sin(2 * np.pi * 184.0 * t + 0.5)
        + 0.10 * np.sin(2 * np.pi * 138.0 * t)
        + 0.35 * rumble
    )

    # Smooth ANC activation from t=1.35s to t=2.15s (leaves ~8% subtle high air hiss for realism)
    anc_mix = np.clip((t - 1.35) / 0.75, 0.0, 1.0)
    anc_mix = 0.5 - 0.5 * np.cos(np.pi * anc_mix)  # smooth cosine S-curve

    # Soft activation chime right as ANC engages at 1.35s
    chime_dt = t - 1.35
    chime = np.where(chime_dt > 0, np.exp(-np.maximum(chime_dt, 0) * 10.0) * np.sin(2 * np.pi * 880.0 * np.maximum(chime_dt, 0)), 0.0) * 0.14

    # High-freq cabin air hiss (barely affected by ANC, super realistic!)
    sos_air = signal.butter(2, [1800.0, 6000.0], btype="bandpass", fs=SR, output="sos")
    air = signal.sosfilt(sos_air, rng.standard_normal(n)) * 0.025

    sig = engine * (1.0 - 0.94 * anc_mix) + air + chime
    sig *= make_env(n, 0.08, 0.15, SR) * 0.85
    return np.column_stack([sig, sig]).astype(np.float32)


def synth_demo5_binaural_360(dur_s: float) -> np.ndarray:
    """Demo 5 (4.2s): True Binaural ITD + ILD + Head-Shadow/Pinna filtering orbiting 360 deg around head!"""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR

    # Rhythmic bright chime/woodblock pulses every 0.24s so ears localize every angle crisply!
    pulse_rate = 4.2
    p = (t * pulse_rate) % 1.0
    notes = [523.25, 659.25, 783.99, 1046.50]
    idx = np.floor(t * pulse_rate).astype(int) % len(notes)
    f = np.array([notes[i] for i in idx])
    # Rich percussive pluck + warm transient click (great for ITD localization!)
    rng = np.random.default_rng(99)
    click = rng.standard_normal(n) * np.exp(-p * 120.0) * 0.35
    mono = (
        0.48 * np.exp(-p * 15.0) * np.sin(np.cumsum(2 * np.pi * f / SR))
        + 0.22 * np.exp(-p * 24.0) * np.sin(np.cumsum(2 * np.pi * 2.0 * f / SR))
        + click
    )

    # Precompute a darker low-passed copy for head-shadow & rear-pinna attenuation
    sos_dark = signal.butter(2, 1600.0, btype="lowpass", fs=SR, output="sos")
    mono_dark = signal.sosfilt(sos_dark, mono)

    # Azimuth sweeps 0 (front) -> +pi/2 (right) -> pi (back) -> -pi/2 (left) -> 2*pi (front)
    az = (t / dur_s) * 2.0 * np.pi
    sin_az = np.sin(az)   # +1 = right, -1 = left
    cos_az = np.cos(az)   # +1 = front, -1 = back

    # Max Interaural Time Difference ~0.68 ms (~33 samples at 48 kHz)
    max_itd_samp = 0.00068 * SR
    idx_base = np.arange(n, dtype=np.float64)

    # When sin_az > 0 (sound on RIGHT), LEFT ear is delayed & shadowed!
    delay_L = np.maximum(0.0, sin_az) * max_itd_samp
    delay_R = np.maximum(0.0, -sin_az) * max_itd_samp

    # Fractional sample interpolation
    bright_L = np.interp(idx_base - delay_L, idx_base, mono)
    dark_L = np.interp(idx_base - delay_L, idx_base, mono_dark)
    bright_R = np.interp(idx_base - delay_R, idx_base, mono)
    dark_R = np.interp(idx_base - delay_R, idx_base, mono_dark)

    # Rear pinna darkening (cos_az < 0) + contralateral head shadow
    rear_dark = np.clip(-cos_az, 0.0, 1.0) * 0.65
    shadow_L = np.clip(np.maximum(0.0, sin_az) * 0.72 + rear_dark * 0.45, 0.0, 0.92)
    shadow_R = np.clip(np.maximum(0.0, -sin_az) * 0.72 + rear_dark * 0.45, 0.0, 0.92)

    # Interaural Level Difference (ILD)
    gain_L = 0.85 - 0.50 * np.maximum(0.0, sin_az) + 0.15 * np.maximum(0.0, -sin_az)
    gain_R = 0.85 - 0.50 * np.maximum(0.0, -sin_az) + 0.15 * np.maximum(0.0, sin_az)

    left = ((1.0 - shadow_L) * bright_L + shadow_L * dark_L) * gain_L
    right = ((1.0 - shadow_R) * bright_R + shadow_R * dark_R) * gain_R

    env = make_env(n, 0.05, 0.12, SR) * 0.88
    return np.column_stack([left * env, right * env]).astype(np.float32)


def synth_quiz_ticks(dur_s: float) -> np.ndarray:
    """Crisp soft wooden countdown ticks at 0.3s, 1.3s, 2.3s + subtle chime at 3.25s."""
    n = int(round(dur_s * SR))
    t = np.arange(n, dtype=np.float64) / SR
    sig = np.zeros(n, dtype=np.float64)
    for idx, tick_t in enumerate([0.35, 1.35, 2.35]):
        dt = t - tick_t
        m = dt >= 0
        f = 740.0 if idx < 2 else 880.0
        sig[m] += 0.24 * np.exp(-dt[m] * 35.0) * np.sin(2 * np.pi * f * dt[m])
    # Reveal chime right before answer
    dt = t - max(0.1, dur_s - 0.28)
    m = dt >= 0
    sig[m] += 0.22 * np.exp(-dt[m] * 14.0) * (np.sin(2 * np.pi * 660.0 * dt[m]) + 0.5 * np.sin(2 * np.pi * 990.0 * dt[m]))
    return np.column_stack([sig, sig]).astype(np.float32)


def align_scenes_with_whisper(seg_offsets: dict):
    """Run faster-whisper on master_voiceover_fr_24k.wav to get exact word timestamps and map all 28 scenes."""
    from faster_whisper import WhisperModel

    vo_wav = VO_DIR / "master_voiceover_fr_24k.wav"
    ts_path = VO_DIR / "vo_timestamps_fr.json"

    if ts_path.exists():
        print(f"[cache] Loading existing word timestamps from {ts_path}")
        ts_data = json.loads(ts_path.read_text(encoding="utf-8"))
    else:
        print("Running faster-whisper (tiny, French, word_timestamps=True) for exact scene sync...")
        vo_16k = load_audio_ffmpeg(vo_wav, sr=16000, channels=1)
        model = WhisperModel("tiny", device="cpu", compute_type="int8")
        segs, info = model.transcribe(vo_16k, language="fr", word_timestamps=True, beam_size=1)
        words = []
        for s in segs:
            for w in (s.words or []):
                words.append({"s": round(w.start, 3), "e": round(w.end, 3), "w": w.word.strip()})
        ts_data = {"duration": seg_offsets["total_dur"], "word_count": len(words), "words": words}
        ts_path.write_text(json.dumps(ts_data, ensure_ascii=False, indent=2), encoding="utf-8")
        print(f"Aligned {len(words)} French words -> {ts_path}")

    # Map every scene start inside its known segment using anchor phrases!
    words = ts_data["words"]
    segs = seg_offsets["segments"]

    def find_phrase(seg_id, keywords, fallback_frac=0.0):
        st = segs[seg_id]["start"]
        en = segs[seg_id]["end"]
        seg_words = [w for w in words if st - 0.25 <= w["s"] <= en + 0.25]
        # Build normalized lower list
        for i in range(len(seg_words)):
            window = " ".join(w["w"].lower() for w in seg_words[i : i + 5])
            if all(k in window for k in keywords):
                return round(max(st, seg_words[i]["s"] - 0.08), 3)
        return round(st + (en - st) * fallback_frac, 3)

    # Exact 28-scene timeline anchors (scene_id, segment_id, keywords, fallback_frac)
    scene_anchors = [
        ("SC00_HOOK",                    "seg01_hook_act1",       None, 0.0),
        ("SC01_AIR_MOLECULES",           "seg01_hook_act1",       ["matière", "invisible"], 0.34),
        ("SC02_FREQ_AMP",                "seg01_hook_act1",       ["paramètres", "clés"], 0.65),
        ("SC03_FOURIER_SUPERPOSITION",   "seg01_hook_act1",       ["superposition"], 0.82),
        ("SC04_SAMPLING_NYQUIST",        "seg03_act2_sampling",   None, 0.0),
        ("SC05_QUANTIZATION_BITS",       "seg03_act2_sampling",   ["quantification", "arrondit"], 0.56),
        ("SC06_PCM_MEMORY",              "seg04_act2_formats",    None, 0.0),
        ("SC07_COMPRESSION_MP3",         "seg04_act2_formats",    ["streaming", "compresse"], 0.20),
        ("SC08_OS_MIXER_QUIZ1",          "seg04_act2_formats",    ["lecture", "logiciel"], 0.58),
        ("SC09_RING_BUFFER_DMA",         "seg05_act2_quiz1_ans",  ["tampon", "circulaire"], 0.34),
        ("SC10_I2S_CLOCK",               "seg06_act3_dac",        None, 0.0),
        ("SC11_DAC_RECONSTRUCTION",      "seg06_act3_dac",        ["traducteur"], 0.13),
        ("SC12_AMP_CLASS_AB",            "seg06_act3_dac",        ["minuscule"], 0.52),
        ("SC13_AMP_CLASS_D",             "seg06_act3_dac",        ["classe", "d"], 0.72),
        ("SC14_SPEAKER_EXPLODED",        "seg07_act4_speaker",    None, 0.0),
        ("SC15_LORENTZ_VOICE_COIL",      "seg07_act4_speaker",    ["magie"], 0.24),
        ("SC16_SUSPENSION_CONE",         "seg07_act4_speaker",    ["frotte"], 0.49),
        ("SC17_WOOFER_TWEETER_CROSSOVER","seg07_act4_speaker",    ["peine"], 0.73),
        ("SC18_ACOUSTIC_SHORT_QUIZ2",    "seg08_act4_quiz2_ask",  None, 0.0),
        ("SC19_ENCLOSURE_BASS_REFLEX",   "seg09_act4_enclosure",  ["utilité", "caisson"], 0.39),
        ("SC20_PRESSURE_CHAMBER",        "seg10_act5_headphones", None, 0.0),
        ("SC21_PLANAR_MAGNETIC",         "seg10_act5_headphones", ["exotiques"], 0.33),
        ("SC22_BALANCED_ARMATURE",       "seg10_act5_headphones", ["armature"], 0.57),
        ("SC23_OPEN_VS_CLOSED",          "seg10_act5_headphones", ["coque"], 0.79),
        ("SC24_ANC_PHASE",               "seg11_act6_anc",        None, 0.0),
        ("SC25_BLUETOOTH_CODECS",        "seg12_act6_bt_spatial", ["bluetooth"], 0.17),
        ("SC26_SPATIAL_HRTF",            "seg12_act6_bt_spatial", ["dernière", "illusion"], 0.46),
        ("SC27_FINALE_JOURNEY",          "seg13_finale",          None, 0.0),
    ]

    starts = []
    for sid, seg_id, kw, fb in scene_anchors:
        if kw is None:
            t0 = round(segs[seg_id]["start"], 3)
        else:
            t0 = find_phrase(seg_id, kw, fb)
        starts.append((sid, t0))

    # Enforce strict monotonic order
    total_dur = seg_offsets["total_dur"]
    scenes = []
    for i, (sid, t0) in enumerate(starts):
        if i > 0 and t0 <= scenes[-1]["start"] + 1.0:
            t0 = round(scenes[-1]["start"] + 2.0, 3)
        scenes.append({"idx": i, "id": sid, "start": t0})
    for i in range(len(scenes)):
        scenes[i]["end"] = scenes[i + 1]["start"] if i + 1 < len(scenes) else round(total_dur, 3)
        scenes[i]["dur"] = round(scenes[i]["end"] - scenes[i]["start"], 3)

    # Also embed exact demo & quiz windows for frame-accurate Vulkan animations!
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


def mix_master_audio(seg_offsets: dict, sc_data: dict):
    total_dur = seg_offsets["total_dur"]
    n_tot = int(round(total_dur * SR))

    # 1. Load Gemini TTS voiceover at 48 kHz mono -> stereo
    vo_mono = load_audio_ffmpeg(VO_DIR / "master_voiceover_fr_24k.wav", sr=SR, channels=1)
    if len(vo_mono) < n_tot:
        vo_mono = np.pad(vo_mono, (0, n_tot - len(vo_mono)))
    else:
        vo_mono = vo_mono[:n_tot]
    # Gentle warm voiceover presence & broadcast normalization
    peak_vo = np.max(np.abs(vo_mono)) + 1e-9
    vo_mono = vo_mono * (0.82 / peak_vo)
    vo_stereo = np.column_stack([vo_mono, vo_mono]).astype(np.float32)

    # 2. Load & sequence 4 Lyria 4 movements across the 6 Acts with 4-second crossfades
    m1 = load_audio_ffmpeg(MUSIC_DIR / "mov1_air_physics.mp3", sr=SR, channels=2)
    m2 = load_audio_ffmpeg(MUSIC_DIR / "mov2_digital_signal.mp3", sr=SR, channels=2)
    m3 = load_audio_ffmpeg(MUSIC_DIR / "mov3_hardware_mechanics.mp3", sr=SR, channels=2)
    m4 = load_audio_ffmpeg(MUSIC_DIR / "mov4_anc_spatial_finale.mp3", sr=SR, channels=2)

    # Act boundary timestamps from aligned scenes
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
        # Tile smoothly if track shorter than section
        if len(track) < L:
            reps = (L // len(track)) + 2
            src = np.tile(track, (reps, 1))[:L]
        else:
            src = track[:L].copy()
        # Normalize movement loudness to uniform RMS
        rms = float(np.sqrt(np.mean(src ** 2)) + 1e-6)
        src = src * (0.14 / rms)
        env = np.ones(L, dtype=np.float32)
        fi = min(int(fade_in * SR), L // 3)
        fo = min(int(fade_out * SR), L // 3)
        if fi > 0:
            env[:fi] = np.linspace(0.0, 1.0, fi, dtype=np.float32)
        if fo > 0:
            env[-fo:] = np.linspace(1.0, 0.0, fo, dtype=np.float32)
        buf[i0:i1] += src * env[:, None]

    place_track(music, m1, 0.0, t_act2 + 3.0, fade_in=0.6, fade_out=3.5)
    place_track(music, m2, t_act2 - 1.0, t_act4 + 3.0, fade_in=3.5, fade_out=3.5)
    place_track(music, m3, t_act4 - 1.0, t_act6 + 3.0, fade_in=3.5, fade_out=3.5)
    place_track(music, m4, t_act6 - 1.0, total_dur, fade_in=3.5, fade_out=2.2)

    # 3. Sidechain-duck Lyria 4 smoothly under narration + MUTE completely during the 5 live DSP demos!
    from scipy.ndimage import uniform_filter1d
    abs_vo = np.abs(vo_mono)
    vo_env = uniform_filter1d(abs_vo, size=int(0.18 * SR), mode="nearest")
    # Duck music to ~0.34 when narrator speaks, swell up to ~0.82 in brief transitions
    duck = np.where(vo_env > 0.015, 0.34, 0.82).astype(np.float32)
    duck = uniform_filter1d(duck, size=int(0.35 * SR), mode="nearest")

    # Completely mute background music during the 5 live acoustic demonstrations so viewer hears pure DSP!
    events = sc_data["events"]
    for ev_name, ev in events.items():
        if ev_name.startswith("demo"):
            a = max(0, int((ev["start"] - 0.25) * SR))
            b = min(n_tot, int((ev["end"] + 0.25) * SR))
            ramp = int(0.20 * SR)
            if b - a > 2 * ramp:
                duck[a : a + ramp] *= np.linspace(1.0, 0.0, ramp, dtype=np.float32)
                duck[a + ramp : b - ramp] = 0.0
                duck[b - ramp : b] *= np.linspace(0.0, 1.0, ramp, dtype=np.float32)

    music_ducked = music * duck[:, None]

    # 4. Synthesize & insert the 5 live DSP acoustic demos + 2 quiz ticks!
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

    # 5. Final mix + soft peak limiter
    master = vo_stereo + music_ducked + sfx
    master = np.tanh(master * 0.92) / math.tanh(0.92)
    master = np.clip(master, -0.98, 0.98).astype(np.float32)

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    wav_out = OUT_DIR / "master_audio_fr.wav"
    m4a_out = OUT_DIR / "master_audio_fr.m4a"
    save_wav_s16(wav_out, master, SR)
    subprocess.check_call([
        "ffmpeg", "-y", "-v", "error", "-i", str(wav_out),
        "-c:a", "aac", "-b:a", "192k", "-ar", str(SR), str(m4a_out)
    ])
    print(f"\nMASTER AUDIO READY: {m4a_out} ({total_dur:.2f}s, 48 kHz Stereo AAC 192 kbps)")


def main():
    seg_offsets = json.loads((VO_DIR / "seg_offsets.json").read_text(encoding="utf-8"))
    sc_data = align_scenes_with_whisper(seg_offsets)
    mix_master_audio(seg_offsets, sc_data)


if __name__ == "__main__":
    main()
