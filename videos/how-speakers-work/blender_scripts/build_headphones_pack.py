"""
Build ultra-detailed Headphones & Exotic Transducers Pack in Blender 4.0:
  - Circumaural Studio Headphones (headband, cushion, brushed aluminum forks, earpads,
    closed earcup, open-back perforated honeycomb earcup, ANC cutaway with mics/DSP/BT)
  - Planar-Magnetic (Isodynamic) Driver (dual slotted neodymium bar magnet arrays,
    ultra-thin translucent diaphragm with 3D serpentine gold trace, aluminum frame)
  - Balanced Armature Micro-Driver (cutaway metallic shell, U-shaped magnetic reed,
    tiny copper coil, dual permanent magnets, drive pin & micro-diaphragm)
  - In-Ear Monitor (IEM) + Stylized Ear Canal & Eardrum Cutaway (pressure chamber!)
Outputs:
  - videos/how-speakers-work/blender_models/headphones_pack.blend
  - videos/how-speakers-work/assets/headphones_pack.bmesh
"""
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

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


def append_beveled_box(bm, sx, sy, sz, cx, cy, cz, bw=0.015, rot_euler=None):
    sub = bmesh.new()
    bmesh.ops.create_cube(sub, size=1.0)
    bmesh.ops.scale(sub, vec=Vector((sx, sy, sz)), verts=sub.verts)
    if bw > 0:
        bmesh.ops.bevel(sub, geom=sub.edges[:], offset=bw, segments=2, affect='EDGES', clamp_overlap=True)
    if rot_euler:
        m = Matrix.Euler(rot_euler, 'XYZ')
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=m, verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmp")
    sub.to_mesh(me)
    sub.free()
    bm.from_mesh(me)
    bpy.data.meshes.remove(me)


def finalize_bm(name, bm, mat, auto_angle=40.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, auto_angle)
    return obj


def build_planar_magnetic(mat_frame, mat_mag, mat_film, mat_gold):
    """Planar-Magnetic driver centered at origin, facing +Z in Blender (+Y in Vulkan)."""
    objs = []

    # Outer precision CNC aluminum housing ring (square-rounded frame)
    bm_f = bmesh.new()
    s = 1.35
    th = 0.22
    w = 0.16
    append_beveled_box(bm_f, 2 * s, w, th, 0, s - w * 0.5, 0, 0.02)
    append_beveled_box(bm_f, 2 * s, w, th, 0, -s + w * 0.5, 0, 0.02)
    append_beveled_box(bm_f, w, 2 * s - 2 * w, th, s - w * 0.5, 0, 0, 0.02)
    append_beveled_box(bm_f, w, 2 * s - 2 * w, th, -s + w * 0.5, 0, 0, 0.02)
    objs.append(finalize_bm("planar_frame", bm_f, mat_frame))

    # Front & Back Neodymium bar magnet arrays (7 parallel bar magnets with acoustic slots!)
    for side_name, z_off in [("planar_magnets_front", 0.22), ("planar_magnets_back", -0.22)]:
        bm_m = bmesh.new()
        for k in range(-3, 4):
            x = k * 0.30
            append_beveled_box(bm_m, 0.14, 2.25, 0.11, x, 0.0, z_off, 0.015)
        objs.append(finalize_bm(side_name, bm_m, mat_mag))

    # Ultra-thin translucent diaphragm membrane (z = 0)
    bm_d = bmesh.new()
    append_beveled_box(bm_d, 2.36, 2.36, 0.014, 0, 0, 0, 0.0)
    objs.append(finalize_bm("planar_diaphragm", bm_d, mat_film))

    # Serpentine gold conductor trace printed on diaphragm!
    bm_g = bmesh.new()
    n_runs = 7
    x_positions = [-0.90 + i * 0.30 for i in range(n_runs)]
    y_lim = 0.96
    trace_w = 0.042
    trace_t = 0.022
    for i, x in enumerate(x_positions):
        append_beveled_box(bm_g, trace_w, 2.0 * y_lim, trace_t, x, 0.0, 0.004, 0.003)
        if i < n_runs - 1:
            x_mid = 0.5 * (x + x_positions[i + 1])
            y_turn = y_lim if (i % 2 == 0) else -y_lim
            append_beveled_box(bm_g, 0.34, trace_w, trace_t, x_mid, y_turn, 0.004, 0.003)
    objs.append(finalize_bm("planar_trace", bm_g, mat_gold))

    return objs


def build_balanced_armature(mat_shell, mat_mag, mat_copper, mat_reed, mat_mem):
    """Macro Balanced Armature micro-driver (cutaway along -Y so interior is clearly visible)."""
    objs = []

    # Metallic U-channel housing shell (open on front -Y for clear cutaway view)
    bm_s = bmesh.new()
    L, D, H = 2.6, 1.3, 1.4
    t = 0.09
    append_beveled_box(bm_s, L, D, t, 0, 0, -H * 0.5, 0.02)   # bottom
    append_beveled_box(bm_s, L, D, t, 0, 0, H * 0.5, 0.02)    # top
    append_beveled_box(bm_s, L, t, H, 0, D * 0.5, 0, 0.02)    # back wall
    append_beveled_box(bm_s, t, D, H, -L * 0.5, 0, 0, 0.02)   # left wall
    append_beveled_box(bm_s, t, D, H * 0.65, L * 0.5, 0, -H * 0.175, 0.02)  # right wall w/ spout opening
    # Acoustic output nozzle spout on top right
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=False, segments=28, radius1=0.22, radius2=0.22, depth=0.55)
    bmesh.ops.translate(sub, vec=Vector((0.85, 0.0, H * 0.5 + 0.25)), verts=sub.verts)
    me = bpy.data.meshes.new("_spout")
    sub.to_mesh(me)
    sub.free()
    bm_s.from_mesh(me)
    bpy.data.meshes.remove(me)
    objs.append(finalize_bm("ba_shell", bm_s, mat_shell))

    # Dual permanent magnets (top & bottom around reed tip on right side)
    bm_m = bmesh.new()
    append_beveled_box(bm_m, 0.72, 0.86, 0.20, 0.45, 0.05, 0.24, 0.015)
    append_beveled_box(bm_m, 0.72, 0.86, 0.20, 0.45, 0.05, -0.34, 0.015)
    objs.append(finalize_bm("ba_magnets", bm_m, mat_mag))

    # Miniature copper drive coil surrounding left arm of reed
    bm_c = bmesh.new()
    append_beveled_box(bm_c, 0.84, 0.78, 0.50, -0.45, 0.05, -0.05, 0.04)
    objs.append(finalize_bm("ba_coil", bm_c, mat_copper))

    # U-shaped pivoting magnetic reed armature (pivot around left end x=-0.95)
    bm_r = bmesh.new()
    append_beveled_box(bm_r, 1.80, 0.42, 0.075, -0.05, 0.05, -0.05, 0.01)  # moving tongue
    append_beveled_box(bm_r, 0.10, 0.42, 0.52, -0.95, 0.05, -0.28, 0.01)   # bend
    append_beveled_box(bm_r, 1.35, 0.42, 0.075, -0.28, 0.05, -0.52, 0.01)  # anchor leg
    # Vertical drive pin connecting reed tip to upper micro-diaphragm
    append_beveled_box(bm_r, 0.055, 0.055, 0.52, 0.72, 0.05, 0.20, 0.008)
    objs.append(finalize_bm("ba_armature", bm_r, mat_reed))

    # Upper micro-diaphragm plate (pushed up/down by drive pin!)
    bm_d = bmesh.new()
    append_beveled_box(bm_d, 1.75, 0.96, 0.04, 0.20, 0.05, 0.48, 0.008)
    objs.append(finalize_bm("ba_diaphragm", bm_d, mat_mem))

    return objs


def build_earcup_assembly(mat_shell, mat_pad, mat_grille, mat_pcb, mat_mic, mat_batt):
    """
    Detailed Circumaural Headphone Earcup (centered at origin, earpad facing +Z in Blender / +Y in Vulkan):
    - Plush memory-foam earpad torus (full & cutaway)
    - Closed-back sculptural earcup shell (full & cutaway)
    - Open-back perforated aluminum honeycomb earcup ring + lattice grille
    - Internal acoustic baffle + ANC feedforward/feedback microphones + miniature DSP PCB + Li-Po battery!
    """
    objs = []

    # 1. Plush leatherette memory-foam earpad (lathe profile around Z, r from 0.72 to 1.32, z from 0.05 to 0.58)
    pad_prof = []
    n_p = 28
    for i in range(n_p):
        ang = (i / float(n_p)) * 2.0 * math.pi
        r = 1.02 + 0.30 * math.cos(ang)
        z = 0.32 + 0.26 * math.sin(ang)
        pad_prof.append((r, z))
    objs.append(create_lathe_object("hp_earpad", pad_prof, segs=56, theta_len=2.0 * math.pi, mat=mat_pad))
    objs.append(create_lathe_object("hp_earpad_cut", pad_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_pad))

    # 2. Closed-back sculptural earcup housing (z from -0.82 to 0.12)
    cup_outer = []
    cup_inner = []
    n_c = 22
    for i in range(n_c + 1):
        u = i / float(n_c)  # 0=back center, 1=rim
        ang = u * 0.5 * math.pi
        r = 0.02 + 1.24 * math.sin(ang) ** 0.85
        z = -0.82 + 0.94 * (1.0 - math.cos(ang) ** 0.9)
        cup_outer.append((r, z))
        cup_inner.append((max(0.02, r - 0.09), z + 0.08))
    cup_prof = cup_outer + list(reversed(cup_inner))
    objs.append(create_lathe_object("hp_cup_closed", cup_prof, segs=56, theta_len=2.0 * math.pi, mat=mat_shell))
    objs.append(create_lathe_object("hp_cup_closed_cut", cup_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_shell))

    # 3. Open-back earcup outer rim + open perforated acoustic mesh grille
    open_prof = [
        (0.92, -0.68), (1.14, -0.68), (1.26, -0.35), (1.26, 0.12),
        (1.16, 0.12), (1.16, -0.32), (1.05, -0.58), (0.92, -0.58)
    ]
    objs.append(create_lathe_object("hp_cup_open_cut", open_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_shell))

    # Open-back perforated metal grille bars (half-disc at z = -0.63)
    bm_g = bmesh.new()
    for k in range(-5, 6):
        x = k * 0.16
        if abs(x) < 0.94:
            len_y = math.sqrt(max(0.01, 0.94 * 0.94 - x * x))
            append_beveled_box(bm_g, 0.036, len_y, 0.035, x, len_y * 0.5, -0.63, 0.005)
    for k in range(1, 6):
        y = k * 0.16
        if y < 0.94:
            len_x = 2.0 * math.sqrt(max(0.01, 0.94 * 0.94 - y * y))
            append_beveled_box(bm_g, len_x, 0.036, 0.035, 0.0, y, -0.63, 0.005)
    objs.append(finalize_bm("hp_open_grille_cut", bm_g, mat_grille))

    # 4. Internal acoustic baffle plate (holding driver at z = 0.06)
    baffle_prof = [(0.52, 0.02), (1.16, 0.02), (1.16, 0.10), (0.52, 0.10)]
    objs.append(create_lathe_object("hp_baffle_cut", baffle_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_shell))

    # 5. ANC & Bluetooth internal micro-electronics (inside earcup cavity)
    bm_dsp = bmesh.new()
    append_beveled_box(bm_dsp, 0.62, 0.36, 0.07, -0.45, 0.42, -0.34, 0.01)
    objs.append(finalize_bm("hp_anc_dsp", bm_dsp, mat_pcb))

    bm_batt = bmesh.new()
    append_beveled_box(bm_batt, 0.58, 0.38, 0.16, 0.44, 0.42, -0.38, 0.02)
    objs.append(finalize_bm("hp_bt_battery", bm_batt, mat_batt))

    # External Feedforward ANC mic (on outer shell) + Internal Feedback ANC mic (in front of driver)
    bm_mic_ext = bmesh.new()
    append_beveled_box(bm_mic_ext, 0.18, 0.18, 0.14, 0.0, 0.48, -0.84, 0.02)
    objs.append(finalize_bm("hp_mic_ext", bm_mic_ext, mat_mic))

    bm_mic_int = bmesh.new()
    append_beveled_box(bm_mic_int, 0.15, 0.15, 0.11, 0.34, 0.25, 0.22, 0.015)
    objs.append(finalize_bm("hp_mic_int", bm_mic_int, mat_mic))

    return objs


def build_iem_ear_canal(mat_iem, mat_tip, mat_canal, mat_drum):
    """Stylized Ear Canal + Silicone-Sealed IEM (Pressure Chamber cutaway for SC20)."""
    objs = []
    # Stylized translucent ear canal tube cutaway (along Z from 0.2 to 2.2)
    canal_prof = [
        (0.56, 0.15), (0.64, 0.15), (0.62, 0.90), (0.58, 1.85),
        (0.50, 2.05), (0.44, 2.05), (0.50, 1.85), (0.54, 0.90)
    ]
    objs.append(create_lathe_object("ear_canal_cut", canal_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_canal))

    # Angled translucent eardrum (tympanum) at z = 1.98
    drum_prof = [(0.01, 1.95), (0.47, 1.97), (0.47, 2.02), (0.01, 2.00)]
    objs.append(create_lathe_object("ear_drum", drum_prof, segs=40, theta_len=2.0 * math.pi, mat=mat_drum))

    # Silicone ear tip creating airtight pressure seal inside canal (z = 0.22..0.72)
    tip_prof = [
        (0.24, 0.25), (0.54, 0.28), (0.57, 0.48), (0.52, 0.68),
        (0.28, 0.72), (0.24, 0.72), (0.24, 0.65), (0.46, 0.60),
        (0.49, 0.46), (0.44, 0.34), (0.24, 0.34)
    ]
    objs.append(create_lathe_object("iem_tip_cut", tip_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_tip))

    # Sculpted IEM shell housing + acoustic nozzle (z = -0.75..0.68)
    iem_prof = [
        (0.02, -0.78), (0.58, -0.72), (0.72, -0.42), (0.66, -0.05),
        (0.24, 0.22), (0.24, 0.68), (0.18, 0.68), (0.18, 0.20),
        (0.56, -0.08), (0.60, -0.40), (0.48, -0.62), (0.02, -0.66)
    ]
    objs.append(create_lathe_object("iem_shell_cut", iem_prof, segs=36, theta_len=math.pi, cap_ends=True, mat=mat_iem))
    return objs


def build_all():
    clear_scene()

    mat_frame = make_mat("PlanarAlu", (0.22, 0.25, 0.30), roughness=0.28, metallic=0.88)
    mat_mag = make_mat("NeoBarMagnet", (0.66, 0.70, 0.76), roughness=0.22, metallic=0.94)
    mat_film = make_mat("PlanarFilm", (0.55, 0.82, 0.98), roughness=0.14, metallic=0.05, alpha=0.42, glass_fresnel=1.0)
    mat_gold = make_mat("GoldTrace", (0.98, 0.76, 0.22), roughness=0.20, metallic=0.96, emissive=(0.98, 0.70, 0.16), emissive_strength=0.18)

    mat_ba_shell = make_mat("BAShellSteel", (0.76, 0.80, 0.86), roughness=0.24, metallic=0.92)
    mat_copper = make_mat("BACopper", (0.94, 0.45, 0.16), roughness=0.22, metallic=0.95)
    mat_reed = make_mat("BAReed", (0.24, 0.78, 0.96), roughness=0.25, metallic=0.85)
    mat_mem = make_mat("BAMembrane", (0.94, 0.88, 0.76), roughness=0.35, metallic=0.30)

    mat_cup = make_mat("HeadphoneShell", (0.15, 0.17, 0.21), roughness=0.32, metallic=0.72)
    mat_pad = make_mat("LeatherEarpad", (0.09, 0.095, 0.11), roughness=0.72, metallic=0.04)
    mat_grille = make_mat("OpenGrilleAlu", (0.64, 0.68, 0.74), roughness=0.26, metallic=0.92)
    mat_pcb = make_mat("AncDspPCB", (0.08, 0.44, 0.28), roughness=0.38, metallic=0.20)
    mat_mic = make_mat("AncMicGold", (0.96, 0.72, 0.20), roughness=0.22, metallic=0.92, emissive=(0.96, 0.72, 0.20), emissive_strength=0.35)
    mat_batt = make_mat("LiPoBattery", (0.20, 0.56, 0.88), roughness=0.35, metallic=0.55)

    mat_iem = make_mat("IemCarbon", (0.14, 0.18, 0.26), roughness=0.26, metallic=0.68)
    mat_tip = make_mat("SiliconeTip", (0.26, 0.76, 0.88), roughness=0.45, metallic=0.05)
    mat_canal = make_mat("EarCanalGlass", (0.86, 0.62, 0.56), roughness=0.35, metallic=0.02, alpha=0.48, glass_fresnel=1.0)
    mat_drum = make_mat("EardrumMem", (0.96, 0.74, 0.62), roughness=0.30, metallic=0.08, emissive=(0.95, 0.55, 0.40), emissive_strength=0.18)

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
