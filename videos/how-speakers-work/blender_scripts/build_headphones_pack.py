"""
Build high-craft Headphones & Exotic Transducers Pack in Blender 4.0:
  - Planar-Magnetic (Isodynamic) Driver: chamfered CNC frame + 8 screws, aerodynamic stealth-beveled
    dual neodymium magnet arrays, ultra-thin translucent film + 11-run serpentine gold trace
  - Balanced Armature Micro-Driver: stamped stainless cutaway shell + flanged acoustic spout,
    REAL 14-turn wound copper micro-coil, tapered U-reed armature, twin magnets & ribbed micro-diaphragm
  - Circumaural Studio Earcups: 64-seg ergonomic D-profile earpads, contoured closed & open-back shells,
    precision concentric/radial open-back aluminum grille, detailed multi-IC Bluetooth/ANC DSP PCB,
    pillowed Li-Po pouch battery with heat-seal flanges, and cylindrical MEMS microphone capsules
  - In-Ear Monitor (IEM) + Anatomical Ear Canal & Conical Eardrum Cutaway (64-seg smooth splines!)
Outputs:
  - videos/how-speakers-work/blender_models/headphones_pack.blend
  - videos/how-speakers-work/assets/headphones_pack.bmesh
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
BLEND_OUT = BASE_DIR / "blender_models" / "headphones_pack.blend"
BMESH_OUT = BASE_DIR / "assets" / "headphones_pack.bmesh"


def append_beveled_box(bm, sx, sy, sz, cx, cy, cz, bw=0.015, rot_euler=None, segs=2):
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


def append_cyl(bm, r1, r2, depth, cx, cy, cz, segs=24, rot_euler=None, cap_ends=True):
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=cap_ends, cap_tris=False, segments=segs,
                          radius1=r1, radius2=r2, depth=depth)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmpc")
    sub.to_mesh(me); sub.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)


def finalize_bm(name, bm, mat, auto_angle=42.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh); bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, auto_angle)
    return obj


def build_planar_magnetic(mat_frame, mat_mag, mat_film, mat_gold):
    """Precision Planar-Magnetic driver with chamfered CNC frame, Stealth magnets & 11-run gold trace."""
    objs = []

    # 1. Precision CNC Aluminum Tensioning Frame with chamfered inner lip + 8 perimeter hex screws
    bm_f = bmesh.new()
    s, th, w = 1.38, 0.24, 0.19
    append_beveled_box(bm_f, 2 * s, w, th, 0, s - w * 0.5, 0, 0.032, segs=3)
    append_beveled_box(bm_f, 2 * s, w, th, 0, -s + w * 0.5, 0, 0.032, segs=3)
    append_beveled_box(bm_f, w, 2 * s - 2 * w, th, s - w * 0.5, 0, 0, 0.032, segs=3)
    append_beveled_box(bm_f, w, 2 * s - 2 * w, th, -s + w * 0.5, 0, 0, 0.032, segs=3)
    # 8 perimeter CNC hex-socket assembly screws on front & back
    screw_pts = [(-1.26, -1.26), (0.0, -1.28), (1.26, -1.26), (1.28, 0.0),
                 (1.26, 1.26), (0.0, 1.28), (-1.26, 1.26), (-1.28, 0.0)]
    for sx, sy in screw_pts:
        append_cyl(bm_f, 0.055, 0.052, 0.04, sx, sy, th * 0.5 + 0.015, segs=6)
        append_cyl(bm_f, 0.055, 0.052, 0.04, sx, sy, -th * 0.5 - 0.015, segs=6)
    objs.append(finalize_bm("planar_frame", bm_f, mat_frame, 38.0))

    # 2. Front & Back Aerodynamic Stealth-Beveled Neodymium Bar Magnet Arrays + End Bridges!
    for side_name, z_off, sgn in [("planar_magnets_front", 0.23, 1.0), ("planar_magnets_back", -0.23, -1.0)]:
        bm_m = bmesh.new()
        # End carrier rails holding the 7 parallel stealth magnets
        append_beveled_box(bm_m, 2.34, 0.12, 0.10, 0.0, 1.15, z_off, 0.018)
        append_beveled_box(bm_m, 2.34, 0.12, 0.10, 0.0, -1.15, z_off, 0.018)
        for k in range(-3, 4):
            x = k * 0.305
            # Aerodynamic rounded-trapezoid "Stealth Magnet" profile (reduces acoustic wave reflection!)
            sub = bmesh.new()
            L = 2.24
            pts_xz = [
                (-0.072, -0.045 * sgn), (0.072, -0.045 * sgn),
                (0.048, 0.055 * sgn), (0.0, 0.078 * sgn), (-0.048, 0.055 * sgn)
            ]
            v_front = [sub.verts.new((x + px, -L * 0.5, z_off + pz)) for px, pz in pts_xz]
            v_back = [sub.verts.new((x + px, L * 0.5, z_off + pz)) for px, pz in pts_xz]
            np = len(pts_xz)
            for j in range(np):
                jn = (j + 1) % np
                sub.faces.new((v_front[j], v_front[jn], v_back[jn], v_back[j]))
            sub.faces.new(list(reversed(v_front)))
            sub.faces.new(v_back)
            bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
            bmesh.ops.bevel(sub, geom=sub.edges[:], offset=0.014, segments=2, affect='EDGES', clamp_overlap=True)
            me = bpy.data.meshes.new("_sm")
            sub.to_mesh(me); sub.free(); bm_m.from_mesh(me); bpy.data.meshes.remove(me)
        objs.append(finalize_bm(side_name, bm_m, mat_mag, 42.0))

    # 3. Ultra-thin translucent tensioned Mylar diaphragm
    bm_d = bmesh.new()
    append_beveled_box(bm_d, 2.38, 2.38, 0.012, 0, 0, 0, 0.0)
    objs.append(finalize_bm("planar_diaphragm", bm_d, mat_film, 40.0))

    # 4. Crisp 11-Run Serpentine Gold Voice Trace + Solder Terminal Pads!
    bm_g = bmesh.new()
    n_runs = 11
    x_positions = [-1.00 + i * 0.20 for i in range(n_runs)]
    y_lim = 1.00
    trace_w = 0.034
    trace_t = 0.022
    for i, x in enumerate(x_positions):
        append_beveled_box(bm_g, trace_w, 2.0 * y_lim, trace_t, x, 0.0, 0.005, 0.004)
        if i < n_runs - 1:
            x_mid = 0.5 * (x + x_positions[i + 1])
            y_turn = y_lim if (i % 2 == 0) else -y_lim
            append_beveled_box(bm_g, 0.234, trace_w, trace_t, x_mid, y_turn, 0.005, 0.004)
    # Dual gold solder terminal pads on left/right edges
    append_beveled_box(bm_g, 0.14, 0.18, 0.032, -1.12, -1.04, 0.006, 0.006)
    append_beveled_box(bm_g, 0.14, 0.18, 0.032, 1.12, 1.04, 0.006, 0.006)
    objs.append(finalize_bm("planar_trace", bm_g, mat_gold, 38.0))
    return objs


def build_balanced_armature(mat_shell, mat_mag, mat_copper, mat_reed, mat_mem):
    """High-detail Balanced Armature micro-driver with REAL wound copper micro-coil & flanged nozzle."""
    objs = []

    # 1. Stamped Stainless-Steel Cutaway Micro-Housing + Flanged Sound Spout + Solder Pads
    bm_s = bmesh.new()
    L, D, H = 2.64, 1.32, 1.44
    t = 0.09
    append_beveled_box(bm_s, L, D, t, 0, 0, -H * 0.5, 0.028, segs=3)
    append_beveled_box(bm_s, L, D, t, 0, 0, H * 0.5, 0.028, segs=3)
    append_beveled_box(bm_s, L, t, H, 0, D * 0.5, 0, 0.028, segs=3)
    append_beveled_box(bm_s, t, D, H, -L * 0.5, 0, 0, 0.028, segs=3)
    append_beveled_box(bm_s, t, D, H * 0.65, L * 0.5, 0, -H * 0.175, 0.024, segs=3)
    # Precision flanged acoustic output nozzle spout on top right (thick-walled lathe!)
    spout_prof = [
        (0.18, 0.0), (0.28, 0.0), (0.28, 0.08), (0.24, 0.10),
        (0.24, 0.56), (0.26, 0.60), (0.18, 0.60), (0.18, 0.0)
    ]
    sp_tmp = create_lathe_object("_sp", spout_prof, segs=40, mat=mat_shell)
    sp_tmp.data.transform(Matrix.Translation((0.86, 0.0, H * 0.5)))
    bm_s.from_mesh(sp_tmp.data)
    bpy.data.objects.remove(sp_tmp, do_unlink=True)
    # Rear terminal solder pad block on left end
    append_beveled_box(bm_s, 0.14, 0.72, 0.34, -L * 0.5 - 0.06, 0.05, -0.20, 0.015)
    objs.append(finalize_bm("ba_shell", bm_s, mat_shell, 40.0))

    # 2. Chamfered Twin Permanent Magnets + Magnetic Yoke Frame
    bm_m = bmesh.new()
    append_beveled_box(bm_m, 0.76, 0.88, 0.20, 0.45, 0.05, 0.25, 0.022, segs=3)
    append_beveled_box(bm_m, 0.76, 0.88, 0.20, 0.45, 0.05, -0.35, 0.022, segs=3)
    # Side magnetic return yoke bridge behind magnets
    append_beveled_box(bm_m, 0.78, 0.12, 0.80, 0.45, 0.48, -0.05, 0.015)
    objs.append(finalize_bm("ba_magnets", bm_m, mat_mag, 38.0))

    # 3. TRUE 14-Turn Wound Copper Micro-Coil wrapped around armature tongue!
    bm_c = bmesh.new()
    n_turns = 14
    wire_r = 0.026
    wy, wz = 0.36, 0.22  # rectangular rounded coil cross-section around armature
    for k in range(n_turns):
        cx = -0.84 + k * (0.78 / float(n_turns - 1))
        # Build a smooth rounded-rectangle ring in YZ plane at x = cx!
        n_loop = 24
        rad_segs = 8
        rings = []
        for s in range(n_loop):
            ang = (s / float(n_loop)) * 2.0 * math.pi
            ca, sa = math.cos(ang), math.sin(ang)
            # Superellipse (n=4) for realistic rectangular wound bobbin!
            r_se = (abs(ca) ** 4 + abs(sa) ** 4) ** (-0.25)
            py = 0.05 + wy * ca * r_se
            pz = -0.05 + wz * sa * r_se
            ny, nz = ca, sa
            ring = []
            for j in range(rad_segs):
                phi = (j / float(rad_segs)) * 2.0 * math.pi
                cp, sp = math.cos(phi), math.sin(phi)
                ring.append(bm_c.verts.new((cx + wire_r * sp, py + wire_r * cp * ny, pz + wire_r * cp * nz)))
            rings.append(ring)
        for s in range(n_loop):
            r0, r1 = rings[s], rings[(s + 1) % n_loop]
            for j in range(rad_segs):
                jn = (j + 1) % rad_segs
                bm_c.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
    objs.append(finalize_bm("ba_coil", bm_c, mat_copper, 60.0))

    # 4. Sculpted U-Shaped Magnetic Reed Armature + Cylindrical Push-Pin
    bm_r = bmesh.new()
    append_beveled_box(bm_r, 1.82, 0.42, 0.072, -0.04, 0.05, -0.05, 0.014, segs=2)  # moving tongue
    append_beveled_box(bm_r, 0.11, 0.42, 0.54, -0.95, 0.05, -0.28, 0.020, segs=3)   # flexible hinge bend
    append_beveled_box(bm_r, 1.38, 0.42, 0.075, -0.28, 0.05, -0.52, 0.014, segs=2)  # anchor leg
    # Precision cylindrical drive rod + collar connecting reed tip -> micro-diaphragm
    append_cyl(bm_r, 0.032, 0.032, 0.52, 0.72, 0.05, 0.21, segs=16)
    append_cyl(bm_r, 0.068, 0.068, 0.04, 0.72, 0.05, 0.46, segs=16)
    objs.append(finalize_bm("ba_armature", bm_r, mat_reed, 42.0))

    # 5. Ribbed Aluminum Micro-Diaphragm + Flexible Perimeter Surround
    bm_d = bmesh.new()
    append_beveled_box(bm_d, 1.78, 0.98, 0.036, 0.20, 0.05, 0.48, 0.012, segs=2)
    # 3 subtle acoustic stiffening ribs on diaphragm top
    for rx in (-0.25, 0.20, 0.62):
        append_beveled_box(bm_d, 0.06, 0.76, 0.025, rx, 0.05, 0.505, 0.006)
    objs.append(finalize_bm("ba_diaphragm", bm_d, mat_mem, 40.0))
    return objs


def build_earcup_assembly(mat_shell, mat_pad, mat_grille, mat_pcb, mat_mic, mat_batt):
    """
    High-Craft Circumaural Headphone Earcup (closed, open-back & ANC/Bluetooth cutaway):
    - 64-seg ergonomic D-profile stitched memory-foam earpad
    - Contoured stepped studio earcup shell with bevels
    - Precision concentric + radial open-back aluminum mesh grille
    - Multi-component Bluetooth/ANC DSP PCB (board + QFN SoC + RF can + quartz + SMD caps!)
    - Pillowed Li-Po pouch battery with heat-seal tabs & protection header
    - Cylindrical MEMS acoustic microphone capsules
    """
    objs = []

    # 1. Ergonomic D-Profile Memory-Foam Earpad (64 segs full / 48 segs cutaway)
    pad_prof = []
    n_p = 36
    for i in range(n_p):
        ang = (i / float(n_p)) * 2.0 * math.pi
        ca, sa = math.cos(ang), math.sin(ang)
        seam = 0.016 * math.exp(-((ang - 0.12) ** 2) * 16.0)
        r = 1.02 + (0.31 - seam) * ca
        z = 0.33 + 0.25 * sa + 0.03 * ca * sa
        pad_prof.append((r, z))
    objs.append(create_lathe_object("hp_earpad", pad_prof, segs=64, theta_len=2.0 * math.pi, mat=mat_pad))
    objs.append(create_lathe_object("hp_earpad_cut", pad_prof, segs=48, theta_len=math.pi, cap_ends=True, mat=mat_pad))

    # 2. Contoured Stepped Studio Earcup Shell (recessed machined rear plate + chamfered rim!)
    cup_outer = [
        (0.01, -0.82), (0.64, -0.82), (0.72, -0.78), (0.86, -0.74),
        (1.04, -0.60), (1.18, -0.36), (1.26, -0.10), (1.27, 0.10),
        (1.24, 0.14), (1.17, 0.14)
    ]
    cup_inner = [
        (1.16, 0.06), (1.14, -0.14), (1.06, -0.38), (0.92, -0.58),
        (0.72, -0.69), (0.58, -0.73), (0.01, -0.74)
    ]
    cup_prof = cup_outer + cup_inner
    objs.append(create_lathe_object("hp_cup_closed", cup_prof, segs=64, theta_len=2.0 * math.pi, mat=mat_shell))
    objs.append(create_lathe_object("hp_cup_closed_cut", cup_prof, segs=48, theta_len=math.pi, cap_ends=True, mat=mat_shell))

    # 3. Open-back contoured aluminum earcup bezel + precision concentric & radial acoustic grille!
    open_prof = [
        (0.88, -0.72), (1.06, -0.72), (1.18, -0.56), (1.26, -0.26),
        (1.27, 0.12), (1.17, 0.12), (1.16, -0.24), (1.08, -0.50),
        (0.98, -0.62), (0.88, -0.62)
    ]
    objs.append(create_lathe_object("hp_cup_open_cut", open_prof, segs=48, theta_len=math.pi, cap_ends=True, mat=mat_shell))

    bm_g = bmesh.new()
    # 5 crisp concentric machined half-rings + 9 radial acoustic ribs (looks like a Sennheiser/Beyerdynamic grille!)
    for r_ring in (0.22, 0.40, 0.58, 0.76, 0.92):
        ring_prof = [(r_ring - 0.018, -0.68), (r_ring + 0.018, -0.68),
                     (r_ring + 0.018, -0.63), (r_ring - 0.018, -0.63)]
        rtmp = create_lathe_object("_gr", ring_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_grille)
        bm_g.from_mesh(rtmp.data)
        bpy.data.objects.remove(rtmp, do_unlink=True)
    for k in range(9):
        ang = (k + 0.5) * (math.pi / 9.0)
        cx, cy = 0.47 * math.cos(ang), 0.47 * math.sin(ang)
        append_beveled_box(bm_g, 0.90, 0.028, 0.042, cx, cy, -0.655, 0.005, (0, 0, ang))
    objs.append(finalize_bm("hp_open_grille_cut", bm_g, mat_grille, 38.0))

    # 4. Internal Acoustic Baffle Plate with vent ring step
    baffle_prof = [
        (0.50, 0.02), (0.64, 0.02), (0.68, 0.00), (1.16, 0.00),
        (1.16, 0.10), (0.68, 0.10), (0.64, 0.09), (0.50, 0.09)
    ]
    objs.append(create_lathe_object("hp_baffle_cut", baffle_prof, segs=48, theta_len=math.pi, cap_ends=True, mat=mat_shell))

    # 5. Detailed Multi-Component ANC + Bluetooth DSP PCB (`hp_anc_dsp`)!
    bm_dsp = bmesh.new()
    # Main rounded-edge curved electronics board
    append_beveled_box(bm_dsp, 0.68, 0.42, 0.045, -0.45, 0.42, -0.34, 0.012, segs=2)
    # QFN Bluetooth/ANC SoC chip + Class-D micro-amp IC + RF shield can + SMD capacitor bank + meander antenna!
    append_beveled_box(bm_dsp, 0.22, 0.22, 0.055, -0.52, 0.42, -0.295, 0.008)  # SoC
    append_beveled_box(bm_dsp, 0.14, 0.16, 0.048, -0.24, 0.46, -0.298, 0.006)  # DAC/Class-D IC
    for k in range(5):
        append_beveled_box(bm_dsp, 0.045, 0.028, 0.028, -0.68 + k * 0.075, 0.28, -0.305, 0.003)  # SMD caps
    # Bluetooth PCB meander antenna trace along top edge
    for k in range(4):
        append_beveled_box(bm_dsp, 0.022, 0.09, 0.018, -0.32 + k * 0.055, 0.56, -0.31, 0.002)
    objs.append(finalize_bm("hp_anc_dsp", bm_dsp, mat_pcb, 38.0))

    # 6. Pillowed Metallic Foil Li-Po Pouch Battery with heat-sealed edge tabs & protection header (`hp_bt_battery`)!
    bm_batt = bmesh.new()
    # Pillowed main cell body (large rounded bevel!)
    append_beveled_box(bm_batt, 0.56, 0.38, 0.16, 0.44, 0.42, -0.38, 0.055, segs=3)
    # Heat-sealed foil perimeter edge flanges
    append_beveled_box(bm_batt, 0.64, 0.42, 0.022, 0.44, 0.42, -0.38, 0.005)
    # Top protection circuit strip + twin terminal tabs
    append_beveled_box(bm_batt, 0.46, 0.07, 0.06, 0.44, 0.64, -0.38, 0.008)
    append_beveled_box(bm_batt, 0.05, 0.10, 0.03, 0.34, 0.69, -0.38, 0.004)
    append_beveled_box(bm_batt, 0.05, 0.10, 0.03, 0.54, 0.69, -0.38, 0.004)
    objs.append(finalize_bm("hp_bt_battery", bm_batt, mat_batt, 45.0))

    # 7. Cylindrical Machined MEMS Feedforward & Feedback ANC Microphones (`hp_mic_ext`, `hp_mic_int`)!
    bm_mic_ext = bmesh.new()
    append_cyl(bm_mic_ext, 0.11, 0.10, 0.14, 0.0, 0.48, -0.84, segs=24)
    append_cyl(bm_mic_ext, 0.135, 0.125, 0.04, 0.0, 0.48, -0.80, segs=24)
    objs.append(finalize_bm("hp_mic_ext", bm_mic_ext, mat_mic, 40.0))

    bm_mic_int = bmesh.new()
    append_cyl(bm_mic_int, 0.088, 0.082, 0.10, 0.34, 0.25, 0.22, segs=24)
    append_cyl(bm_mic_int, 0.105, 0.098, 0.03, 0.34, 0.25, 0.18, segs=24)
    objs.append(finalize_bm("hp_mic_int", bm_mic_int, mat_mic, 40.0))

    return objs


def build_iem_ear_canal(mat_iem, mat_tip, mat_canal, mat_drum):
    """
    Ultra-smooth 64-segment In-Ear Monitor + Organic Anatomical Ear Canal + Conical Tympanic Membrane!
    Eliminates all octagonal faceting seen in v2 (`kf_641.50s`).
    """
    objs = []

    # 1. Smooth Organic Anatomical Ear Canal Cutaway (36-point smooth spline × 64 radial segs!)
    canal_out, canal_in = [], []
    n_c = 32
    for i in range(n_c + 1):
        u = i / float(n_c)
        z = 0.14 + u * 1.94
        # Gentle anatomical curve: wide outer meatus -> subtle isthmus narrowing -> tympanic ring
        r_in = 0.56 - 0.08 * (u ** 1.4) + 0.025 * math.sin(u * math.pi * 2.0)
        if u < 0.08:
            r_in += 0.05 * ((0.08 - u) / 0.08) ** 2  # outer ear concha flare
        if u > 0.90:
            r_in -= 0.05 * ((u - 0.90) / 0.10) ** 2  # annular tympanic ring
        canal_in.append((r_in, z))
        canal_out.append((r_in + 0.075, z))
    canal_prof = canal_in + list(reversed(canal_out))
    objs.append(create_lathe_object("ear_canal_cut", canal_prof, segs=64, theta_len=math.pi, cap_ends=True, mat=mat_canal))

    # 2. Realistic Slightly Conical Pearlescent Eardrum (Tympanic Membrane with Umbo & Annular Rim!)
    drum_f, drum_b = [], []
    n_d = 24
    for i in range(n_d + 1):
        u = i / float(n_d)
        r = 0.005 + u * 0.465
        # Shallow biological cone curving slightly inward at the central umbo (+z), thickened at rim!
        z_cone = 1.98 + 0.075 * ((1.0 - u) ** 1.6)
        thick = 0.016 + 0.014 * (u ** 3)
        drum_f.append((r, z_cone - thick))
        drum_b.append((r, z_cone + thick))
    drum_prof = drum_f + list(reversed(drum_b))
    objs.append(create_lathe_object("ear_drum", drum_prof, segs=64, theta_len=2.0 * math.pi, mat=mat_drum))

    # 3. Silky Rounded Dome Silicone Ear Tip (32-point smooth umbrella profile × 64 segs!)
    tip_out, tip_in = [], []
    # Inner nozzle stem sleeve + smooth rounded outer umbrella dome sealing tightly against canal wall!
    tip_pts_outer = []
    for i in range(28):
        u = i / 27.0
        ang = u * math.pi * 0.92
        r = 0.245 + 0.325 * math.sin(ang) ** 0.78
        z = 0.72 - 0.48 * (1.0 - math.cos(ang)) * 0.52
        tip_pts_outer.append((r, z))
    tip_pts_inner = []
    for i in range(27, -1, -1):
        u = i / 27.0
        ang = u * math.pi * 0.92
        r = max(0.245, 0.245 + 0.265 * math.sin(ang) ** 0.78)
        z = 0.67 - 0.44 * (1.0 - math.cos(ang)) * 0.52
        tip_pts_inner.append((r, z))
    tip_prof = [(0.24, 0.26)] + tip_pts_outer + tip_pts_inner + [(0.24, 0.66)]
    objs.append(create_lathe_object("iem_tip_cut", tip_prof, segs=64, theta_len=math.pi, cap_ends=True, mat=mat_tip))

    # 4. Sculpted Smooth Audiophile IEM Monitor Shell + Tapered Metallic Sound Nozzle (64 segs!)
    iem_outer = []
    # Smooth ergonomic rear chamber dome from z = -0.82 to z = 0.22
    for i in range(22):
        u = i / 21.0
        ang = u * math.pi
        z = -0.82 + u * 1.04
        # Teardrop / custom-IEM acoustic shell contour
        r = 0.02 + 0.72 * (math.sin(ang) ** 0.68) * (0.78 + 0.22 * math.sin(u * math.pi * 0.7))
        if i == 0:
            r = 0.02
        if i == 21:
            r = 0.245
        iem_outer.append((r, z))
    # Precision tapered sound bore nozzle with silicone retention lip (z = 0.22 .. 0.70)
    iem_outer.extend([(0.245, 0.56), (0.265, 0.61), (0.255, 0.69), (0.185, 0.69), (0.185, 0.20)])
    # Smooth hollow inner acoustic chamber
    for i in range(20, -1, -1):
        u = i / 21.0
        ang = u * math.pi
        z = -0.74 + u * 0.92
        r = max(0.02, 0.60 * (math.sin(ang) ** 0.70))
        if i == 0:
            r = 0.02
        iem_outer.append((r, z))
    objs.append(create_lathe_object("iem_shell_cut", iem_outer, segs=64, theta_len=math.pi, cap_ends=True, mat=mat_iem))

    return objs


def build_all():
    clear_scene()

    mat_frame = make_mat("PlanarAlu", (0.22, 0.25, 0.31), roughness=0.24, metallic=0.90)
    mat_mag = make_mat("NeoBarMagnet", (0.70, 0.74, 0.80), roughness=0.20, metallic=0.95)
    mat_film = make_mat("PlanarFilm", (0.55, 0.82, 0.98), roughness=0.12, metallic=0.05, alpha=0.42, glass_fresnel=1.0)
    mat_gold = make_mat("GoldTrace", (0.98, 0.76, 0.22), roughness=0.18, metallic=0.96, emissive=(0.98, 0.70, 0.16), emissive_strength=0.18)

    mat_ba_shell = make_mat("BAShellSteel", (0.78, 0.82, 0.88), roughness=0.22, metallic=0.94)
    mat_copper = make_mat("BACopper", (0.95, 0.46, 0.16), roughness=0.18, metallic=0.96)
    mat_reed = make_mat("BAReed", (0.24, 0.78, 0.96), roughness=0.24, metallic=0.88)
    mat_mem = make_mat("BAMembrane", (0.94, 0.88, 0.76), roughness=0.32, metallic=0.35)

    mat_cup = make_mat("HeadphoneShell", (0.14, 0.165, 0.21), roughness=0.26, metallic=0.78)
    mat_pad = make_mat("LeatherEarpad", (0.08, 0.085, 0.10), roughness=0.72, metallic=0.04)
    mat_grille = make_mat("OpenGrilleAlu", (0.68, 0.72, 0.78), roughness=0.24, metallic=0.94)
    mat_pcb = make_mat("AncDspPCB", (0.07, 0.42, 0.26), roughness=0.38, metallic=0.20)
    mat_mic = make_mat("AncMicGold", (0.96, 0.74, 0.22), roughness=0.20, metallic=0.94, emissive=(0.96, 0.72, 0.20), emissive_strength=0.32)
    mat_batt = make_mat("LiPoBattery", (0.22, 0.58, 0.88), roughness=0.28, metallic=0.68)

    mat_iem = make_mat("IemCarbon", (0.14, 0.18, 0.26), roughness=0.22, metallic=0.74)
    mat_tip = make_mat("SiliconeTip", (0.24, 0.78, 0.90), roughness=0.40, metallic=0.04)
    mat_canal = make_mat("EarCanalGlass", (0.86, 0.62, 0.56), roughness=0.32, metallic=0.02, alpha=0.45, glass_fresnel=1.0)
    mat_drum = make_mat("EardrumMem", (0.96, 0.74, 0.62), roughness=0.28, metallic=0.08, emissive=(0.95, 0.55, 0.40), emissive_strength=0.18)

    objs = []
    objs.extend(build_planar_magnetic(mat_frame, mat_mag, mat_film, mat_gold))
    objs.extend(build_balanced_armature(mat_ba_shell, mat_mag, mat_copper, mat_reed, mat_mem))
    objs.extend(build_earcup_assembly(mat_cup, mat_pad, mat_grille, mat_pcb, mat_mic, mat_batt))
    objs.extend(build_iem_ear_canal(mat_iem, mat_tip, mat_canal, mat_drum))

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
