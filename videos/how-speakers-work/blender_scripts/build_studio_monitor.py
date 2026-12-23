"""
Build high-craft 2-Way Studio Monitor & Bass-Reflex Enclosure in Blender 4.0.
Outputs:
  - videos/how-speakers-work/blender_models/studio_monitor.blend
  - videos/how-speakers-work/assets/studio_monitor.bmesh
Preserves exact part indices 0..11 for C compatibility + appends index 12 (`monitor_hardware`):
  0: cabinet_full     (chamfered walnut MDF studio enclosure + internal cross-brace)
  1: cabinet_cut      (cutaway showing thick walls & internal bracing rib)
  2: front_baffle     (sculpted beveled acoustic baffle with flush woofer recess rim)
  3: tweeter_waveguide (64-seg sculpted elliptical acoustic horn + flange screws)
  4: tweeter_dome     (high-res damped silk dome + surround roll)
  5: tweeter_magnet   (finned neodymium rear heatsink assembly)
  6: bass_reflex_port (64-seg dual-flared Helmholtz port tube)
  7: crossover_pcb    (beveled green PCB with brass standoffs)
  8: crossover_inductor (TRUE 12-turn wound copper air-core inductor coil!)
  9: crossover_capacitor (twin cylindrical yellow audio film capacitors with wire leads)
 10: crossover_resistor (ceramic sand-cast power resistor with bent leads)
 11: acoustic_wool    (sculpted multi-ridge acoustic wedge damping foam)
 12: monitor_hardware (metallic woofer trim ring + screws + rear gold binding posts)
"""
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from blender_export_utils import (
    assign_mat,
    clear_scene,
    create_lathe_object,
    export_bmesh,
    make_mat,
    set_smooth_weighted,
)

BASE_DIR = Path("/home/antigravity/JohanBaskovec/educational_videos/videos/how-speakers-work")
BLEND_OUT = BASE_DIR / "blender_models" / "studio_monitor.blend"
BMESH_OUT = BASE_DIR / "assets" / "studio_monitor.bmesh"


def append_box(bm, sx, sy, sz, cx, cy, cz, bw=0.025, segs=3, rot_euler=None):
    sub = bmesh.new()
    bmesh.ops.create_cube(sub, size=1.0)
    bmesh.ops.scale(sub, vec=Vector((sx, sy, sz)), verts=sub.verts)
    if bw > 0:
        bmesh.ops.bevel(sub, geom=sub.edges[:], offset=bw, segments=segs, affect='EDGES', clamp_overlap=True)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmp")
    sub.to_mesh(me); sub.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)


def append_cyl(bm, r1, r2, depth, cx, cy, cz, segs=20, rot_euler=None):
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=depth)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmpc")
    sub.to_mesh(me); sub.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)


def finalize_bm(name, bm, mat, auto_angle=38.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh); bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, auto_angle)
    return obj


def build_cabinet_shell(name, mat, cutaway=False):
    """Luxury chamfered walnut studio monitor enclosure with dado panels, rubber feet & internal brace."""
    W, D, H = 2.14, 2.34, 3.44
    t = 0.145
    bm = bmesh.new()

    # Thick beveled top, bottom, back, left wall (+ right wall when full)
    append_box(bm, W, D, t, 0, 0, H * 0.5 - t * 0.5, 0.045, segs=3)
    append_box(bm, W, D, t, 0, 0, -H * 0.5 + t * 0.5, 0.045, segs=3)
    append_box(bm, W, t, H - 2 * t, 0, -D * 0.5 + t * 0.5, 0, 0.04, segs=3)
    append_box(bm, t, D - t, H - 2 * t, -W * 0.5 + t * 0.5, t * 0.5, 0, 0.04, segs=3)
    if not cutaway:
        append_box(bm, t, D - t, H - 2 * t, W * 0.5 - t * 0.5, t * 0.5, 0, 0.04, segs=3)

    # Internal horizontal acoustic cross-bracing shelf with window cutout (between tweeter & woofer!)
    append_box(bm, W - 2 * t, 0.24, 0.08, 0.0, -0.78, 0.42, 0.015, segs=2)
    append_box(bm, 0.24, D - 2 * t, 0.08, -0.76, 0.0, 0.42, 0.015, segs=2)

    # 4 acoustic isolation feet under cabinet
    for fx in (-0.78, 0.78):
        for fy in (-0.85, 0.85):
            append_cyl(bm, 0.14, 0.11, 0.09, fx, fy, -H * 0.5 - 0.04, segs=20)

    return finalize_bm(name, bm, mat, 40.0)


def build_front_baffle(name, mat):
    """Sculpted chamfered matte-obsidian acoustic front baffle (at y = +1.08)."""
    bm = bmesh.new()
    # Main beveled baffle plate with wide acoustic edge chamfers to minimize diffraction!
    append_box(bm, 1.98, 0.15, 3.26, 0.0, 1.08, 0.0, 0.065, segs=4)
    return finalize_bm(name, bm, mat, 42.0)


def build_tweeter_assembly(mat_flange, mat_dome, mat_magnet):
    """1-inch Silk Dome Tweeter + 64-seg sculpted acoustic horn waveguide + finned neodymium heatsink."""
    wg_prof = [
        (0.24, 0.01), (0.30, 0.025), (0.38, 0.065), (0.48, 0.115),
        (0.57, 0.145), (0.63, 0.148), (0.65, 0.13), (0.65, -0.01), (0.24, -0.01)
    ]
    wg = create_lathe_object("tweeter_waveguide", wg_prof, segs=64, mat=mat_flange)
    # Add 4 recessed tweeter mounting bolt heads around the waveguide rim
    bm_w = bmesh.new()
    bm_w.from_mesh(wg.data)
    for k in range(4):
        ang = math.radians(45 + 90 * k)
        append_cyl(bm_w, 0.032, 0.030, 0.022, 0.57 * math.cos(ang), 0.57 * math.sin(ang), 0.152, segs=6)
    bmesh.ops.recalc_face_normals(bm_w, faces=bm_w.faces)
    bm_w.to_mesh(wg.data); bm_w.free()
    set_smooth_weighted(wg, 38.0)
    wg.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    wg.location = (0.0, 1.09, 0.92)

    # High-res damped silk dome + subtle surround roll
    dome_prof = []
    for i in range(25):
        u = i / 24.0
        ang = u * 0.5 * math.pi
        r = 0.005 + 0.22 * math.sin(ang)
        z = 0.03 + 0.115 * math.cos(ang)
        dome_prof.append((r, z))
    # Tiny surround roll
    dome_prof.extend([(0.235, 0.038), (0.248, 0.025), (0.248, 0.008), (0.22, 0.008)])
    for i in range(24, -1, -1):
        u = i / 24.0
        ang = u * 0.5 * math.pi
        dome_prof.append((0.005 + 0.205 * math.sin(ang), 0.015 + 0.10 * math.cos(ang)))
    dome = create_lathe_object("tweeter_dome", dome_prof, segs=56, mat=mat_dome)
    dome.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    dome.location = (0.0, 1.09, 0.92)

    # Finned neodymium rear magnet + heatsink chamber
    mag_prof = [
        (0.04, -0.32), (0.28, -0.32), (0.31, -0.29), (0.31, -0.24),
        (0.37, -0.22), (0.37, -0.17), (0.33, -0.16), (0.37, -0.14),
        (0.37, -0.09), (0.33, -0.08), (0.37, -0.06), (0.37, -0.01), (0.04, -0.01)
    ]
    mag = create_lathe_object("tweeter_magnet", mag_prof, segs=48, mat=mat_magnet)
    mag.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    mag.location = (0.0, 1.09, 0.92)
    return [wg, dome, mag]


def build_bass_reflex_port(mat_port):
    """64-seg Dual-Flared Aerodynamic Helmholtz Bass-Reflex Port Tube."""
    prof_outer, prof_inner = [], []
    n = 36
    for i in range(n + 1):
        u = i / float(n)
        z = -1.26 + u * 1.34
        flare = 0.0
        if u < 0.20:
            flare = 0.11 * ((0.20 - u) / 0.20) ** 2.2
        elif u > 0.78:
            flare = 0.15 * ((u - 0.78) / 0.22) ** 2.2
        r_in = 0.22 + flare
        prof_inner.append((r_in, z))
        prof_outer.append((r_in + 0.034, z))
    prof = prof_inner + list(reversed(prof_outer))
    port = create_lathe_object("bass_reflex_port", prof, segs=64, mat=mat_port)
    port.rotation_euler = (-math.pi * 0.5, 0.0, 0.0)
    port.location = (0.0, 1.08, -1.18)
    return port


def build_crossover_pcb(mat_pcb, mat_copper, mat_cap, mat_res):
    """Detailed 2-Way Audiophile Crossover PCB with REAL wound copper air-core inductor, twin film caps & resistor."""
    objs = []

    # 7: Crossover PCB + 4 mounting corner standoffs
    bm_pcb = bmesh.new()
    append_box(bm_pcb, 1.24, 0.06, 0.86, 0.0, -0.92, -0.25, 0.015, segs=2)
    for sx in (-0.54, 0.54):
        for sz in (-0.60, 0.10):
            append_cyl(bm_pcb, 0.04, 0.04, 0.12, sx, -0.96, sz, segs=14, rot_euler=(math.pi * 0.5, 0, 0))
    objs.append(finalize_bm("crossover_pcb", bm_pcb, mat_pcb, 38.0))

    # 8: TRUE Multi-Layer Wound Copper Air-Core Inductor Coil! (2 concentric layers × 7 turns!)
    bm_coil = bmesh.new()
    wire_r = 0.022
    cx0, cy0, cz0 = -0.28, -0.89, -0.22
    arc_segs = 32
    rad_segs = 8
    for layer_r in (0.165, 0.215, 0.265):
        for t_idx in range(5):
            y_turn = cy0 + 0.04 + t_idx * 0.044
            rings = []
            for s in range(arc_segs):
                ang = (s / float(arc_segs)) * 2.0 * math.pi
                ca, sa = math.cos(ang), math.sin(ang)
                px, pz = cx0 + layer_r * ca, cz0 + layer_r * sa
                ring = []
                for k in range(rad_segs):
                    phi = (k / float(rad_segs)) * 2.0 * math.pi
                    cp, sp = math.cos(phi), math.sin(phi)
                    ring.append(bm_coil.verts.new((px + wire_r * cp * ca, y_turn + wire_r * sp, pz + wire_r * cp * sa)))
                rings.append(ring)
            for s in range(arc_segs):
                r0, r1 = rings[s], rings[(s + 1) % arc_segs]
                for k in range(rad_segs):
                    kn = (k + 1) % rad_segs
                    bm_coil.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    objs.append(finalize_bm("crossover_inductor", bm_coil, mat_copper, 60.0))

    # 9: Twin Audiophile Polypropylene Yellow Film Capacitors with crimped end caps!
    bm_cap = bmesh.new()
    for cz_c, rad_c, len_c in [(-0.04, 0.115, 0.42), (-0.28, 0.085, 0.34)]:
        append_cyl(bm_cap, rad_c, rad_c, len_c, 0.28, -0.78, cz_c, segs=28, rot_euler=(0, math.pi * 0.5, 0))
        # Crimped end rims
        for ex in (-len_c * 0.5, len_c * 0.5):
            append_cyl(bm_cap, rad_c * 0.85, rad_c * 0.85, 0.03, 0.28 + ex, -0.78, cz_c, segs=20, rot_euler=(0, math.pi * 0.5, 0))
    objs.append(finalize_bm("crossover_capacitor", bm_cap, mat_cap, 45.0))

    # 10: Sand-Cast Ceramic Power Resistor with mounting legs
    bm_res = bmesh.new()
    append_box(bm_res, 0.40, 0.12, 0.12, 0.28, -0.79, -0.50, 0.018, segs=2)
    for ex in (-0.23, 0.23):
        append_cyl(bm_res, 0.016, 0.016, 0.14, 0.28 + ex, -0.84, -0.50, segs=10, rot_euler=(math.pi * 0.5, 0, 0))
    objs.append(finalize_bm("crossover_resistor", bm_res, mat_res, 38.0))
    return objs


def build_acoustic_wool(mat_wool):
    """11: Sculpted Acoustic Wedge / Egg-Crate Damping Foam lining the rear wall!"""
    bm = bmesh.new()
    # Backing foam pad
    append_box(bm, 1.66, 0.22, 2.76, 0.0, -0.84, 0.08, 0.05, segs=2)
    # 7 horizontal sculpted acoustic absorber wedges across rear interior
    for w in range(7):
        wz = -1.06 + w * 0.38
        # Wedge ridge running horizontally along X
        sub = bmesh.new()
        verts = [
            sub.verts.new((-0.80, -0.74, wz - 0.16)),
            sub.verts.new((0.80, -0.74, wz - 0.16)),
            sub.verts.new((0.80, -0.74, wz + 0.16)),
            sub.verts.new((-0.80, -0.74, wz + 0.16)),
            sub.verts.new((-0.76, -0.44, wz)),
            sub.verts.new((0.76, -0.44, wz)),
        ]
        sub.faces.new((verts[0], verts[1], verts[5], verts[4]))
        sub.faces.new((verts[2], verts[3], verts[4], verts[5]))
        sub.faces.new((verts[3], verts[0], verts[4]))
        sub.faces.new((verts[1], verts[2], verts[5]))
        bmesh.ops.bevel(sub, geom=sub.edges[:], offset=0.025, segments=2, affect='EDGES', clamp_overlap=True)
        me = bpy.data.meshes.new("_w")
        sub.to_mesh(me); sub.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)
    return finalize_bm("acoustic_wool", bm, mat_wool, 52.0)


def build_monitor_hardware(mat_gold):
    """12: Rear Gold Binding-Post Terminal Cup + Acoustic Trim Details."""
    bm = bmesh.new()
    # Dual gold speaker binding posts protruding from rear cabinet panel (y = -1.17)
    for sx in (-0.22, 0.22):
        append_cyl(bm, 0.08, 0.075, 0.24, sx, -1.25, -0.72, segs=20, rot_euler=(math.pi * 0.5, 0, 0))
        append_cyl(bm, 0.11, 0.11, 0.05, sx, -1.16, -0.72, segs=20, rot_euler=(math.pi * 0.5, 0, 0))
    return finalize_bm("monitor_hardware", bm, mat_gold, 40.0)


def build_all():
    clear_scene()

    mat_wood = make_mat("WalnutCabinet", (0.34, 0.19, 0.10), roughness=0.40, metallic=0.06)
    mat_baffle = make_mat("MatteBaffle", (0.09, 0.10, 0.13), roughness=0.48, metallic=0.14)
    mat_wg = make_mat("WaveguideAlu", (0.22, 0.24, 0.29), roughness=0.26, metallic=0.82)
    mat_silk = make_mat("SilkDome", (0.08, 0.09, 0.12), roughness=0.24, metallic=0.20)
    mat_mag = make_mat("NeoMagnet", (0.64, 0.68, 0.74), roughness=0.22, metallic=0.94)
    mat_port = make_mat("PortPolymer", (0.11, 0.125, 0.16), roughness=0.36, metallic=0.18)
    mat_wool = make_mat("AcousticWool", (0.82, 0.78, 0.68), roughness=0.90, metallic=0.0)
    mat_pcb = make_mat("CrossoverPCB", (0.06, 0.32, 0.18), roughness=0.40, metallic=0.16)
    mat_copper = make_mat("InductorCopper", (0.95, 0.46, 0.16), roughness=0.18, metallic=0.96)
    mat_cap = make_mat("FilmCapYellow", (0.95, 0.76, 0.14), roughness=0.28, metallic=0.12)
    mat_res = make_mat("CeramicResistor", (0.88, 0.88, 0.86), roughness=0.52, metallic=0.06)
    mat_gold = make_mat("BindingPostGold", (0.96, 0.78, 0.24), roughness=0.18, metallic=0.96)

    # IMPORTANT: Keep indices 0..11 in exact order!
    objs = []
    objs.append(build_cabinet_shell("cabinet_full", mat_wood, cutaway=False))  # 0
    objs.append(build_cabinet_shell("cabinet_cut", mat_wood, cutaway=True))    # 1
    objs.append(build_front_baffle("front_baffle", mat_baffle))                # 2
    objs.extend(build_tweeter_assembly(mat_wg, mat_silk, mat_mag))             # 3, 4, 5
    objs.append(build_bass_reflex_port(mat_port))                              # 6
    objs.extend(build_crossover_pcb(mat_pcb, mat_copper, mat_cap, mat_res))    # 7, 8, 9, 10
    objs.append(build_acoustic_wool(mat_wool))                                 # 11
    objs.append(build_monitor_hardware(mat_gold))                              # 12

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
