#!/usr/bin/env python3
"""
Compiles photorealistic 2K PBR textures & backdrops into compact zero-dependency .ctex files
for the c_vulkan Cinema PBR renderer:
  Header: b"CTEX" + uint32 width + uint32 height + raw RGBA8 pixels (width*height*4 bytes)
Also generates paired tangent-space Normal + Roughness maps (*_nrm.ctex: RGB=normal, A=roughness)
and chroma-keys + color-bleeds alpha-cutout botanical leaf cards so zero magenta halo ever appears.
"""
import glob
import struct
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

ART_DIR = Path("/home/antigravity/.gemini/jetski/brain/v1/default/jetski_remote_agents_3p_devbox/43557ce8-437c-4b12-9ce9-1e0b7528e50b")
OUT_DIR = Path(__file__).resolve().parents[1] / "textures"
OUT_DIR.mkdir(parents=True, exist_ok=True)


def find_art(prefix: str) -> Path:
    matches = sorted(ART_DIR.glob(f"{prefix}_*.jpg")) + sorted(ART_DIR.glob(f"{prefix}_*.png"))
    if not matches:
        raise FileNotFoundError(f"Missing generated texture for prefix {prefix}")
    return matches[-1]


def write_ctex(path: Path, rgba: np.ndarray):
    h, w, c = rgba.shape
    assert c == 4 and rgba.dtype == np.uint8
    with open(path, "wb") as f:
        f.write(b"CTEX")
        f.write(struct.pack("<II", w, h))
        f.write(rgba.tobytes())
    print(f"[CTEX] {path.name:28s} {w}x{h} ({path.stat().st_size / 1024:.0f} KB)")


def derive_normal_roughness(rgb_f: np.ndarray, strength: float = 2.8, base_rough: float = 0.72, rough_var: float = 0.18) -> np.ndarray:
    """Compute clean denoised 3x3 Scharr multi-scale tangent-space normal map + roughness."""
    # Perceptual luminance height
    lum = 0.299 * rgb_f[..., 0] + 0.587 * rgb_f[..., 1] + 0.114 * rgb_f[..., 2]
    im_l = Image.fromarray((np.clip(lum, 0, 1) * 255).astype(np.uint8))
    # Mild micro-denoise removes JPEG pixel sparkle while preserving crisp organic relief
    lum_fine  = np.asarray(im_l.filter(ImageFilter.GaussianBlur(radius=0.75)), dtype=np.float32) / 255.0
    lum_med   = np.asarray(im_l.filter(ImageFilter.GaussianBlur(radius=2.6)), dtype=np.float32) / 255.0
    lum_broad = np.asarray(im_l.filter(ImageFilter.GaussianBlur(radius=7.0)), dtype=np.float32) / 255.0
    h = lum_fine * 0.42 + lum_med * 0.36 + lum_broad * 0.22

    # Periodic 3x3 Scharr derivative kernel (isotropic & smooth, zero stair-step artifacts!)
    def s(dy, dx):
        return np.roll(np.roll(h, -dy, axis=0), -dx, axis=1)

    dx = ((3.0 * s(-1, 1) + 10.0 * s(0, 1) + 3.0 * s(1, 1)) -
          (3.0 * s(-1, -1) + 10.0 * s(0, -1) + 3.0 * s(1, -1))) * (strength / 32.0)
    dy = ((3.0 * s(1, -1) + 10.0 * s(1, 0) + 3.0 * s(1, 1)) -
          (3.0 * s(-1, -1) + 10.0 * s(-1, 0) + 3.0 * s(-1, 1))) * (strength / 32.0)

    nx = -dx
    ny = -dy
    nz = np.ones_like(h)
    inv_len = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz + 1e-8)
    nx *= inv_len
    ny *= inv_len
    nz *= inv_len

    # Crevices slightly rougher (matte), raised organic ridges subtly smoother
    rough = np.clip(base_rough + (0.5 - h) * rough_var, 0.08, 0.98)

    out = np.empty((h.shape[0], h.shape[1], 4), dtype=np.uint8)
    out[..., 0] = np.clip((nx * 0.5 + 0.5) * 255.0, 0, 255).astype(np.uint8)
    out[..., 1] = np.clip((ny * 0.5 + 0.5) * 255.0, 0, 255).astype(np.uint8)
    out[..., 2] = np.clip((nz * 0.5 + 0.5) * 255.0, 0, 255).astype(np.uint8)
    out[..., 3] = np.clip(rough * 255.0, 0, 255).astype(np.uint8)
    return out


def process_material(name: str, src_prefix: str, size: int, nrm_strength: float, base_rough: float, rough_var: float):
    img = Image.open(find_art(src_prefix)).convert("RGB").resize((size, size), Image.Resampling.LANCZOS)
    rgb = np.asarray(img, dtype=np.uint8)
    rgba = np.dstack([rgb, np.full((size, size), 255, dtype=np.uint8)])
    write_ctex(OUT_DIR / f"{name}_alb.ctex", rgba)
    nrm = derive_normal_roughness(rgb.astype(np.float32) / 255.0, nrm_strength, base_rough, rough_var)
    write_ctex(OUT_DIR / f"{name}_nrm.ctex", nrm)


def process_oak_leaf_card(name: str, src_prefix: str, size: int = 1024):
    """Extract razor-clean alpha cutout from #FF00FF magenta chroma-key and dilate leaf RGB into transparent margin."""
    img = Image.open(find_art(src_prefix)).convert("RGB").resize((size, size), Image.Resampling.LANCZOS)
    rgb_f = np.asarray(img, dtype=np.float32) / 255.0
    r, g, b = rgb_f[..., 0], rgb_f[..., 1], rgb_f[..., 2]

    magenta_excess = np.minimum(r, b) - g
    alpha = np.clip(1.0 - (magenta_excess - 0.04) / 0.22, 0.0, 1.0)
    spill = np.clip(magenta_excess, 0.0, 1.0)
    r_clean = np.clip(r - spill * 0.85, 0.0, 1.0)
    b_clean = np.clip(b - spill * 0.85, 0.0, 1.0)
    rgb_clean = np.stack([r_clean, g, b_clean], axis=-1)

    mask = alpha > 0.55
    filled = rgb_clean.copy()
    cur_mask = mask.copy()
    for _ in range(18):
        inv = ~cur_mask
        if not np.any(inv):
            break
        acc = np.zeros_like(filled)
        cnt = np.zeros(cur_mask.shape, dtype=np.float32)
        for dy, dx in [(-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, 1), (-1, 1), (1, -1)]:
            sm = np.roll(np.roll(cur_mask, dy, axis=0), dx, axis=1)
            sf = np.roll(np.roll(filled, dy, axis=0), dx, axis=1)
            acc += sf * sm[..., None]
            cnt += sm.astype(np.float32)
        grow = inv & (cnt > 0.5)
        filled[grow] = acc[grow] / cnt[grow, None]
        cur_mask[grow] = True

    rgba = np.empty((size, size, 4), dtype=np.uint8)
    rgba[..., :3] = np.clip(filled * 255.0, 0, 255).astype(np.uint8)
    rgba[..., 3] = np.clip(alpha * 255.0, 0, 255).astype(np.uint8)
    write_ctex(OUT_DIR / f"{name}_alb.ctex", rgba)

    nrm = derive_normal_roughness(filled, strength=2.2, base_rough=0.38, rough_var=0.16)
    write_ctex(OUT_DIR / f"{name}_nrm.ctex", nrm)


def process_backdrop(name: str, src_prefix: str, w: int = 1920, h: int = 1080):
    img = Image.open(find_art(src_prefix)).convert("RGB").resize((w, h), Image.Resampling.LANCZOS)
    rgb = np.asarray(img, dtype=np.uint8)
    rgba = np.dstack([rgb, np.full((h, w), 255, dtype=np.uint8)])
    write_ctex(OUT_DIR / f"{name}.ctex", rgba)


def main():
    # High-res 1024x1024 PBR Material Maps (Albedo + Denoised 3x3 Scharr Tangent Normal/Roughness)
    process_material("oak_bark",    "tex_oak_bark",       1024, nrm_strength=3.8, base_rough=0.88, rough_var=0.18)
    process_material("forest_floor","tex_forest_floor",   1024, nrm_strength=2.8, base_rough=0.90, rough_var=0.16)
    process_material("subsoil",     "tex_subsoil_strata", 1024, nrm_strength=3.5, base_rough=0.92, rough_var=0.16)
    process_material("oak_wood",    "tex_oak_wood",       1024, nrm_strength=2.6, base_rough=0.76, rough_var=0.18)
    process_material("mossy_rock",  "tex_mossy_rock",     1024, nrm_strength=3.8, base_rough=0.84, rough_var=0.20)
    process_material("bio_cell",    "tex_bio_membrane",   1024, nrm_strength=2.0, base_rough=0.28, rough_var=0.14)
    process_material("protein",     "tex_cryoem_velvet",  1024, nrm_strength=1.5, base_rough=0.34, rough_var=0.12)
    process_material("root_cortex", "tex_root_cortex",    1024, nrm_strength=3.2, base_rough=0.84, rough_var=0.18)
    process_material("acorn_nut",   "tex_acorn_nut",      1024, nrm_strength=1.4, base_rough=0.24, rough_var=0.12)
    process_material("acorn_cap",   "tex_acorn_cap",      1024, nrm_strength=3.8, base_rough=0.86, rough_var=0.18)
    process_material("aged_brass",  "tex_aged_brass",     1024, nrm_strength=1.6, base_rough=0.34, rough_var=0.18)

    # Alpha-Cutout Photorealistic Veined Oak Leaf Card!
    process_oak_leaf_card("oak_leaf", "tex_oak_leaf", 1024)

    # Photorealistic 1920x1080 Documentary Backdrops
    process_backdrop("bg_woodland",    "tex_woodland_bg",    1920, 1080)
    process_backdrop("bg_leaf",        "tex_leaf_bg",        1920, 1080)
    process_backdrop("bg_chloroplast", "tex_chloroplast_bg", 1920, 1080)
    print("All v4 Cinema PBR textures & backdrops compiled successfully!")


if __name__ == "__main__":
    main()
