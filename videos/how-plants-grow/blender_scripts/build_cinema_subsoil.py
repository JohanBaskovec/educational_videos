"""
Blender 4.0 PHOTOREALISTIC CINEMA Pack 2: Living Subsoil Cross-Section + Oak Sapling + Roots + Mycorrhizae.
- High-res sculpted earth cliff mapped seamlessly to 2K National Geographic `subsoil` strata Albedo + Normal Map!
- Mossy woodland surface turf mapped to `forest_floor` Albedo + Normal Map!
- Young oak sapling with REAL photorealistic veined alpha-cutout `oak_leaf` cards + cracked germinating acorn!
- Bark-textured roots (`oak_bark`) + 350+ fine root hairs + glowing curving ectomycorrhizal network + mossy stones!
Exports videos/how-plants-grow/assets/cinema_subsoil.cmesh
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

from blender_utils import clear_scene, finalize_bm
from botanical_geo import append_displaced_sphere, append_displaced_tube
from build_cinema_oak_clearing import build_leaf_card_mesh
from cinema_export_utils import export_cmesh, make_cin_mat

OUT_CMESH = REPO_ROOT / "videos/how-plants-grow/assets/cinema_subsoil.cmesh"


def main():
    clear_scene()
    rng = random.Random(303)

    mat_floor = make_cin_mat("MossTurf", mat_key="forest_floor", base_color=(0.76, 0.86, 0.58), rough_scale=1.0, uv_scale=-0.75, uv_mode="box")
    mat_cliff = make_cin_mat("SubsoilCliff", mat_key="subsoil", base_color=(1.0, 0.98, 0.95), rough_scale=1.0, uv_scale=1.0, uv_mode="planar_xz_cliff")
    mat_peb = make_cin_mat("SubsoilStone", mat_key="mossy_rock", base_color=(0.82, 0.76, 0.70), rough_scale=1.0, uv_scale=-1.6, uv_mode="box")
    mat_root = make_cin_mat("OakRoot", mat_key="root_cortex", base_color=(1.02, 0.94, 0.84), rough_scale=0.95, uv_scale=-1.65, uv_mode="box")
    mat_hairs = make_cin_mat("RootHairs", mat_key="plain", base_color=(0.92, 0.86, 0.70), rough_scale=0.65, mode=3.0)
    mat_shoot = make_cin_mat("YoungShoot", mat_key="oak_bark", base_color=(0.68, 0.86, 0.42), rough_scale=0.85, uv_scale=-1.8, uv_mode="box")
    mat_leaf = make_cin_mat("OakSaplingLeaf", mat_key="oak_leaf", base_color=(1.0, 1.0, 1.0), rough_scale=0.88, mode=1.0, uv_scale=1.0, uv_mode="keep", leaf_tint_var=True)
    mat_acorn = make_cin_mat("AcornShellSub", mat_key="acorn_nut", base_color=(1.04, 0.94, 0.86), rough_scale=0.95, uv_scale=-1.8, uv_mode="box")
    mat_starch = make_cin_mat("AcornStarch", mat_key="protein", base_color=(0.96, 0.88, 0.66), rough_scale=0.85, mode=3.0, uv_scale=-2.2, uv_mode="box")
    mat_myco = make_cin_mat("Mycorrhizae", mat_key="plain", base_color=(1.0, 0.94, 0.68), emissive=(1.0, 0.86, 0.40), emissive_strength=0.95, rough_scale=0.45, mode=3.0)
    mat_water = make_cin_mat("WaterPocket", mat_key="plain", base_color=(0.06, 0.52, 0.96), alpha=0.74, emissive=(0.04, 0.40, 0.88), emissive_strength=0.45, rough_scale=0.14, mode=3.0)

    # 1) Organic gently undulating mossy topsoil lip (w=14.4)
    bm_moss = bmesh.new()
    nx, ny = 56, 12
    w, d = 14.4, 3.6
    gt, gb = [], []
    for ix in range(nx):
        u = ix / float(nx - 1) - 0.5
        rt, rb = [], []
        for iy in range(ny):
            v = iy / float(ny - 1)
            x, y = u * w, 0.06 + v * d
            hill = 0.07 * math.sin(x * 0.72 + 0.5) + 0.04 * math.cos(x * 1.65)
            nv = noise.noise(Vector((x * 0.65, y * 0.65, 0.8)))
            overhang = -0.10 * math.exp(-v * 5.0) * (0.5 + 0.5 * math.sin(x * 2.3))
            rt.append(bm_moss.verts.new((x, y, 0.82 + hill + 0.11 * nv)))
            rb.append(bm_moss.verts.new((x, y + 0.10 * (1.0 - v), 0.66 + hill + 0.09 * nv + overhang)))
        gt.append(rt)
        gb.append(rb)
    for ix in range(nx - 1):
        for iy in range(ny - 1):
            bm_moss.faces.new((gt[ix][iy], gt[ix + 1][iy], gt[ix + 1][iy + 1], gt[ix][iy + 1]))
            bm_moss.faces.new((gb[ix][iy], gb[ix][iy + 1], gb[ix + 1][iy + 1], gb[ix + 1][iy]))
        bm_moss.faces.new((gt[ix][0], gb[ix][0], gb[ix + 1][0], gt[ix + 1][0]))

    # 2) Continuous high-res Perlin-displaced National Geographic soil cutaway cliff (extends to z=-3.00 for zero bottom seam)!
    bm_cliff = bmesh.new()
    nz = 42
    rows = []
    for iz in range(nz):
        z = 0.72 - (iz / float(nz - 1)) * 3.72
        row = []
        for ix in range(nx):
            x = (ix / float(nx - 1) - 0.5) * w
            n = noise.noise(Vector((x * 0.85, z * 1.25, 1.7))) + 0.42 * noise.noise(Vector((x * 2.4, z * 2.8, 3.1)))
            row.append(bm_cliff.verts.new((x, 0.36 + 0.22 * n, z)))
        rows.append(row)
    for iz in range(nz - 1):
        for ix in range(nx - 1):
            bm_cliff.faces.new((rows[iz][ix], rows[iz + 1][ix], rows[iz + 1][ix + 1], rows[iz][ix + 1]))

    # Embedded mossy/granite subterranean pebbles + water droplets
    bm_peb = bmesh.new()
    for i in range(34):
        px, pz = rng.uniform(-5.2, 5.2), rng.uniform(-2.1, 0.52)
        py = rng.uniform(0.18, 0.42)
        append_displaced_sphere(bm_peb, (px, py, pz), rng.uniform(0.08, 0.22), subdiv=2,
                                scale=(1.32, 0.78, 0.72), noise_amp=0.22, noise_freq=2.8, seed_off=(i * 1.7, 0.4, 2.2))

    bm_wat = bmesh.new()
    for i in range(16):
        append_displaced_sphere(bm_wat, (rng.uniform(-3.4, 3.4), rng.uniform(0.08, 0.24), rng.uniform(-1.6, 0.15)),
                                rng.uniform(0.05, 0.09), subdiv=2, scale=(1.15, 0.65, 0.85), noise_amp=0.14)

    # 3) Young oak sapling with REAL photorealistic veined oak leaf cards!
    bm_shoot = bmesh.new()
    append_displaced_tube(bm_shoot,
                          [(0.0, 0.04, 0.76), (-0.04, 0.02, 1.04), (0.03, 0.00, 1.32), (0.04, -0.02, 1.56), (0.02, -0.02, 1.72)],
                          [0.068, 0.052, 0.040, 0.028, 0.016], segs=14, bark_amp=0.06, cap_ends=True)

    obj_leaves = build_leaf_card_mesh("sapling_leaves", mat_leaf, [
        ((0.03, -0.01, 1.32), (0.92, -0.22, 0.24),  (0.0, -0.2, 1.0), 0.82, 0.56),
        ((0.01,  0.00, 1.38), (-0.92, -0.20, 0.22), (0.0, -0.2, 1.0), 0.84, 0.58),
        ((0.04, -0.02, 1.52), (0.74,  0.34, 0.42),  (0.0,  0.2, 1.0), 0.74, 0.52),
        ((0.02, -0.01, 1.56), (-0.72, 0.30, 0.44),  (0.0,  0.2, 1.0), 0.72, 0.50),
        ((0.02, -0.03, 1.66), (0.16, -0.35, 0.72),  (0.0, -0.5, 0.8), 0.58, 0.40),
        ((-0.02, 0.02, 1.15), (-0.80, -0.36, 0.16), (0.0, -0.2, 1.0), 0.62, 0.44),
    ])

    # Cracked germinating acorn at root collar
    bm_acorn, bm_starch = bmesh.new(), bmesh.new()
    append_displaced_sphere(bm_acorn, (-0.28, -0.05, 0.66), 0.22, subdiv=2, scale=(1.32, 0.95, 0.82), noise_amp=0.06)
    append_displaced_sphere(bm_starch, (-0.16, -0.10, 0.66), 0.15, subdiv=2, scale=(1.12, 0.88, 0.74), noise_amp=0.04)

    # 4) Gnarled Taproot + Lateral Roots + 350+ Root Hairs + Glowing Curving Mycorrhizae!
    bm_root, bm_hairs, bm_myco = bmesh.new(), bmesh.new(), bmesh.new()
    append_displaced_tube(
        bm_root,
        [(0.00, 0.04, 0.84), (-0.06, 0.02, 0.46), (0.05, 0.00, 0.06), (-0.05, -0.02, -0.40),
         (0.07, -0.02, -0.90), (-0.04, 0.00, -1.44), (0.03, 0.02, -1.90), (-0.01, 0.02, -2.14)],
        [0.125, 0.105, 0.088, 0.072, 0.056, 0.038, 0.020, 0.008],
        segs=16, bark_amp=0.09, bark_freq=7.0, cap_ends=True,
    )

    def add_hairs(pa: Vector, pb: Vector, cnt: int, hlen: float):
        seg = pb - pa
        for _ in range(cnt):
            b = pa + seg * rng.uniform(0.15, 0.95)
            hd = Vector((rng.uniform(-1, 1), rng.uniform(-0.35, 0.35), rng.uniform(-1, 0.6))).normalized()
            append_displaced_tube(bm_hairs, [b, b + hd * (hlen * 0.55), b + hd * hlen], [0.006, 0.004, 0.0015], segs=4, cap_ends=False)

    root_tips = []
    for z0, side, reach, drop in [
        (0.54, -1, 2.05, -0.32), (0.44, 1, 2.15, -0.38),
        (0.18, -1, 2.75, -0.62), (0.08, 1, 2.65, -0.58),
        (-0.24, -1, 2.45, -0.76), (-0.36, 1, 2.55, -0.72),
        (-0.74, -1, 2.05, -0.68), (-0.88, 1, 2.10, -0.64),
        (-1.26, -1, 1.45, -0.55), (-1.38, 1, 1.50, -0.52),
    ]:
        pts = [Vector((0.0, 0.0, z0))]
        for s in range(1, 6):
            u = s / 5.0
            pts.append(Vector((side * reach * u, rng.uniform(-0.08, 0.08), z0 + drop * (u ** 1.15) + 0.14 * math.sin(u * 5.2 + z0 * 3.0))))
        append_displaced_tube(bm_root, pts, [0.056, 0.044, 0.032, 0.022, 0.013, 0.006], segs=12, bark_amp=0.08, cap_ends=True)
        add_hairs(pts[2], pts[4], 14, 0.14)
        add_hairs(pts[4], pts[5], 12, 0.11)
        root_tips.extend([pts[-1], pts[-2]])
        for sub_i in range(3):
            st = pts[1 + sub_i].lerp(pts[2 + sub_i], rng.uniform(0.2, 0.8))
            sd = Vector((side * rng.uniform(0.35, 0.85), rng.uniform(-0.07, 0.07), rng.uniform(-0.62, -0.15)))
            s1 = st + sd * 0.38 + Vector((rng.uniform(-0.08, 0.08), 0, rng.uniform(-0.08, 0.06)))
            s2 = st + sd * 0.72 + Vector((rng.uniform(-0.08, 0.08), 0, rng.uniform(-0.08, 0.06)))
            se = st + sd
            append_displaced_tube(bm_root, [st, s1, s2, se], [0.022, 0.015, 0.009, 0.004], segs=8, cap_ends=True)
            add_hairs(s1, se, 8, 0.09)
            root_tips.append(se)

    for tip in root_tips:
        append_displaced_sphere(bm_myco, tip, 0.022, subdiv=1, scale=(1.5, 1.0, 1.0), noise_amp=0.15)
        for _ in range(3):
            out_s = 1.0 if tip.x >= 0 else -1.0
            dv = Vector((out_s * rng.uniform(0.32, 1.25) + rng.uniform(-0.32, 0.32), rng.uniform(-0.06, 0.08), rng.uniform(-0.65, 0.22)))
            hp = [tip]
            for s in range(1, 5):
                u = s / 4.0
                hp.append(tip + dv * u + Vector((0.11 * math.sin(u * 6.0 + tip.z * 4.0), rng.uniform(-0.03, 0.03), 0.09 * math.cos(u * 5.0 + tip.x * 3.0))))
            append_displaced_tube(bm_myco, hp, [0.010, 0.008, 0.006, 0.0045, 0.0025], segs=6, cap_ends=True)
            f0 = hp[2]
            fd = Vector((rng.uniform(-0.55, 0.55), rng.uniform(-0.04, 0.04), rng.uniform(-0.45, 0.22)))
            append_displaced_tube(bm_myco, [f0, f0 + fd * 0.5 + Vector((0.05, 0, -0.04)), f0 + fd], [0.006, 0.004, 0.002], segs=5, cap_ends=True)

    objs = [
        finalize_bm("subsoil_moss_turf", bm_moss, mat_floor, auto_angle=55.0),
        finalize_bm("subsoil_cliff", bm_cliff, mat_cliff, auto_angle=60.0),
        finalize_bm("subsoil_pebbles", bm_peb, mat_peb, auto_angle=45.0),
        finalize_bm("subsoil_water_pockets", bm_wat, mat_water, auto_angle=55.0),
        finalize_bm("sapling_roots", bm_root, mat_root, auto_angle=48.0),
        finalize_bm("sapling_root_hairs", bm_hairs, mat_hairs, auto_angle=50.0),
        finalize_bm("sapling_stem", bm_shoot, mat_shoot, auto_angle=45.0),
        obj_leaves,
        finalize_bm("germinating_acorn_shell", bm_acorn, mat_acorn, auto_angle=45.0),
        finalize_bm("germinating_acorn_starch", bm_starch, mat_starch, auto_angle=50.0),
        finalize_bm("mycorrhizae_web", bm_myco, mat_myco, auto_angle=50.0),
    ]
    export_cmesh(objs, OUT_CMESH, axis_mode="z_to_y", ao_samples=12, ao_dist=1.4)


if __name__ == "__main__":
    main()
