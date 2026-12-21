# Educational Videos

Programmatic 3D educational animations rendered natively to Instagram Reels & TikTok-ready vertical MP4 videos using **C11 + Vulkan 1.3 (Mesa Lavapipe / GPU) + Cairo/Pango** piping raw RGBA8 frames directly into **FFmpeg** (zero temp frame files), paired with custom upbeat music synthesized purely in **C11 (`<math.h>`)**.

## Featured Series: *How Electricity Works* (5 Vertical Episodes · 9:16)

Each episode is a standalone **65–79 second** vertical Reel/TikTok (`1080×1920`, `30 fps`, `4× MSAA`, H.264 `yuv420p` + `faststart` + `160 kbps` 48 kHz Stereo AAC), framed above Instagram Reels & TikTok bottom UI overlays with smooth dip-to-dark scene transitions, a per-episode `0% → 100%` progress bar, and its own original upbeat C11 soundtrack.

| Episode | Video | Length | Size | Original C11 Soundtrack (Unique Genre) | Topics Covered |
|---|---|---:|---:|---|---|
| **Part 1** | [`part1_atoms_and_current.mp4`](videos/how-electricity-works/output/part1_atoms_and_current.mp4) | `1:13` (`73s`) | `20 MB` | **Organic Indie-Pop** · E Maj · `112 BPM` *(Karplus-Strong strummed acoustic guitar, picked bass, glocken-piano & whistle call-and-response, acoustic breakdown)* | Copper Atom, Free Electrons, Instant Light (Glass Marble Tube), Inside a Battery (Anode/Cathode Chemical Pump), Voltage Push & Glowing Filament |
| **Part 2** | [`part2_voltage_ohms_watts.mp4`](videos/how-electricity-works/output/part2_voltage_ohms_watts.mp4) | `1:17` (`77s`) | `19 MB` | **Electro-Funk / Nu-Disco** · D Min · `120 BPM` *(Auto-wah Clavinet, slap Moog ladder bass w/ chromatic walk-ups, Nu-Disco brass stabs, congas & funk solo)* | Conventional (`+ → −`) vs. Electron Flow (`− → +`), `1.5V` vs. `3.0V`, Color-Banded Resistor, Ohm's Law (`I = V / R`) with Hourglass Bottleneck, Watts (`8W` LED vs. `1,500W` Heater), Conductors vs. Insulators |
| **Part 3** | [`part3_circuits_and_fuses.mp4`](videos/how-electricity-works/output/part3_circuits_and_fuses.mp4) | `1:06` (`66s`) | `17 MB` | **Jazz-Hop / Shibuya-Kei** · Bb Maj · `98 BPM` *(18% swing, stereo-tremolo 9th/13th Rhodes, Karplus-Strong walking upright bass, jazz ride, vibes & muted flugelhorn)* | Mechanical Knife Switch, Series Circuit *(Non-Spoiler 3s "Predict!" Quiz)*, Parallel Circuit *(Non-Spoiler 3s "Predict!" Quiz)*, Short Circuit Danger & Sparks, How a Glass Fuse Saves Your Home |
| **Part 4** | [`part4_capacitors_diodes_chargers.mp4`](videos/how-electricity-works/output/part4_capacitors_diodes_chargers.mp4) | `1:05` (`65s`) | `15 MB` | **Synthwave / Future Bass** · C Min · `126 BPM` *(7-voice sidechain-pumping supersaws, resonant 16th microchip acid arp, white-noise risers & half-time drop)* | Capacitors (Dual-Switch Charge & Flash-Discharge), Diodes (One-Way Valve with Flipping Battery Polarity), Direct Current (DC), Alternating Current (AC), Inside a Phone Charger PCB (`AC → 4-Diode Bridge → Smoothing Cap → 5V DC`) |
| **Part 5** | [`part5_motors_grid_birds.mp4`](videos/how-electricity-works/output/part5_motors_grid_birds.mp4) | `1:19` (`79s`) | `20 MB` | **Cinematic Orchestral Anthem** · G→A Maj · `108 BPM` *(Concert harp, grand piano, bowed string ensemble, timpani, French horn & +2 semitone finale key change)* | Spinning Magnet Generator, Electric Motors (`N`/`S` Stator + Commutator + Fan Rotor), Inside a Transformer (`4` → `12` Turns), Power Grid & Steel Lattice Pylon, Why Birds Don't Get Shocked (`10,000V` Wire + 3rd Ground Prong), 4-Essentials Recap (`V`, `A`, `Ω`, `W`) |

- **Source:** [`c_vulkan/src/`](c_vulkan/src/) (`vk_engine.c`, `hud_cairo.c`, `scene.c`, `scenes_ch3_5.c`, `scenes_extended.c`, `synth_dsp.h`, `music_tracks.h`, `music_gen.c`) & [`c_vulkan/shaders/`](c_vulkan/shaders/)

## Build & Render (`c_vulkan/`)

Dependencies on Ubuntu/Debian:
```bash
sudo apt-get install -y libvulkan-dev mesa-vulkan-drivers glslang-tools libcairo2-dev libpango1.0-dev pkg-config ffmpeg
```

Build and render any episode (`--part 1..5`):
```bash
cd c_vulkan
make

# Example: Render Part 1 (73s) video + custom C11 soundtrack and mux cleanly
./electricity_vk --part 1 --out /tmp/p1_vid.mp4 --fps 30 --msaa 4 --crf 19 --maxrate 2200
./music_gen --part 1 --duration 73 --out /tmp/music_p1.wav
ffmpeg -y -i /tmp/p1_vid.mp4 -i /tmp/music_p1.wav \
  -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 160k -ar 48000 -shortest -movflags +faststart \
  ../videos/how-electricity-works/output/part1_atoms_and_current.mp4

# Render fast verification keyframes across the 360s master timeline
./electricity_vk --duration 360 --keyframes 40,79,115,168,182,226,238,274,300,326,340
```

## Benchmark (4-Core CPU-Only VM · 1080×1920)

| Pipeline | 3D Resolution & AA | Output Spec | Avg Speed | Temp Disk |
|---|---|---|---|---|
| Legacy Three.js + 4× Chrome | `0.75×` WebGL, no MSAA | `24 fps` | `2.6 fps` | Thousands of JPEGs |
| **C11 + Vulkan (Lavapipe) + Cairo** | **Full `1.0×` native + `4× MSAA`** | **`30 fps` (5 Episodes · 10,800 frames)** | **`6.1–7.5 fps`** | **0 bytes (stdin pipe)** |

*(Earlier Three.js prototype remains archived under `videos/how-electricity-works/` & `scripts/render.mjs`.)*
