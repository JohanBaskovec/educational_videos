# Educational Videos

Programmatic 3D educational animations rendered natively to **16:9 YouTube (`1920×1080`)** and **9:16 Instagram Reels & TikTok (`1080×1920`)** MP4 videos using **C11 + Vulkan 1.3 (Mesa Lavapipe / GPU) + Cairo/Pango** piping raw RGBA8 frames directly into **FFmpeg** (zero temp frame files), paired with **Gemini 3.8 Flash TTS** narration, **Lyria 4** studio music, and custom multi-genre soundtracks synthesized purely in **C11 (`<math.h>`)**.

## Flagship 16:9 YouTube Video (English & Français)

| Language | Video | Length | Size | Narrator (`gemini-3.8-flash-tts`) | Soundtrack |
|---|---|---:|---:|---|---|
| **English** | [`how_electricity_works_16x9_youtube.mp4`](videos/how-electricity-works/output/how_electricity_works_16x9_youtube.mp4) | `12:58` (`778.2s`) | `85.1 MB` | `en-us-ludo` ([`master_voiceover_ludo.mp3`](videos/how-electricity-works/voiceover_16x9/master_voiceover_ludo.mp3)) | 4-Movement **Lyria 4** Studio Score (`48 kHz` Stereo, sidechain-ducked) |
| **Français** | [`how_electricity_works_16x9_youtube_fr.mp4`](videos/how-electricity-works/output/how_electricity_works_16x9_youtube_fr.mp4) | `13:44` (`823.7s`) | `85.7 MB` | `fr-fr-tutor-6` ([`master_voiceover_fr.mp3`](videos/how-electricity-works/voiceover_16x9_fr/master_voiceover_fr.mp3)) | 4-Movement **Lyria 4** Studio Score (`48 kHz` Stereo, sidechain-ducked) |

- **Engine:** [`c_vulkan/youtube_vk`](c_vulkan/src/yt_main.c) (`1920×1080`, `30 fps`, `4× MSAA`, `--lang en|fr`, `hud_16x9.c`, `yt_scenes_a.c`, `yt_scenes_b.c`, `yt_i18n_fr.c`) — all **31 widescreen 3D scenes**, split-screen comparisons, live oscilloscopes, and two non-spoiler `3.2s` interactive quiz pauses synced word-for-word to each language.

<details>
<summary><b>YouTube Chapters — English (31 Scenes · 6 Acts)</b></summary>

- `00:00` The Snail Paradox (Drift vs. Electric Field)
- `00:19` Act 1: Zooming Down to the Atom & Sea of Free Electrons
- `00:51` Conductors vs. Insulators & Electric-Field Speed
- `01:36` Static Electricity & 3,000,000 V/m Lightning
- `02:14` Act 2: Inside a Battery & The Water Pipe Analogy
- `03:02` Voltage, Ben Franklin's 1752 Coin Flip & Ohm's Law (`I = V / R`)
- `04:09` Watts = Volts × Amps (`8W` LED vs. `1,500W` Heater)
- `04:38` Act 3: Switches, Series & Parallel Circuits (Interactive Puzzles!)
- `05:45` Short Circuits, Glass Fuses, The 3rd Prong & GFCI / RCD Safety
- `07:13` Act 4: Capacitors, Diodes & MOSFET Transistors (+ Digital `AND` Gate)
- `08:43` Direct (DC) vs. Alternating (AC) & Inside a Power Adapter (Live Oscilloscope)
- `09:51` Act 5: Spinning Magnet Generators & Electric Motors
- `10:36` War of the Currents (`P = I² × R`) & Inside a Transformer
- `11:29` Act 6: 3-Phase Power Grid, Why Birds Don't Get Shocked & Solar Panels
- `12:34` Electricity in 4 Simple Ideas (`V`, `A`, `Ω`, `W`)

</details>

<details>
<summary><b>Chapitres YouTube — Français (31 scènes · 6 actes)</b></summary>

- `00:00` Le paradoxe de l'escargot (dérive vs champ électrique)
- `00:20` Acte 1 : Zoom jusqu'à l'atome & mer d'électrons libres
- `00:54` Conducteurs vs isolants & vitesse du champ électrique
- `01:40` Électricité statique & foudre à 3 000 000 V/m
- `02:16` Acte 2 : Dans une pile & analogie des tuyaux d'eau
- `03:18` Tension, le pile ou face de Benjamin Franklin & loi d'Ohm (`I = V / R`)
- `04:27` Watts = Volts × Ampères (LED `8 W` vs radiateur `1 500 W`)
- `04:55` Acte 3 : Interrupteurs, circuits en série & en parallèle (Énigmes !)
- `06:06` Court-circuit, fusible, prise de terre & différentiel `30 mA`
- `07:46` Acte 4 : Condensateurs, diodes & transistors (+ porte logique `ET`)
- `09:15` Courant continu (CC) vs alternatif (CA) & chargeur (Oscilloscope en direct)
- `10:29` Acte 5 : Générateurs à aimant tournant & moteurs électriques
- `11:17` Guerre des courants (`P = I² × R`) & transformateur
- `12:12` Acte 6 : Courant triphasé, oiseaux sur les fils & panneaux solaires
- `13:20` L'électricité en 4 idées simples (`V`, `A`, `Ω`, `W`)

</details>

## Companion Series: *How Electricity Works* (5 Vertical Episodes · 9:16)

Each episode is a standalone **65–79 second** vertical Reel/TikTok (`1080×1920`, `30 fps`, `4× MSAA`, H.264 `yuv420p` + `faststart` + `160 kbps` 48 kHz Stereo AAC), framed above Instagram Reels & TikTok bottom UI overlays with smooth dip-to-dark scene transitions, a per-episode `0% → 100%` progress bar, and its own original upbeat C11 soundtrack.

| Episode | Video | Length | Size | Original C11 Soundtrack (Unique Genre) | Topics Covered |
|---|---|---:|---:|---|---|
| **Part 1** | [`part1_atoms_and_current.mp4`](videos/how-electricity-works/output/part1_atoms_and_current.mp4) | `1:13` (`73s`) | `20 MB` | **Organic Indie-Pop** · E Maj · `112 BPM` *(Karplus-Strong strummed acoustic guitar, picked bass, glocken-piano & whistle call-and-response, acoustic breakdown)* | Copper Atom, Free Electrons, Instant Light (Glass Marble Tube), Inside a Battery (Anode/Cathode Chemical Pump), Voltage Push & Glowing Filament |
| **Part 2** | [`part2_voltage_ohms_watts.mp4`](videos/how-electricity-works/output/part2_voltage_ohms_watts.mp4) | `1:17` (`77s`) | `19 MB` | **Electro-Funk / Nu-Disco** · D Min · `120 BPM` *(Auto-wah Clavinet, slap Moog ladder bass w/ chromatic walk-ups, Nu-Disco brass stabs, congas & funk solo)* | Conventional (`+ → −`) vs. Electron Flow (`− → +`), `1.5V` vs. `3.0V`, Color-Banded Resistor, Ohm's Law (`I = V / R`) with Hourglass Bottleneck, Watts (`8W` LED vs. `1,500W` Heater), Conductors vs. Insulators |
| **Part 3** | [`part3_circuits_and_fuses.mp4`](videos/how-electricity-works/output/part3_circuits_and_fuses.mp4) | `1:06` (`66s`) | `17 MB` | **Jazz-Hop / Shibuya-Kei** · Bb Maj · `98 BPM` *(18% swing, stereo-tremolo 9th/13th Rhodes, Karplus-Strong walking upright bass, jazz ride, vibes & muted flugelhorn)* | Mechanical Knife Switch, Series Circuit *(Non-Spoiler 3s "Predict!" Quiz)*, Parallel Circuit *(Non-Spoiler 3s "Predict!" Quiz)*, Short Circuit Danger & Sparks, How a Glass Fuse Saves Your Home |
| **Part 4** | [`part4_capacitors_diodes_chargers.mp4`](videos/how-electricity-works/output/part4_capacitors_diodes_chargers.mp4) | `1:05` (`65s`) | `15 MB` | **Synthwave / Future Bass** · C Min · `126 BPM` *(7-voice sidechain-pumping supersaws, resonant 16th microchip acid arp, white-noise risers & half-time drop)* | Capacitors (Dual-Switch Charge & Flash-Discharge), Diodes (One-Way Valve with Flipping Battery Polarity), Direct Current (DC), Alternating Current (AC), Inside a Phone Charger PCB (`AC → 4-Diode Bridge → Smoothing Cap → 5V DC`) |
| **Part 5** | [`part5_motors_grid_birds.mp4`](videos/how-electricity-works/output/part5_motors_grid_birds.mp4) | `1:19` (`79s`) | `20 MB` | **Cinematic Orchestral Anthem** · G→A Maj · `108 BPM` *(Concert harp, grand piano, bowed string ensemble, timpani, French horn & +2 semitone finale key change)* | Spinning Magnet Generator, Electric Motors (`N`/`S` Stator + Commutator + Fan Rotor), Inside a Transformer (`4` → `12` Turns), Power Grid & Steel Lattice Pylon, Why Birds Don't Get Shocked (`10,000V` Wire + 3rd Ground Prong), 4-Essentials Recap (`V`, `A`, `Ω`, `W`) |

- **Shared Engine (`c_vulkan/src/`):** `vk_engine.c` (mega-slab Vulkan renderer), `hud_common.c` (shared Cairo/Pango HUD & 64-bit compositor), `render_cli.c` (unified CLI & FFmpeg stdin pipe), `mesh.c`, `bmesh.h`, plus per-video modules (`electricity_vk`, `youtube_vk`, `speakers_vk`, `music_gen`, `sfx_gen`) & [`c_vulkan/shaders/`](c_vulkan/shaders/)
- **Shared Pipeline (`scripts/`):** `blender_utils.py`, `render_chunks.sh`, `generate_tts.py`, `generate_lyria4.py`, `upload_to_vps.py`

## Build & Render (`c_vulkan/`)

Dependencies on Ubuntu/Debian:
```bash
sudo apt-get install -y libvulkan-dev mesa-vulkan-drivers glslang-tools libcairo2-dev libpango1.0-dev pkg-config ffmpeg
```

Build and render any video:
```bash
cd c_vulkan
make

# Example: Render Part 1 (73s) video + custom C11 soundtrack and mux cleanly
./electricity_vk --part 1 --out /tmp/p1_vid.mp4 --fps 30 --msaa 4 --crf 19 --maxrate 2200
./music_gen --part 1 --duration 73 --out /tmp/music_p1.wav
ffmpeg -y -i /tmp/p1_vid.mp4 -i /tmp/music_p1.wav \
  -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 160k -ar 48000 -shortest -movflags +faststart \
  ../videos/how-electricity-works/output/part1_atoms_and_current.mp4

# Render fast verification keyframes across a timeline
./electricity_vk --duration 360 --keyframes 40,79,115,168,182,226,238,274,300,326,340
./speakers_vk --msaa 2 --preview-dir /tmp/spk_preview --keyframes 6.8,22.5,394.0,675.0,782.0
```

## Benchmark (4-Core CPU-Only VM · 1080×1920)

| Pipeline | 3D Resolution & AA | Output Spec | Avg Speed | Temp Disk |
|---|---|---|---|---|
| Legacy Three.js + 4× Chrome *(removed)* | `0.75×` WebGL, no MSAA | `24 fps` | `2.6 fps` | Thousands of JPEGs |
| **C11 + Vulkan (Lavapipe) + Cairo** | **Full `1.0×` native + `4× MSAA`** | **`30 fps` (5 Episodes · 10,800 frames)** | **`6.1–7.5 fps`** | **0 bytes (stdin pipe)** |
