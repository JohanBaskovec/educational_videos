# Educational Videos

Programmatic 3D educational animations rendered directly to YouTube-ready MP4 videos using **Three.js** + headless **Chromium** + **FFmpeg**.

## Videos

### 1. How Electricity Works — Part 1 (9:16 YouTube Shorts, 20s)
- **Scene source:** [`videos/how-electricity-works/scene.mjs`](videos/how-electricity-works/scene.mjs) & [`videos/how-electricity-works/index.html`](videos/how-electricity-works/index.html)
- **Rendered video:** [`videos/how-electricity-works/output/how_electricity_works_part1.mp4`](videos/how-electricity-works/output/how_electricity_works_part1.mp4)
- **Format:** `1080×1920` (9:16), `30 fps`, H.264 (`yuv420p`, `faststart`), text-only (no audio/music)
- **Beats:**
  1. `0.0s – 4.8s` — **What is Electricity?** (3D copper atom: nucleus & orbiting electrons)
  2. `4.8s – 9.8s` — **Free Electrons** (cutaway 3D copper wire showing random thermal drift)
  3. `9.8s – 14.8s` — **Add a Battery (Voltage)** (complete 3D circuit pushing electrons in one direction)
  4. `14.8s – 20.0s` — **Powering a Light Bulb (Current)** (helical tungsten filament heating and glowing)

## Rendering Locally

```bash
npm install

# Quick keyframe check (PNGs saved to preview/)
node scripts/render.mjs --keyframes 2.8,7.5,12.5,16.8,19.2

# Full 20-second 1080x1920 30fps MP4 render
npm run render:electricity
```
