# Educational Videos

Programmatic 3D educational animations rendered directly to YouTube-ready MP4 videos using **Three.js** + headless **Chromium** (CDP fast capture) + **FFmpeg**.

## Videos

### How Electricity Works — Complete Beginner's Guide (2:00 · 9:16 Vertical)
- **Rendered video:** [`videos/how-electricity-works/output/how_electricity_works.mp4`](videos/how-electricity-works/output/how_electricity_works.mp4)
- **Scene source:** [`videos/how-electricity-works/scene.mjs`](videos/how-electricity-works/scene.mjs), [`scenes_extra.mjs`](videos/how-electricity-works/scenes_extra.mjs), [`helpers.mjs`](videos/how-electricity-works/helpers.mjs), [`index.html`](videos/how-electricity-works/index.html)
- **Format:** `1080×1920` (9:16), `24 fps`, `120.0s` (2,880 frames), H.264 (`yuv420p`, `faststart`), silent text-only (`7.5s` per beat for relaxed reading)

#### Chapters & Beats
1. **Ch 1 · Atoms (`0:00 – 0:15`)**
   - `0:00` What is Electricity? (3D Copper Atom: nucleus & orbiting electrons)
   - `0:07` Free Electrons (Cutaway 3D copper wire & random thermal drift)
2. **Ch 2 · Voltage & Current (`0:15 – 0:37`)**
   - `0:15` Add a Battery (Voltage pushes electrons in one direction)
   - `0:22` Powering a Light Bulb (Electrons heating a coiled tungsten filament)
   - `0:30` Voltage vs. Current (Stacked 1.5V vs. 3.0V comparison)
3. **Ch 3 · Resistance (`0:37 – 1:00`)**
   - `0:37` What is Resistance? (3D resistor bottleneck & heat)
   - `0:45` Conductors vs. Insulators (Copper free flow vs. locked rubber)
   - `0:52` How a Switch Works (Animated 3D mechanical knife switch & air gap)
4. **Ch 4 · Circuits (`1:00 – 1:22`)**
   - `1:00` Series Circuits (One shared path — 1 bulb breaks, both go out)
   - `1:07` Parallel Circuits (Separate lanes — 1 breaks, the other keeps shining)
   - `1:15` Short Circuits Explained (Zero-resistance bypass overheating)
5. **Ch 5 · DC, AC & Power Grid (`1:22 – 2:00`)**
   - `1:22` Direct Current (DC steady push & flat waveform)
   - `1:30` Alternating Current (AC oscillating electrons & 3D sine wave)
   - `1:37` How Generators Work (Spinning N/S bar magnet inside copper coil)
   - `1:45` From Plant to Your Home (3D wind turbine, pylon, transformer & home)
   - `1:52` Recap — The 3 Keys of Electricity (Voltage, Current & Resistance)

## Rendering Locally

```bash
npm install

# Quick keyframe previews (saved to preview/)
node scripts/render.mjs --keyframes 4,11,19,27,34,41.5,49,56.5,65.2,72.5,79.5,86.5,94,101.5,109,117.5

# Full 2-minute 1080x1920 30fps MP4 render
npm run render:electricity
```
