# Educational Videos

Programmatic 3D educational animations rendered natively to Reels/TikTok/YouTube-ready MP4 videos using **C11 + Vulkan 1.3 (Mesa Lavapipe / GPU) + Cairo/Pango** piping raw RGBA8 frames directly into **FFmpeg** (zero temp frame files).

## Featured Video

### How Electricity Works — Complete 6-Minute Visual Guide (6:00 · 9:16 Vertical)
- **Native C/Vulkan 6-Minute MP4 (Primary):** [`videos/how-electricity-works/output/how_electricity_works_vk.mp4`](videos/how-electricity-works/output/how_electricity_works_vk.mp4)
- **Specs:** `1080×1920` (9:16 vertical for Instagram Reels / TikTok), `30 fps`, `360.0s` (10,800 frames), `4× MSAA`, H.264 (`yuv420p`, `faststart`) + 48 kHz Stereo AAC (`160 kbps`, 108 BPM D-Major upbeat science soundtrack synthesized natively in C11, `-13.2 LUFS`), `70.8 MB`
- **Source:** [`c_vulkan/src/`](c_vulkan/src/) (`vk_engine.c`, `hud_cairo.c`, `scene.c`, `scenes_ch3_5.c`, `scenes_extended.c`, `music_gen.c`) & [`c_vulkan/shaders/`](c_vulkan/shaders/)

#### Full 28-Beat Curriculum (`0:00 – 6:00`)
- **Atoms & Electron Flow (`0:00 – 1:37`):** Copper Atom → Free Electrons in Copper → *Why Lights Turn On Instantly* (packed glass marble tube) → *Inside a Battery* (cutaway chemical pump + discharging & recharging) → Voltage Push → Glowing Bulb Filament → *Conventional (`+ → −`) vs. Electron Flow (`− → +`)* → `1.5V` vs. `3.0V` comparison
- **Resistance, Ohm's Law & Power (`1:37 – 2:30`):** 3D Color-Banded Resistor Bottleneck → *Ohm's Law (`I = V / R`)* with live animated `V / A / Ω` gauge → *Watts (`W = V × A`)* comparing an `8W` cool LED vs. a `1,500W` fiery heating coil → Conductors vs. Insulators
- **Circuits & Protection (`2:30 – 3:36`):** Animated Mechanical Knife Switch → Series Circuit *(with 3-second "Predict!" countdown)* → Parallel Circuit *(with 3-second "Predict!" countdown)* → Short Circuit Overheating & Sparks → *How a Fuse Saves Your Home* (3D glass-tube fuse melting & snapping cleanly)
- **Electronics, AC/DC & Power Grid (`3:36 – 6:00`):** *Capacitors* (parallel plates charging & flash-discharging) → *Diodes* (one-way semiconductor valve) → Direct Current (DC) → Alternating Current (AC) → *How Your Phone Charger Works* (`AC → 4-Diode Bridge → Smoothing Capacitor → 5V DC`) → Spinning Magnet Generator → *Electric Motors* (reverse of a generator spinning a 3D fan rotor) → *Inside a Transformer* (iron core ring stepping `4` turns → `12` turns) → Power Grid Diorama → *Why Birds Don't Get Shocked* (3D bird on 10,000V wire + 3rd Ground prong safety) → Clean 4-Essentials Recap (`V`, `A`, `Ω`, `W`)

## Build & Render (`c_vulkan/`)

Dependencies on Ubuntu/Debian:
```bash
sudo apt-get install -y libvulkan-dev mesa-vulkan-drivers glslang-tools libcairo2-dev libpango1.0-dev pkg-config ffmpeg
```

Build and run:
```bash
cd c_vulkan
make

# Render verification keyframes across the 6-minute timeline in ~5 seconds
./electricity_vk --duration 360 --keyframes 28.5,46.0,79.0,115.0,132.0,166.5,209.5,226.0,235.5,274.0,300.0,314.0,340.0,355.0

# Render full 6-minute 1080x1920 30fps 4x MSAA video (or split via --start-frame / --end-frame)
./electricity_vk --out /tmp/video_silent.mp4 --duration 360 --fps 30 --msaa 4 --crf 21 --maxrate 1650

# Synthesize 6-minute 48kHz stereo upbeat science soundtrack purely in C11 & mux losslessly
./music_gen --out /tmp/soundtrack.wav --duration 360
ffmpeg -y -i /tmp/video_silent.mp4 -i /tmp/soundtrack.wav -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 160k -movflags +faststart ../videos/how-electricity-works/output/how_electricity_works_vk.mp4
```

## Benchmark (4-Core CPU-Only VM · 1080×1920)

| Pipeline | 3D Resolution & AA | Output Spec | Avg Speed | Temp Disk |
|---|---|---|---|---|
| Legacy Three.js + 4× Chrome | `0.75×` WebGL, no MSAA | `24 fps` | `2.6 fps` | Thousands of JPEGs |
| **C11 + Vulkan (Lavapipe) + Cairo** | **Full `1.0×` native + `4× MSAA`** | **`30 fps` (10,800 frames / 6:00)** | **`~6.0 fps`** | **0 bytes (stdin pipe)** |

*(Earlier Three.js prototype remains archived under `videos/how-electricity-works/` & `scripts/render.mjs`.)*
