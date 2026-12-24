"""
Blender 4.0 HIGH-DETAIL (10x) builder for Environment 2: Living Subsoil Cutaway + Oak Sapling
with real 7-lobed oak leaves, cracked germinating acorn at root collar, ferns, stratified displaced earth cliff,
organic branching roots + 350+ delicate root hairs + ectomycorrhizal fungal cuffs & curving hyphae web.
Exports videos/how-plants-grow/assets/subsoil_roots.bmesh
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

from blender_utils import (
    clear_scene,
    export_bmesh,
    finalize_bm,
    make_mat,
)
from botanical_geo import (
    append_displaced_sphere,
    append_displaced_tube,
    append_fern_frond,
    append_oak_leaf,
)

OUT_BMESH = REPO_ROOT / "videos/how-plants-grow/assets/subsoil_roots.bmesh"


def build_soil_strata(mat_moss, mat_fern, mat_fallen, mat_humus, mat_clay, mat_deep, mat_pebble, mat_mineral):
    """High-resolution Perlin-displaced stratified earth cliff with overhanging mossy turf & forest undergrowth."""
    rng = random.Random(21)

    # 1) Undulating mossy surface slab spanning edge-to-edge (w=14.4)
    bm_moss = bmesh.new()
    nx, ny = 48, 12
    w, d = 14.4, 3.6
    grid_top, grid_bot = [], []
    for ix in range(nx):
        u = ix / float(nx - 1) - 0.5
        rt, rb = [], []
        for iy in range(ny):
            v = iy / float(ny - 1)
            x = u * w
            y = 0.06 + v * d
            nv = noise.noise(Vector((x * 0.45, y * 0.55, 0.8)))
            overhang = -0.10 * math.exp(-v * 6.0) * (0.5 + 0.5 * math.sin(x * 1.9))
            z_top = 0.90 + 0.10 * nv + 0.04 * math.cos(x * 1.2)
            z_bot = 0.68 + 0.08 * nv + overhang
            rt.append(bm_moss.verts.new((x, y, z_top)))
            rb.append(bm_moss.verts.new((x, y + 0.08 * (1.0 - v), z_bot)))
        grid_top.append(rt)
        grid_bot.append(rb)

    for ix in range(nx - 1):
        for iy in range(ny - 1):
            bm_moss.faces.new((grid_top[ix][iy], grid_top[ix + 1][iy], grid_top[ix + 1][iy + 1], grid_top[ix][iy + 1]))
            bm_moss.faces.new((grid_bot[ix][iy], grid_bot[ix][iy + 1], grid_bot[ix + 1][iy + 1], grid_bot[ix + 1][iy]))
        bm_moss.faces.new((grid_top[ix][0], grid_bot[ix][0], grid_bot[ix + 1][0], grid_top[ix + 1][0]))

    # Rich meadow grass blades along top edge
    for _ in range(130):
        gx = rng.uniform(-6.2, 6.2)
        gy = rng.uniform(0.14, 2.8)
        gz = 0.88 + 0.08 * noise.noise(Vector((gx * 0.45, gy * 0.55, 0.8)))
        bh = rng.uniform(0.20, 0.52)
        lean = rng.uniform(-0.18, 0.18)
        append_displaced_tube(
            bm_moss,
            [(gx, gy, gz - 0.02), (gx + lean * 0.5, gy, gz + bh * 0.56), (gx + lean, gy + 0.05, gz + bh)],
            [0.022, 0.012, 0.002],
            segs=4,
            cap_ends=False,
        )

    # Small forest ferns & fallen leaves framing the surface turf
    bm_fern = bmesh.new()
    for fx, fy in [(-2.6, 0.55), (-1.45, 0.72), (1.75, 0.65), (3.1, 0.50)]:
        for k in range(5):
            append_fern_frond(bm_fern, (fx, fy, 0.88), k * 1.25 + rng.uniform(-0.2, 0.2),
                              length=rng.uniform(0.45, 0.68), arch=0.38, pairs=8)

    bm_fallen = bmesh.new()
    for _ in range(18):
        lx = rng.uniform(-4.8, 4.8)
        ly = rng.uniform(0.18, 1.5)
        ya = rng.uniform(0, 2.0 * math.pi)
        append_oak_leaf(bm_fallen, (lx, ly, 0.94), Vector((math.cos(ya), math.sin(ya), 0.10)),
                        length=0.30, width=0.20, curl=-0.10, detail_steps=7)

    # 2) High-res Perlin-sculpted 3-layer cutaway cliff wall (Humus -> Sienna Clay -> Deep Subsoil)
    bm_humus = bmesh.new()
    bm_clay = bmesh.new()
    bm_deep = bmesh.new()
    nz = 28
    for iz in range(nz):
        z0 = 0.72 - iz * 0.115
        z1 = z0 - 0.125
        if iz < 8:
            target = bm_humus
        elif iz < 19:
            target = bm_clay
        else:
            target = bm_deep
        row0, row1 = [], []
        for ix in range(nx):
            u = ix / float(nx - 1) - 0.5
            x = u * w
            n0 = noise.noise(Vector((x * 0.85, z0 * 1.25, 1.7))) + 0.4 * noise.noise(Vector((x * 2.4, z0 * 2.8, 3.1)))
            n1 = noise.noise(Vector((x * 0.85, z1 * 1.25, 1.7))) + 0.4 * noise.noise(Vector((x * 2.4, z1 * 2.8, 3.1)))
            row0.append(target.verts.new((x, 0.36 + 0.18 * n0, z0)))
            row1.append(target.verts.new((x, 0.36 + 0.18 * n1, z1)))
        for ix in range(nx - 1):
            target.faces.new((row0[ix], row1[ix], row1[ix + 1], row0[ix + 1]))

    # 3) Organic Perlin-sculpted subterranean rocks & glowing blue-ochre mineral/water pockets
    bm_peb = bmesh.new()
    for i in range(42):
        px = rng.uniform(-5.4, 5.4)
        pz = rng.uniform(-2.15, 0.58)
        py = rng.uniform(0.16, 0.42)
        rr = rng.uniform(0.08, 0.24)
        append_displaced_sphere(bm_peb, (px, py, pz), rr, subdiv=2,
                                scale=(1.35, 0.80, 0.72), noise_amp=0.22, noise_freq=2.8, seed_off=(i * 1.7, 0.4, 2.2))

    bm_min = bmesh.new()
    for i in range(18):
        mx = rng.uniform(-3.6, 3.6)
        mz = rng.uniform(-1.65, 0.25)
        my = rng.uniform(0.10, 0.30)
        append_displaced_sphere(bm_min, (mx, my, mz), rng.uniform(0.05, 0.10), subdiv=2,
                                scale=(1.2, 0.65, 0.85), noise_amp=0.18, seed_off=(i * 2.9, 5.1, 0.3))

    return [
        finalize_bm("subsoil_moss_turf", bm_moss, mat_moss, auto_angle=55.0),
        finalize_bm("subsoil_ferns", bm_fern, mat_fern, auto_angle=55.0),
        finalize_bm("subsoil_fallen_leaves", bm_fallen, mat_fallen, auto_angle=55.0),
        finalize_bm("subsoil_humus_wall", bm_humus, mat_humus, auto_angle=60.0),
        finalize_bm("subsoil_clay_wall", bm_clay, mat_clay, auto_angle=60.0),
        finalize_bm("subsoil_deep_wall", bm_deep, mat_deep, auto_angle=60.0),
        finalize_bm("subsoil_pebbles", bm_peb, mat_pebble, auto_angle=45.0),
        finalize_bm("subsoil_minerals", bm_min, mat_mineral, auto_angle=55.0),
    ]


def build_sapling_acorn_and_roots(mat_root, mat_hairs, mat_shoot, mat_leaf, mat_acorn, mat_starch, mat_myco):
    """
    Hero Oak Sapling + Split Germinating Acorn + Deep Organic Root System
    + 350+ fine root hairs + curving ectomycorrhizal fungal cuffs & network!
    """
    rng = random.Random(303)
    bm_root = bmesh.new()
    bm_hairs = bmesh.new()
    bm_shoot = bmesh.new()
    bm_leaf = bmesh.new()
    bm_acorn = bmesh.new()
    bm_starch = bmesh.new()
    bm_myco = bmesh.new()

    # 1) Sculpted young oak stem rising cleanly below headline (z = 0.78 -> 1.72)
    stem_pts = [
        (0.0, 0.04, 0.78),
        (-0.04, 0.02, 1.04),
        (0.03, 0.00, 1.32),
        (0.04, -0.02, 1.56),
        (0.02, -0.03, 1.72),
    ]
    append_displaced_tube(bm_shoot, stem_pts, [0.068, 0.052, 0.040, 0.028, 0.016],
                          segs=14, bark_amp=0.05, cap_ends=True)

    # 6 AUTHENTIC SMOOTHLY-LOBED OAK LEAVES with raised midribs crowning the sapling!
    leaf_specs = [
        ((0.03, -0.01, 1.32), Vector((0.92, -0.22, 0.24)), 0.72, 0.44, 0.22),
        ((0.01, 0.00, 1.38),  Vector((-0.92, -0.20, 0.22)), 0.74, 0.45, 0.22),
        ((0.04, -0.02, 1.54), Vector((0.76, 0.32, 0.42)), 0.64, 0.40, 0.18),
        ((0.02, -0.01, 1.58), Vector((-0.74, 0.28, 0.44)), 0.62, 0.38, 0.18),
        ((0.02, -0.03, 1.68), Vector((0.18, -0.30, 0.70)), 0.48, 0.30, 0.16),
        ((-0.02, 0.02, 1.16), Vector((-0.82, -0.35, 0.14)), 0.50, 0.32, 0.22),
    ]
    for origin, dvec, llen, lwid, curl in leaf_specs:
        append_oak_leaf(bm_leaf, origin, dvec, length=llen, width=lwid, curl=curl, detail_steps=22, add_midrib=True)

    # 2) Cracked Germinating Acorn still tucked right at the root collar (x=-0.22, z=0.68)!
    append_displaced_sphere(bm_acorn, (-0.28, -0.05, 0.68), 0.22, subdiv=2,
                            scale=(1.32, 0.95, 0.82), noise_amp=0.06, seed_off=(1.1, 0.2, 0.4))
    # Visible split cream-gold starch cotyledon peeking out of the cracked shell!
    append_displaced_sphere(bm_starch, (-0.16, -0.10, 0.68), 0.16, subdiv=2,
                            scale=(1.12, 0.88, 0.74), noise_amp=0.04)

    # 3) Deep gnarled taproot with bark furrows (z = 0.84 -> -2.05)
    tap_pts = [
        (0.00, 0.04, 0.86),
        (-0.06, 0.02, 0.48),
        (0.05, 0.00, 0.08),
        (-0.05, -0.02, -0.38),
        (0.07, -0.02, -0.88),
        (-0.04, 0.00, -1.42),
        (0.03, 0.02, -1.88),
        (-0.01, 0.02, -2.14),
    ]
    tap_r = [0.125, 0.105, 0.088, 0.072, 0.056, 0.038, 0.020, 0.008]
    append_displaced_tube(bm_root, tap_pts, tap_r, segs=16, bark_amp=0.09, bark_freq=7.0, cap_ends=True)

    # Helper to bristle delicate translucent root hairs along a segment
    def add_root_hairs(p_a: Vector, p_b: Vector, count: int, h_len: float):
        seg = p_b - p_a
        for _ in range(count):
            u = rng.uniform(0.15, 0.95)
            base = p_a + seg * u
            hdir = Vector((rng.uniform(-1, 1), rng.uniform(-0.35, 0.35), rng.uniform(-1, 0.6))).normalized()
            mid = base + hdir * (h_len * 0.55) + Vector((0, 0, -0.02))
            tip = base + hdir * h_len
            append_displaced_tube(bm_hairs, [base, mid, tip], [0.006, 0.004, 0.0015], segs=4, cap_ends=False)

    # 4) Rich sinuous lateral roots + secondary rootlets + root hairs!
    root_tips = []
    lateral_specs = [
        (0.56, -1, 2.05, -0.32),
        (0.46,  1, 2.15, -0.38),
        (0.20, -1, 2.75, -0.62),
        (0.10,  1, 2.65, -0.58),
        (-0.22, -1, 2.45, -0.76),
        (-0.34,  1, 2.55, -0.72),
        (-0.72, -1, 2.05, -0.68),
        (-0.86,  1, 2.10, -0.64),
        (-1.26, -1, 1.45, -0.55),
        (-1.38,  1, 1.50, -0.52),
    ]
    for z0, side, reach, drop in lateral_specs:
        pts = [Vector((0.0, 0.00, z0))]
        for s in range(1, 6):
            u = s / 5.0
            px = side * reach * u
            py = rng.uniform(-0.08, 0.08)
            pz = z0 + drop * (u ** 1.15) + 0.14 * math.sin(u * 5.2 + z0 * 3.0)
            pts.append(Vector((px, py, pz)))
        rads = [0.056, 0.044, 0.032, 0.022, 0.013, 0.006]
        append_displaced_tube(bm_root, pts, rads, segs=12, bark_amp=0.08, bark_freq=9.0, cap_ends=True)
        add_root_hairs(pts[2], pts[4], count=14, h_len=0.14)
        add_root_hairs(pts[4], pts[5], count=12, h_len=0.11)
        root_tips.append(pts[-1])
        root_tips.append(pts[-2])

        # 3 curving secondary rootlets per lateral root
        for sub_i in range(3):
            st = pts[1 + sub_i].lerp(pts[2 + sub_i], rng.uniform(0.2, 0.8))
            sd = Vector((side * rng.uniform(0.35, 0.85), rng.uniform(-0.07, 0.07), rng.uniform(-0.62, -0.15)))
            s1 = st + sd * 0.38 + Vector((rng.uniform(-0.08, 0.08), 0, rng.uniform(-0.08, 0.06)))
            s2 = st + sd * 0.72 + Vector((rng.uniform(-0.08, 0.08), 0, rng.uniform(-0.08, 0.06)))
            se = st + sd
            append_displaced_tube(bm_root, [st, s1, s2, se], [0.022, 0.015, 0.009, 0.004], segs=8, cap_ends=True)
            add_root_hairs(s1, se, count=8, h_len=0.09)
            root_tips.append(se)

    # 5) Luminous Curving Ectomycorrhizal Fungal Cuffs + Organic Branching Hyphae Web!
    for tip in root_tips:
        # Glowing ectomycorrhizal mantle cuff wrapping the root tip
        append_displaced_sphere(bm_myco, tip, 0.024, subdiv=1, scale=(1.5, 1.0, 1.0), noise_amp=0.15)
        for _ in range(3):
            out_sign = 1.0 if tip.x >= 0 else -1.0
            dir_v = Vector((
                out_sign * rng.uniform(0.32, 1.28) + rng.uniform(-0.35, 0.35),
                rng.uniform(-0.06, 0.08),
                rng.uniform(-0.68, 0.22),
            ))
            # Smooth 5-point curving hypha strand (zero rigid zigzag lines!)
            h_pts = [tip]
            for s in range(1, 5):
                u = s / 4.0
                wiggle = Vector((
                    0.12 * math.sin(u * 6.0 + tip.z * 4.0) * rng.uniform(0.5, 1.2),
                    rng.uniform(-0.03, 0.03),
                    0.10 * math.cos(u * 5.0 + tip.x * 3.0),
                ))
                h_pts.append(tip + dir_v * u + wiggle)
            append_displaced_tube(bm_myco, h_pts, [0.010, 0.008, 0.006, 0.0045, 0.0025], segs=6, cap_ends=True)
            # Organic curving fork off the mid-strand
            f0 = h_pts[2]
            f_dir = Vector((rng.uniform(-0.55, 0.55), rng.uniform(-0.04, 0.04), rng.uniform(-0.48, 0.25)))
            f1 = f0 + f_dir * 0.5 + Vector((0.06, 0.0, -0.05))
            f2 = f0 + f_dir
            append_displaced_tube(bm_myco, [f0, f1, f2], [0.006, 0.004, 0.002], segs=5, cap_ends=True)

    return [
        finalize_bm("sapling_roots", bm_root, mat_root, auto_angle=48.0),
        finalize_bm("sapling_root_hairs", bm_hairs, mat_hairs, auto_angle=50.0),
        finalize_bm("sapling_stem", bm_shoot, mat_shoot, auto_angle=45.0),
        finalize_bm("sapling_leaves", bm_leaf, mat_leaf, auto_angle=55.0),
        finalize_bm("germinating_acorn_shell", bm_acorn, mat_acorn, auto_angle=45.0),
        finalize_bm("germinating_acorn_starch", bm_starch, mat_starch, auto_angle=50.0),
        finalize_bm("mycorrhizae_web", bm_myco, mat_myco, auto_angle=50.0),
    ]


def main():
    clear_scene()
    mat_moss = make_mat("MossTurf", (0.25, 0.49, 0.14), roughness=0.86, glass_fresnel=3.2)
    mat_fern = make_mat("SubsoilFern", (0.22, 0.55, 0.15), roughness=0.52, glass_fresnel=2.0)
    mat_fallen = make_mat("FallenOakLeaf", (0.64, 0.36, 0.12), roughness=0.64, glass_fresnel=2.0)
    mat_humus = make_mat("HumusSoil", (0.16, 0.10, 0.062), roughness=0.95, glass_fresnel=3.2)
    mat_clay = make_mat("ClaySubsoil", (0.29, 0.16, 0.085), roughness=0.92, glass_fresnel=3.2)
    mat_deep = make_mat("DeepLoam", (0.19, 0.13, 0.095), roughness=0.92, glass_fresnel=3.2)
    mat_pebble = make_mat("SoilPebble", (0.46, 0.42, 0.37), roughness=0.82, glass_fresnel=3.2)
    mat_mineral = make_mat("WaterMineral", (0.30, 0.68, 0.86), roughness=0.22, alpha=0.72, glass_fresnel=1.0)
    mat_root = make_mat("OakRoot", (0.62, 0.42, 0.22), roughness=0.74, glass_fresnel=2.7)
    mat_hairs = make_mat("RootHairs", (0.86, 0.78, 0.60), roughness=0.52, glass_fresnel=3.8)
    mat_shoot = make_mat("YoungShoot", (0.34, 0.56, 0.18), roughness=0.52, glass_fresnel=2.0)
    mat_leaf = make_mat("OakSaplingLeaf", (0.34, 0.64, 0.16), roughness=0.44, glass_fresnel=2.0)
    mat_acorn = make_mat("AcornShellSub", (0.52, 0.28, 0.10), roughness=0.34, glass_fresnel=2.7)
    mat_starch = make_mat("AcornStarch", (0.94, 0.86, 0.62), roughness=0.55, glass_fresnel=3.8)
    mat_myco = make_mat(
        "Mycorrhizae",
        (0.98, 0.90, 0.62),
        roughness=0.32,
        emissive=(0.98, 0.82, 0.34),
        emissive_strength=0.68,
        glass_fresnel=3.8,
    )

    objs = []
    objs.extend(build_soil_strata(mat_moss, mat_fern, mat_fallen, mat_humus, mat_clay, mat_deep, mat_pebble, mat_mineral))
    objs.extend(build_sapling_acorn_and_roots(mat_root, mat_hairs, mat_shoot, mat_leaf, mat_acorn, mat_starch, mat_myco))

    export_bmesh(objs, OUT_BMESH, axis_mode="z_to_y")
    print(f"Exported {len(objs)} HIGH-DETAIL parts -> {OUT_BMESH}")


if __name__ == "__main__":
    main()
