"""
Blender 4.0 PHOTOREALISTIC CINEMA Pack 3: Confocal-Microscopy Oak Leaf Cross-Section Diorama.
Uses 2K photorealistic `bio_cell` Albedo + Normal Map + BVH Raytraced AO + real 2048x2048 soft cast shadows
on sliced-open hexagonal palisade cells (vacuoles, nuclei, chloroplasts), fused Metaball spongy mesophyll,
helical-spiral xylem + perforated sieve-plate phloem leaf vein, and ribbed anatomical stoma guard cells!
Exports videos/how-plants-grow/assets/cinema_leaf.cmesh
"""
import math
import random
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector, noise

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[2]
sys.path.insert(0, str(REPO_ROOT / "scripts"))
sys.path.insert(0, str(SCRIPT_DIR))

from blender_utils import append_cyl, clear_scene, finalize_bm
from botanical_geo import append_displaced_sphere, append_displaced_tube, create_metaball_mesh_object
from build_leaf_interior_pack import append_cutaway_palisade_cell
from cinema_export_utils import export_cmesh, make_cin_mat

OUT_CMESH = REPO_ROOT / "videos/how-plants-grow/assets/cinema_leaf.cmesh"


def main():
    clear_scene()
    rng = random.Random(55)

    # Seamless object-space triplanar mapping (uv_scale < 0) with translucent cellulose microfibril gel & silky bio surfaces!
    mat_cuticle = make_cin_mat("WaxyCuticle", mat_key="bio_cell", base_color=(0.56, 0.92, 0.40), alpha=0.32, rough_scale=0.45, mode=2.0, uv_scale=-0.85)
    mat_epi     = make_cin_mat("Epidermis",   mat_key="bio_cell", base_color=(0.58, 0.88, 0.42), rough_scale=0.95, mode=3.0, uv_scale=-1.05)
    mat_pal     = make_cin_mat("Palisade",    mat_key="bio_cell", base_color=(0.30, 0.78, 0.24), rough_scale=0.95, mode=3.0, uv_scale=-1.15)
    mat_vac     = make_cin_mat("Vacuole",     mat_key="plain",    base_color=(0.20, 0.72, 0.96), alpha=0.38, rough_scale=0.20, mode=2.0)
    mat_nuc     = make_cin_mat("Nucleus",     mat_key="protein",  base_color=(0.66, 0.24, 0.84), rough_scale=0.90, mode=3.0, uv_scale=-2.2)
    mat_spongy  = make_cin_mat("Spongy",      mat_key="bio_cell", base_color=(0.38, 0.82, 0.30), rough_scale=0.95, mode=3.0, uv_scale=-0.95)
    mat_chloro  = make_cin_mat("Chloroplast", mat_key="protein",  base_color=(0.06, 0.48, 0.14), emissive=(0.06, 0.38, 0.10), emissive_strength=0.18, rough_scale=0.75, mode=3.0, uv_scale=-2.6)
    mat_sheath  = make_cin_mat("BundleSheath",mat_key="bio_cell", base_color=(0.50, 0.84, 0.42), rough_scale=0.95, mode=3.0, uv_scale=-1.15)
    mat_xylem   = make_cin_mat("XylemLignin", mat_key="protein",  base_color=(0.14, 0.62, 0.98), rough_scale=0.80, mode=3.0, uv_scale=-1.5)
    mat_phloem  = make_cin_mat("PhloemSieve", mat_key="protein",  base_color=(0.96, 0.62, 0.14), rough_scale=0.85, mode=3.0, uv_scale=-1.5)
    mat_guard   = make_cin_mat("StomaGuard",  mat_key="bio_cell", base_color=(0.52, 0.92, 0.24), emissive=(0.14, 0.36, 0.04), emissive_strength=0.16, rough_scale=0.90, mode=3.0, uv_scale=-1.3)
    mat_grib    = make_cin_mat("StomaRibs",   mat_key="plain",    base_color=(0.74, 0.94, 0.42), rough_scale=0.55, mode=3.0)

    # 1) Wavy waxy cuticle
    bm_cut = bmesh.new()
    nx, ny = 34, 14
    tv, bv = [], []
    for ix in range(nx):
        u = ix / float(nx - 1) - 0.5
        rt, rb = [], []
        for iy in range(ny):
            v = iy / float(ny - 1) - 0.5
            x, y = u * 6.0, v * 2.5 + 0.25
            rip = 0.03 * math.cos(x * 11.2) * math.cos(y * 11.2) + 0.02 * noise.noise(Vector((x, y, 0.5)))
            rt.append(bm_cut.verts.new((x, y, 1.40 + rip)))
            rb.append(bm_cut.verts.new((x, y, 1.32 + rip)))
        tv.append(rt)
        bv.append(rb)
    for ix in range(nx - 1):
        for iy in range(ny - 1):
            bm_cut.faces.new((tv[ix][iy], tv[ix + 1][iy], tv[ix + 1][iy + 1], tv[ix][iy + 1]))
            bm_cut.faces.new((bv[ix][iy], bv[ix][iy + 1], bv[ix + 1][iy + 1], bv[ix + 1][iy]))
        bm_cut.faces.new((tv[ix][0], bv[ix][0], bv[ix + 1][0], tv[ix + 1][0]))

    # 2) Upper & Lower Epidermis
    bm_epi = bmesh.new()
    for ix in range(-5, 6):
        for iy in range(-1, 4):
            cx = ix * 0.54 + (0.27 if iy % 2 else 0.0)
            cy = iy * 0.48 - 0.05
            append_displaced_sphere(bm_epi, (cx, cy, 1.15), 0.285, subdiv=2, scale=(1.04, 0.98, 0.44), noise_amp=0.06, seed_off=(ix, iy, 0.3))
            if not (abs(cx) < 0.88 and cy < 0.72):
                append_displaced_sphere(bm_epi, (cx, cy, -1.16), 0.285, subdiv=2, scale=(1.04, 0.98, 0.42), noise_amp=0.06, seed_off=(ix, iy, 2.7))

    # 3) Sliced-open front palisade cells + vacuoles, nuclei, chloroplasts
    bm_pal, bm_vac, bm_nuc, bm_chl = bmesh.new(), bmesh.new(), bmesh.new(), bmesh.new()
    for ix in range(-5, 6):
        for iy in range(0, 3):
            cx = ix * 0.50 + (0.16 if iy % 2 else 0.0)
            cy = -0.35 + iy * 0.52
            if iy == 0 and -1.85 < cx < -1.05:
                continue
            is_front = (iy == 0)
            append_cutaway_palisade_cell(bm_pal, cx, cy, -0.04, 0.96, r_out=0.225, wall_t=0.036, open_front=is_front, segs=18)
            if is_front:
                append_displaced_sphere(bm_vac, (cx, cy + 0.03, 0.46), 0.135, subdiv=2, scale=(0.88, 0.72, 2.55), noise_amp=0.05, seed_off=(ix * 1.3, 0, 0.5))
                append_displaced_sphere(bm_nuc, (cx + rng.uniform(-0.04, 0.04), cy + 0.08, 0.72 + rng.uniform(-0.08, 0.06)), 0.068, subdiv=2, scale=(1.0, 0.85, 1.05), noise_amp=0.04)
                for k in range(9):
                    ang = -0.02 * math.pi + (k / 8.0) * 1.04 * math.pi
                    append_displaced_sphere(bm_chl, (cx + math.cos(ang) * 0.155, cy + math.sin(ang) * 0.155, 0.08 + ((k * 0.29 + ix * 0.17) % 0.80)),
                                            0.056, subdiv=2, scale=(1.25, 0.65, 0.72), noise_amp=0.04)
            else:
                for k in range(5):
                    ang = k * 1.25 + ix * 0.7
                    append_displaced_sphere(bm_chl, (cx + math.cos(ang) * 0.19, cy + math.sin(ang) * 0.19, 0.12 + k * 0.18), 0.058, subdiv=1, scale=(1.2, 0.7, 0.65), noise_amp=0.04)

    # 4) Metaball-fused organic spongy mesophyll
    spongy_mb = [
        ((-2.35, -0.08, -0.45), 0.44), ((-2.02, 0.22, -0.60), 0.42), ((-2.42, 0.52, -0.36), 0.44),
        ((-1.10, -0.12, -0.68), 0.38), ((-0.86, 0.40, -0.58), 0.40), ((-1.22, 0.72, -0.40), 0.40),
        ((1.05, -0.14, -0.52), 0.42), ((1.42, 0.14, -0.60), 0.45), ((1.20, 0.52, -0.42), 0.44),
        ((1.82, -0.10, -0.42), 0.44), ((2.22, 0.18, -0.56), 0.46), ((2.02, 0.62, -0.36), 0.44),
        ((0.76, 0.62, -0.62), 0.38), ((2.45, -0.16, -0.66), 0.40),
    ]
    obj_spongy = create_metaball_mesh_object("leaf_spongy", spongy_mb, resolution=0.072, threshold=0.44, mat=mat_spongy)
    for (sx, sy, sz), sr in spongy_mb:
        for k in range(3):
            ang = k * 2.1 + sx
            append_displaced_sphere(bm_chl, (sx + math.cos(ang) * sr * 0.72, sy - sr * 0.45, sz + math.sin(ang) * sr * 0.55),
                                    0.052, subdiv=2, scale=(1.2, 0.65, 0.70), noise_amp=0.04)

    # 5) Bundle-sheath wrapped Leaf Vein (helical Xylem + sieve-plate Phloem)
    bm_sheath, bm_xyl, bm_phl = bmesh.new(), bmesh.new(), bmesh.new()
    for k in range(12):
        ang = k * (2.0 * math.pi / 12.0)
        bx, bz = -1.52 + math.cos(ang) * 0.52, -0.12 + math.sin(ang) * 0.50
        for ry in (-0.35, 0.25, 0.85):
            append_displaced_sphere(bm_sheath, (bx, ry, bz), 0.16, subdiv=2, scale=(0.85, 1.55, 0.85), noise_amp=0.05)

    for vx, vz, vr in [(-1.66, 0.12, 0.135), (-1.38, 0.14, 0.125), (-1.52, -0.06, 0.115)]:
        append_cyl(bm_xyl, vr, vr, 2.25, vx, 0.15, vz, segs=22, rot_euler=(math.pi * 0.5, 0.0, 0.0), cap_ends=False)
        hpts = [(vx + (vr + 0.014) * math.cos(s / 63.0 * 14 * math.pi), -0.95 + s / 63.0 * 2.15, vz + (vr + 0.014) * math.sin(s / 63.0 * 14 * math.pi)) for s in range(64)]
        append_displaced_tube(bm_xyl, hpts, 0.018, segs=8, cap_ends=False)

    for px, pz, pr in [(-1.64, -0.34, 0.095), (-1.40, -0.34, 0.095), (-1.52, -0.49, 0.088)]:
        append_cyl(bm_phl, pr, pr, 2.20, px, 0.15, pz, segs=18, rot_euler=(math.pi * 0.5, 0.0, 0.0), cap_ends=False)
        for k in range(6):
            ang = k * (2.0 * math.pi / 6.0)
            append_displaced_tube(bm_phl, [(px, -0.88, pz), (px + math.cos(ang) * pr, -0.88, pz + math.sin(ang) * pr)], 0.014, segs=6, cap_ends=False)

    # 6) Hero Anatomical Stoma with radiating microfibril ribs
    bm_gl, bm_gr, bm_gribs = bmesh.new(), bmesh.new(), bmesh.new()
    for side, tgt in ((-1.0, bm_gl), (1.0, bm_gr)):
        pts, rads = [], []
        for k in range(19):
            u = k / 18.0
            th = (u - 0.5) * math.pi * 0.94
            pts.append((side * (0.15 + 0.36 * math.cos(th)), 0.58 * math.sin(th), -1.16))
            rads.append(0.115 + 0.075 * math.cos(th))
        append_displaced_tube(tgt, pts, rads, segs=18, cap_ends=True)
        for ri in range(2, 17, 2):
            p = Vector(pts[ri])
            rr = rads[ri] + 0.012
            rpts = [(p.x + rr * math.cos(s / 12.0 * 2 * math.pi) * 0.92, p.y, p.z + rr * math.sin(s / 12.0 * 2 * math.pi) * 0.92) for s in range(13)]
            append_displaced_tube(bm_gribs, rpts, 0.010, segs=6, cap_ends=False)
            if ri % 4 == 0:
                append_displaced_sphere(bm_chl, (p.x, p.y - 0.06, p.z + 0.13), 0.048, subdiv=2, scale=(1.2, 0.7, 0.65))

    objs = [
        finalize_bm("leaf_cuticle", bm_cut, mat_cuticle, auto_angle=50.0),
        finalize_bm("leaf_epidermis", bm_epi, mat_epi, auto_angle=55.0),
        finalize_bm("leaf_palisade", bm_pal, mat_pal, auto_angle=45.0),
        finalize_bm("leaf_vacuoles", bm_vac, mat_vac, auto_angle=55.0),
        finalize_bm("leaf_nuclei", bm_nuc, mat_nuc, auto_angle=55.0),
        obj_spongy,
        finalize_bm("leaf_chloroplasts", bm_chl, mat_chloro, auto_angle=55.0),
        finalize_bm("leaf_bundle_sheath", bm_sheath, mat_sheath, auto_angle=55.0),
        finalize_bm("leaf_xylem", bm_xyl, mat_xylem, auto_angle=45.0),
        finalize_bm("leaf_phloem", bm_phl, mat_phloem, auto_angle=45.0),
        finalize_bm("stoma_guard_left", bm_gl, mat_guard, auto_angle=55.0),
        finalize_bm("stoma_guard_right", bm_gr, mat_guard, auto_angle=55.0),
        finalize_bm("stoma_guard_ribs", bm_gribs, mat_grib, auto_angle=50.0),
    ]
    export_cmesh(objs, OUT_CMESH, axis_mode="z_to_y", ao_samples=12, ao_dist=1.35)


if __name__ == "__main__":
    main()
