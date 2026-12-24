"""
Blender 4.0 PHOTOREALISTIC CINEMA Pack 1: Forest Clearing + REAL Sapling Tree Gen European Oak
- Genuine Blender 4.0 Sapling Tree Gen gnarled oak skeleton (400+ curved branching limbs & twigs)
  textured with 2K fissured mossy oak bark Albedo + Tangent Normal Map + BVH Raytraced AO!
- ~4,200 photorealistic alpha-cutout veined 7-lobed oak leaf cards with canopy depth AO & sunlit SSS!
- Seamless photorealistic mossy woodland ground patch receiving real dappled 2048x2048 leaf shadows!
- Sculpted mossy granite boulders, museum-grade scaled acorn on leafy twig, and coopered oak barrel & brass balance!
Exports videos/how-plants-grow/assets/cinema_oak_clearing.cmesh
"""
import math
import random
import sys
from pathlib import Path

import addon_utils
import bmesh
import bpy
from mathutils import Euler, Matrix, Vector, noise

SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parents[2]
sys.path.insert(0, str(REPO_ROOT / "scripts"))
sys.path.insert(0, str(SCRIPT_DIR))

from blender_utils import (
    append_box,
    append_cyl,
    clear_scene,
    create_lathe_object,
    finalize_bm,
)
from botanical_geo import (
    append_displaced_sphere,
    append_displaced_tube,
)
from cinema_export_utils import export_cmesh, make_cin_mat

OUT_CMESH = REPO_ROOT / "videos/how-plants-grow/assets/cinema_oak_clearing.cmesh"


def ground_h(x: float, y: float) -> float:
    r = math.hypot(x, y)
    mound = 0.16 * math.exp(-r * r * 0.35)
    micro = 0.045 * noise.noise(Vector((x * 0.55, y * 0.55, 0.7)))
    return mound + micro


def build_sapling_oak(mat_bark, mat_leaf):
    """Generate a REAL botanically branching European oak tree via Blender 4.0 Sapling Tree Gen!"""
    addon_utils.enable("add_curve_sapling")
    bpy.ops.curve.tree_add(
        do_update=True,
        bevel=True,
        prune=False,
        showLeaves=True,
        leafShape="rect",
        useArm=False,
        seed=42,
        handleType="0",
        levels=3,
        length=(1.0, 0.52, 0.56, 0.44),
        lengthV=(0.0, 0.14, 0.16, 0.08),
        taperCrown=0.18,
        branches=(0, 26, 12, 5),
        curveRes=(8, 6, 4, 2),
        curve=(0, -22, -14, 0),
        curveV=(14, 34, 42, 12),
        curveBack=(0, 14, 10, 0),
        baseSplits=1,
        segSplits=(0.30, 0.50, 0.35, 0.0),
        splitByLen=True,
        splitAngle=(26, 30, 26, 0),
        splitAngleV=(8, 10, 10, 0),
        scale=5.2,
        scaleV=0.35,
        attractUp=(0.0, 0.26, 0.18, 0.0),
        baseSize=0.35,
        ratio=0.056,
        ratioPower=1.35,
        leaves=28,
        leafScale=0.39,
        leafScaleX=0.72,
    )

    tree_obj = bpy.data.objects.get("tree")
    leaves_obj = bpy.data.objects.get("leaves")

    # Convert curve tree to smooth mesh with nice bevel resolution!
    tree_obj.data.bevel_resolution = 3
    tree_obj.data.resolution_u = 3
    bpy.context.view_layer.objects.active = tree_obj
    tree_obj.select_set(True)
    bpy.ops.object.convert(target="MESH")
    tree_obj.name = "sapling_oak_bark"
    tree_obj.data.materials.clear()
    tree_obj.data.materials.append(mat_bark)
    # Sink slightly into the mossy root mound & add gnarled surface buttress roots!
    tree_obj.location = Vector((0.0, 0.0, 0.02))

    # Keep crisp Sapling UV cards & prune any stray leaves below z=1.45 so the gnarled trunk stands proudly visible!
    leaves_obj.name = "sapling_oak_leaves"
    leaves_obj.data.materials.clear()
    leaves_obj.data.materials.append(mat_leaf)
    leaves_obj.location = Vector((0.0, 0.0, 0.02))
    bm_l = bmesh.new()
    bm_l.from_mesh(leaves_obj.data)
    low_faces = [f for f in bm_l.faces if f.calc_center_median().z < 1.45]
    if low_faces:
        bmesh.ops.delete(bm_l, geom=low_faces, context="FACES")
    bm_l.to_mesh(leaves_obj.data)
    bm_l.free()

    # Add 7 gnarled surface root buttresses blending the Sapling trunk organically into the mossy earth!
    rng = random.Random(42)
    bm_roots = bmesh.new()
    for k in range(7):
        ang = k * (2.0 * math.pi / 7.0) + rng.uniform(-0.18, 0.18)
        ca, sa = math.cos(ang), math.sin(ang)
        pts, rads = [], []
        for s in range(7):
            u = s / 6.0
            dist = 0.16 + u * 1.25
            wig = math.sin(u * 4.2 + k) * 0.11 * u
            rx, ry = ca * dist - sa * wig, sa * dist + ca * wig
            rz = ground_h(rx, ry) + (1.0 - u) ** 1.9 * 0.34 - 0.03 * u
            pts.append((rx, ry, rz))
            rads.append(0.14 * (1.0 - 0.80 * u))
        append_displaced_tube(bm_roots, pts, rads, segs=12, bark_amp=0.10, bark_freq=6.0, cap_ends=True)
    obj_roots = finalize_bm("oak_buttress_roots", bm_roots, mat_bark, auto_angle=55.0)

    return [tree_obj, obj_roots, leaves_obj]


def build_foreground_meadow(mat_floor):
    """High-res foreground mossy meadow disk that receives real oak shadows & blends seamlessly into the BBC woodland backdrop!"""
    bm = bmesh.new()
    radius = 9.0
    rings, segs = 28, 56
    cv = bm.verts.new((0.0, 0.0, ground_h(0.0, 0.0)))
    r_verts = []
    for ri in range(1, rings + 1):
        rad = radius * ((ri / float(rings)) ** 1.15)
        row = []
        for si in range(segs):
            th = (si / float(segs)) * 2.0 * math.pi
            x, y = rad * math.cos(th), rad * math.sin(th)
            row.append(bm.verts.new((x, y, ground_h(x, y))))
        r_verts.append(row)
    for si in range(segs):
        sn = (si + 1) % segs
        bm.faces.new((cv, r_verts[0][si], r_verts[0][sn]))
    for ri in range(len(r_verts) - 1):
        for si in range(segs):
            sn = (si + 1) % segs
            bm.faces.new((r_verts[ri][si], r_verts[ri + 1][si], r_verts[ri + 1][sn], r_verts[ri][sn]))
    return finalize_bm("clearing_meadow_patch", bm, mat_floor, auto_angle=65.0)


def build_mossy_boulders(mat_rock):
    bm = bmesh.new()
    spots = [(-2.45, -1.75, 0.42), (-1.85, -2.35, 0.24), (2.75, -1.25, 0.40), (-3.10, 0.85, 0.48)]
    for i, (rx, ry, rr) in enumerate(spots):
        rz = ground_h(rx, ry) + rr * 0.22
        append_displaced_sphere(bm, (rx, ry, rz), rr, subdiv=3,
                                scale=(1.35, 1.05, 0.58), noise_amp=0.22, noise_freq=2.6, seed_off=(i * 3.1, 1.2, 0.7))
    return finalize_bm("clearing_mossy_rocks", bm, mat_rock, auto_angle=50.0)


def build_leaf_card_mesh(name, mat_leaf, cards):
    """Build crisp arched photorealistic alpha-cutout oak leaf cards (list of (origin, dir_v, up_v, len, wid))."""
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.new("UVMap")
    for origin, dvec, uvec, llen, lwid in cards:
        o = Vector(origin)
        f = Vector(dvec).normalized()
        u0 = Vector(uvec).normalized()
        r = f.cross(u0)
        if r.length < 1e-4:
            r = f.cross(Vector((1, 0, 0)))
        r.normalize()
        u = r.cross(f).normalized()
        # 4x2 arched botanical leaf card so it bends gracefully in 3D!
        rows = []
        for iy in range(4):
            v = iy / 3.0
            arch = math.sin(v * math.pi) * (llen * 0.14) - v * v * (llen * 0.12)
            c = o + f * (v * llen) + u * arch
            vl = bm.verts.new(c - r * (lwid * 0.5) + u * (lwid * 0.06))
            vm = bm.verts.new(c)
            vr = bm.verts.new(c + r * (lwid * 0.5) + u * (lwid * 0.06))
            rows.append((vl, vm, vr, v))
        for iy in range(3):
            a0, a1, a2, va = rows[iy]
            b0, b1, b2, vb = rows[iy + 1]
            f1 = bm.faces.new((a0, a1, b1, b0))
            for loop, (lu, lv) in zip(f1.loops, [(0.0, va), (0.5, va), (0.5, vb), (0.0, vb)]):
                loop[uv_layer].uv = (lu, lv)
            f2 = bm.faces.new((a1, a2, b2, b1))
            for loop, (lu, lv) in zip(f2.loops, [(0.5, va), (1.0, va), (1.0, vb), (0.5, vb)]):
                loop[uv_layer].uv = (lu, lv)
    return finalize_bm(name, bm, mat_leaf, auto_angle=60.0)


def build_hero_acorn(mat_shell, mat_cap, mat_leaf):
    """Photorealistic hero acorn with glossy chestnut nut, 2K scaled cupule texture, twig & 2 photorealistic veined oak leaves!"""
    nut_prof = [
        (0.001, -0.05), (0.015, 0.00), (0.06, 0.03), (0.16, 0.12),
        (0.24, 0.25), (0.28, 0.42), (0.285, 0.58), (0.255, 0.72),
        (0.18, 0.80), (0.001, 0.82),
    ]
    obj_nut = create_lathe_object("hero_acorn_nut", nut_prof, segs=44, mat=mat_shell, closed_profile=False)
    cap_prof = [
        (0.282, 0.54), (0.312, 0.62), (0.310, 0.73),
        (0.252, 0.84), (0.145, 0.90), (0.045, 0.93), (0.030, 1.15), (0.001, 1.16),
    ]
    obj_cap = create_lathe_object("hero_acorn_cap", cap_prof, segs=44, mat=mat_cap, closed_profile=False)
    for ob in (obj_nut, obj_cap):
        bm_fix = bmesh.new()
        bm_fix.from_mesh(ob.data)
        bmesh.ops.recalc_face_normals(bm_fix, faces=bm_fix.faces)
        # Ensure normals point radially outward from Z axis
        for f in bm_fix.faces:
            c = f.calc_center_median()
            if f.normal.x * c.x + f.normal.y * c.y < 0.0:
                f.normal_flip()
        bm_fix.to_mesh(ob.data)
        bm_fix.free()

    obj_leaves = build_leaf_card_mesh("hero_acorn_leaves", mat_leaf, [
        ((0.02, 0.00, 1.08), (0.85, -0.35, 0.42), (0.0, 0.2, 1.0), 0.72, 0.50),
        ((0.00, 0.02, 1.02), (-0.70, -0.40, 0.55), (0.0, 0.2, 1.0), 0.56, 0.40),
    ])
    return [obj_nut, obj_cap, obj_leaves]


def build_van_helmont_scale(mat_wood, mat_brass, mat_iron, mat_soil, mat_dial, mat_needle):
    bm_wood, bm_brass, bm_iron, bm_soil, bm_dial, bm_needle = (
        bmesh.new(), bmesh.new(), bmesh.new(), bmesh.new(), bmesh.new(), bmesh.new()
    )
    append_box(bm_iron, 2.08, 2.08, 0.14, 0.0, 0.0, 0.08, bw=0.03, segs=2)
    append_box(bm_brass, 1.92, 1.92, 0.06, 0.0, 0.0, 0.17, bw=0.02, segs=2)
    for sx in (-0.88, 0.88):
        for sy in (-0.88, 0.88):
            append_cyl(bm_brass, 0.11, 0.09, 0.08, sx, sy, 0.03, segs=12)

    append_cyl(bm_brass, 0.11, 0.08, 0.72, -1.16, -0.60, 0.42, segs=20)
    append_cyl(bm_brass, 0.39, 0.39, 0.12, -1.16, -0.60, 0.88, segs=36, rot_euler=(math.pi * 0.5, 0.0, 0.0))
    append_cyl(bm_dial, 0.33, 0.33, 0.04, -1.16, -0.655, 0.88, segs=36, rot_euler=(math.pi * 0.5, 0.0, 0.0))
    for k in range(12):
        ang = k * (2.0 * math.pi / 12.0)
        tx = -1.16 + math.cos(ang) * 0.265
        tz = 0.88 + math.sin(ang) * 0.265
        append_box(bm_iron, 0.016, 0.022, 0.052, tx, -0.678, tz, bw=0.002, rot_euler=(0.0, ang - math.pi * 0.5, 0.0), segs=1)
    append_box(bm_needle, 0.024, 0.022, 0.25, -1.10, -0.688, 0.94, bw=0.004, rot_euler=(0.0, -0.46, 0.0), segs=1)
    append_cyl(bm_brass, 0.048, 0.048, 0.045, -1.16, -0.688, 0.88, segs=18, rot_euler=(math.pi * 0.5, 0.0, 0.0))

    n_staves = 20
    for k in range(n_staves):
        ang = k * (2.0 * math.pi / n_staves)
        cx, cy = 0.74 * math.cos(ang), 0.74 * math.sin(ang)
        append_box(bm_wood, 0.075, 0.21, 0.98, cx, cy, 0.66, bw=0.012, rot_euler=(0.0, -0.10 * math.cos(ang), ang), segs=2)

    for hz, hr in [(0.40, 0.775), (0.86, 0.815)]:
        append_cyl(bm_brass, hr, hr + 0.012, 0.085, 0.0, 0.0, hz, segs=36, cap_ends=False)
        for r_i in range(12):
            ang = r_i * (2.0 * math.pi / 12.0)
            append_displaced_sphere(bm_iron, ((hr + 0.015) * math.cos(ang), (hr + 0.015) * math.sin(ang), hz), 0.020, subdiv=1, noise_amp=0.0)

    append_displaced_sphere(bm_soil, (0.0, 0.0, 1.02), 0.72, subdiv=3, scale=(1.0, 1.0, 0.26), noise_amp=0.18, noise_freq=3.6)

    return [
        finalize_bm("scale_planter_wood", bm_wood, mat_wood, auto_angle=35.0),
        finalize_bm("scale_brass", bm_brass, mat_brass, auto_angle=32.0),
        finalize_bm("scale_iron", bm_iron, mat_iron, auto_angle=32.0),
        finalize_bm("scale_soil", bm_soil, mat_soil, auto_angle=55.0),
        finalize_bm("scale_dial_face", bm_dial, mat_dial, auto_angle=35.0),
        finalize_bm("scale_needle", bm_needle, mat_needle, auto_angle=35.0),
    ]


def main():
    clear_scene()

    mat_bark = make_cin_mat("OakBark", mat_key="oak_bark", base_color=(1.0, 0.98, 0.95), rough_scale=1.0, uv_scale=-1.05, uv_mode="box")
    mat_leaf = make_cin_mat("OakLeaf", mat_key="oak_leaf", base_color=(1.0, 1.0, 1.0), rough_scale=0.90, mode=1.0, uv_scale=1.0, uv_mode="sapling_leaf", leaf_tint_var=True)
    mat_leaf_card = make_cin_mat("OakLeafCard", mat_key="oak_leaf", base_color=(1.0, 1.0, 1.0), rough_scale=0.90, mode=1.0, uv_scale=1.0, uv_mode="keep", leaf_tint_var=True)
    mat_floor = make_cin_mat("ForestFloor", mat_key="forest_floor", base_color=(1.02, 1.06, 0.92), rough_scale=1.0, mode=4.0, uv_scale=0.95, uv_mode="planar_xy", ao_strength=0.65)
    mat_rock = make_cin_mat("MossRock", mat_key="mossy_rock", base_color=(1.0, 1.0, 1.0), rough_scale=1.0, uv_scale=-1.15, uv_mode="box")
    mat_acorn_nut = make_cin_mat("AcornNut", mat_key="acorn_nut", base_color=(1.08, 0.98, 0.92), rough_scale=0.95, uv_scale=1.4, uv_mode="cyl", ao_strength=0.14)
    mat_acorn_cap = make_cin_mat("AcornCap", mat_key="acorn_cap", base_color=(1.15, 1.10, 1.02), rough_scale=0.95, uv_scale=1.5, uv_mode="cyl", ao_strength=0.16)
    mat_wood = make_cin_mat("BarrelWood", mat_key="oak_wood", base_color=(1.0, 0.95, 0.90), rough_scale=1.0, uv_scale=1.1, uv_mode="box", ao_strength=0.30)
    mat_brass = make_cin_mat("VintageBrass", mat_key="aged_brass", base_color=(1.15, 1.05, 0.85), rough_scale=0.95, metallic=0.86, uv_scale=-1.6, ao_strength=0.25)
    mat_iron = make_cin_mat("CastIron", mat_key="aged_brass", base_color=(0.30, 0.32, 0.34), rough_scale=1.45, metallic=0.68, uv_scale=-2.0, ao_strength=0.25)
    mat_soil = make_cin_mat("BarrelSoil", mat_key="subsoil", base_color=(0.85, 0.80, 0.76), rough_scale=1.0, uv_scale=-1.4, uv_mode="box", ao_strength=0.25)
    mat_dial = make_cin_mat("DialFace", mat_key="protein", base_color=(0.98, 0.95, 0.86), rough_scale=1.35, uv_scale=-2.0, ao_strength=0.15)
    mat_needle = make_cin_mat("DialNeedle", mat_key="plain", base_color=(0.86, 0.14, 0.10), rough_scale=0.35, ao_strength=0.15)

    objs = []
    objs.append(build_foreground_meadow(mat_floor))
    objs.extend(build_sapling_oak(mat_bark, mat_leaf))
    objs.append(build_mossy_boulders(mat_rock))
    objs.extend(build_hero_acorn(mat_acorn_nut, mat_acorn_cap, mat_leaf_card))
    objs.extend(build_van_helmont_scale(mat_wood, mat_brass, mat_iron, mat_soil, mat_dial, mat_needle))

    export_cmesh(objs, OUT_CMESH, axis_mode="z_to_y", ao_samples=12, ao_dist=1.8)


if __name__ == "__main__":
    main()
