# Educational Videos

Programmatic 3D educational animations rendered natively to YouTube-ready MP4 videos using **C11 + Vulkan 1.3 (Mesa Lavapipe / GPU) + Cairo/Pango** piping raw RGBA8 frames directly into **FFmpeg** (zero temp files).

## Featured Video

### How Electricity Works — Complete Beginner's Guide (2:00 · 9:16 Vertical)
- **Native C/Vulkan 2-Minute MP4 (Primary):** [`videos/how-electricity-works/output/how_electricity_works_vk.mp4`](videos/how-electricity-works/output/how_electricity_works_vk.mp4)
- **Specs:** `1080×1920` (9:16), `30 fps`, `120.0s` (3,600 frames), `4× MSAA`, H.264 (`yuv420p`, `faststart`), `41.92 MB`, silent text-only (`7.5s` per beat for comfortable reading)
- **Source:** [`c_vulkan/src/`](c_vulkan/src/) & [`c_vulkan/shaders/`](c_vulkan/shaders/)

#### Chapters & Beats (16 Scenes · 7.5s each)
1. **Ch 1 · Atoms (`0:00 – 0:15`):** Copper Atom (nucleus & orbiting electrons) → Cutaway Copper Wire (free electrons drifting randomly)
2. **Ch 2 · Voltage & Current (`0:15 – 0:37`):** Add a Battery (Voltage push) → Powering a Light Bulb (coiled filament glow & dynamic PointLight) → Stacked `1.5V` vs. `3.0V` comparison
3. **Ch 3 · Resistance (`0:37 – 1:00`):** 3D Color-Banded Resistor Bottleneck → Conductors (copper) vs. Insulators (locked rubber) → Animated 3D Mechanical Knife Switch
4. **Ch 4 · Circuits (`1:00 – 1:22`):** Series Circuit (1 bulb breaks → both out) → Parallel Circuit (2 lanes → Lane 2 keeps shining) → Short Circuit Overheating & Sparks
5. **Ch 5 · DC, AC & Power Grid (`1:22 – 2:00`):** Direct Current (flat waveform) → Alternating Current (oscillating electrons & 3D sine wave) → Spinning N/S Magnet-in-Coil Generator → 3D Power Grid Diorama (Wind Turbine → Pylon → Transformer → Glowing Home) → 3-Key Recap (`V`, `A`, `Ω`)

## Build & Render (`c_vulkan/`)

Dependencies on Ubuntu/Debian:
```bash
sudo apt-get install -y libvulkan-dev mesa-vulkan-drivers glslang-tools libcairo2-dev libpango1.0-dev pkg-config ffmpeg
```

Build and run:
```bash
cd c_vulkan
make

# Render 12 PNG keyframes across the full 2 minutes in ~4.7 seconds
./electricity_vk --keyframes 34,41.5,49,56.5,65.2,72.5,79.5,86.5,94,101.5,109,117.5

# Render full 2-minute 1080x1920 30fps 4x MSAA MP4 directly to FFmpeg
./electricity_vk --out ../videos/how-electricity-works/output/how_electricity_works_vk.mp4 --duration 120 --fps 30 --msaa 4

# Optional: render a specific frame range (for parallel or chunked renders)
./electricity_vk --out part1.mp4 --duration 120 --fps 30 --msaa 4 --start-frame 0 --end-frame 1800
```

## Benchmark (4-Core CPU-Only VM · 1080×1920)

| Pipeline | 3D Resolution & AA | 2-Min Spec | Avg Speed | Total Time | Temp Disk |
|---|---|---|---|---|---|
| Legacy Three.js + 4× Chrome | `0.75×` WebGL, no MSAA | `24 fps` (2,880 frames) | `2.6 fps` | ~18.5 min | 2,880 JPEGs |
| **C11 + Vulkan (Lavapipe) + Cairo** | **Full `1.0×` native + `4× MSAA`** | **`30 fps` (3,600 frames)** | **`5.42 fps`** | **~11.0 min** | **0 bytes (stdin pipe)** |

*(Earlier Three.js prototype remains archived under `videos/how-electricity-works/` & `scripts/render.mjs`.)*
