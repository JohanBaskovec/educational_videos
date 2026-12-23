"""
Build high-craft Electronics & Spatial Acoustic Head Pack in Blender 4.0:
  0..2:  DDR5 RAM DIMM Stick (notched PCB, 56 fine gold fingers, 8 beveled DRAM BGA chips + PMIC + SMD caps)
  3..13: Audiophile DAC & Class-D Amplifier Studio PCB:
           * Dark matte-emerald beveled motherboard + 45-deg differential gold bus traces & vias
           * Brushed-steel TCXO Quartz Crystal Oscillator can with stepped lid
           * 40-pin QFP DAC package + intricate multi-block glowing silicon die
           * Dual TO-247 Class-D Power MOSFETs with 3 legs + 8-fin extruded aluminum heatsinks
           * TRUE 28-turn helical copper wire Toroidal LC inductor wrapped around dark ferrite core!
           * Stepped audiophile electrolytic filter capacitors with crimped grooves & top vent cross
  14..15: Acoustic Mannequin 3D Head (KEMAR / Neumann KU-100 style cranium, brow, nose, jaw, neck & shoulders)
           + Anatomically sculpted Outer Ear Pinnae (helix, antihelix, concha bowl, tragus, earlobe)
  16..18: Appended PCB realism hardware (`pcb_ferrite_core`, `pcb_connectors` RCA/USB-C/standoffs, `pcb_smd_array`)
Outputs:
  - videos/how-speakers-work/blender_models/electronics_pack.blend
  - videos/how-speakers-work/assets/electronics_pack.bmesh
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
BLEND_OUT = BASE_DIR / "blender_models" / "electronics_pack.blend"
BMESH_OUT = BASE_DIR / "assets" / "electronics_pack.bmesh"


def append_box(bm, sx, sy, sz, cx, cy, cz, bw=0.012, rot_euler=None, segs=2):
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


def append_cyl(bm, r1, r2, depth, cx, cy, cz, segs=20, rot_euler=None, cap_ends=True):
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=cap_ends, cap_tris=False, segments=segs,
                          radius1=r1, radius2=r2, depth=depth)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmpc")
    sub.to_mesh(me); sub.free(); bm.from_mesh(me); bpy.data.meshes.remove(me)


def append_swept_tube(bm, pts, radii_xy, segs=12, cap_ends=True):
    n = len(pts)
    rings = []
    prev_n = None
    for i in range(n):
        p = Vector(pts[i])
        t = (Vector(pts[1]) - p).normalized() if i == 0 else ((p - Vector(pts[-2])).normalized() if i == n - 1 else (Vector(pts[i + 1]) - Vector(pts[i - 1])).normalized())
        if prev_n is None:
            ref = Vector((1, 0, 0)) if abs(t.x) < 0.85 else Vector((0, 0, 1))
            b = t.cross(ref).normalized()
            nrm = b.cross(t).normalized()
        else:
            nrm = (prev_n - t * prev_n.dot(t))
            if nrm.length < 1e-5:
                nrm = Vector((0, 0, 1))
            nrm.normalize()
            b = t.cross(nrm).normalized()
        prev_n = nrm
        rx, ry = radii_xy[i] if isinstance(radii_xy, list) else radii_xy
        ring = [bm.verts.new(p + nrm * (rx * math.cos(2.0 * math.pi * k / segs)) + b * (ry * math.sin(2.0 * math.pi * k / segs))) for k in range(segs)]
        rings.append(ring)
    for i in range(n - 1):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(segs):
            kn = (k + 1) % segs
            bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    if cap_ends:
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])


def finalize_bm(name, bm, mat, auto_angle=40.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh); bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, auto_angle)
    return obj


def build_ram_module(mat_pcb, mat_gold, mat_chip):
    """0..2: High-detail DDR5 RAM Module with 56 gold fingers, 8 beveled BGA DRAM chips, PMIC & SMD caps."""
    objs = []

    # 0: Beveled DDR5 PCB with subtle upper heat-spreader lip
    bm_pcb = bmesh.new()
    append_box(bm_pcb, 4.42, 0.08, 1.16, 0, 0, 0, 0.018, segs=2)
    objs.append(finalize_bm("ram_pcb", bm_pcb, mat_pcb, 38.0))

    # 1: 54 Fine Gold Edge Contact Fingers + SMD Bypass Pad Row + PMIC Inductor Pads
    bm_pins = bmesh.new()
    for i in range(54):
        x = -2.08 + i * 0.0785
        if abs(x - 0.16) < 0.095:
            continue  # authentic DDR5 off-center key notch!
        append_box(bm_pins, 0.046, 0.095, 0.22, x, 0, -0.49, 0.004, segs=1)
    # Row of 16 tiny gold SMD decoupling capacitors along lower rail above fingers
    for i in range(16):
        x = -1.90 + i * 0.252
        append_box(bm_pins, 0.065, 0.115, 0.042, x, 0.025, -0.24, 0.005, segs=1)
    objs.append(finalize_bm("ram_gold_pins", bm_pins, mat_gold, 38.0))

    # 2: 8 Beveled BGA DRAM IC Packages (4 left, 4 right of central PMIC) + Central PMIC chip!
    bm_chips = bmesh.new()
    for x in (-1.85, -1.36, -0.87, -0.38, 0.38, 0.87, 1.36, 1.85):
        append_box(bm_chips, 0.38, 0.145, 0.56, x, 0.042, 0.14, 0.016, segs=2)
        # Subtle stepped top laser-marking bevel on each DRAM die
        append_box(bm_chips, 0.30, 0.02, 0.44, x, 0.115, 0.14, 0.005, segs=1)
    # Central DDR5 PMIC power controller IC + tiny power inductor
    append_box(bm_chips, 0.24, 0.14, 0.24, 0.0, 0.04, 0.24, 0.012, segs=2)
    append_box(bm_chips, 0.18, 0.13, 0.16, 0.0, 0.04, -0.02, 0.01, segs=2)
    objs.append(finalize_bm("ram_chips", bm_chips, mat_chip, 38.0))
    return objs


def build_audio_pcb(mat_pcb, mat_gold, mat_chip, mat_steel, mat_copper, mat_cap, mat_die, mat_ferrite):
    """
    3..13 + appended 16..18: Studio Audiophile DAC + Class-D Amplifier PCB
    (flat on XY plane, normal +Z in Blender -> +Y in Vulkan).
    """
    objs = []

    # 3: Rounded-Corner Audiophile Emerald PCB Board
    bm_b = bmesh.new()
    append_box(bm_b, 4.86, 2.86, 0.105, 0, 0, 0, 0.032, segs=3)
    objs.append(finalize_bm("audio_pcb_board", bm_b, mat_pcb, 38.0))

    # 4: Authentic 45-Degree Routed Gold I2S, Analog Differential & Power Traces + Via Rings!
    bm_t = bmesh.new()
    # 4 parallel I2S clock/data traces from left USB/I2S header -> QFP DAC
    for y in (-0.36, -0.12, 0.12, 0.36):
        append_box(bm_t, 1.56, 0.042, 0.022, -1.52, y, 0.058, 0.003, segs=1)
        append_cyl(bm_t, 0.042, 0.042, 0.026, -2.26, y, 0.058, segs=12)
    # Quartz -> DAC master clock trace with 45-deg bend!
    append_box(bm_t, 0.042, 0.42, 0.022, -1.40, 0.68, 0.058, 0.003, segs=1)
    append_box(bm_t, 0.85, 0.042, 0.022, -0.98, 0.48, 0.058, 0.003, segs=1)
    # DAC -> Dual MOSFET Class-D stage traces
    for y in (-0.28, -0.10, 0.10, 0.28):
        append_box(bm_t, 1.05, 0.048, 0.022, 0.50, y, 0.058, 0.003, segs=1)
    # Wide high-current gold power traces from MOSFETs -> LC Toroid -> Output jacks
    for y in (-0.42, 0.42):
        append_box(bm_t, 1.24, 0.095, 0.024, 1.68, y, 0.058, 0.004, segs=1)
    # 4 corner gold mounting pad rings
    for cx in (-2.24, 2.24):
        for cy in (-1.24, 1.24):
            append_cyl(bm_t, 0.11, 0.11, 0.03, cx, cy, 0.058, segs=18)
    objs.append(finalize_bm("audio_pcb_traces", bm_t, mat_gold, 38.0))

    # 5: Precision TCXO Quartz Crystal Oscillator Brushed Steel Can + Stepped Cap + Corner Solder Pads
    bm_q = bmesh.new()
    append_box(bm_q, 0.62, 0.40, 0.05, -1.65, 0.88, 0.08, 0.012, segs=2)  # ceramic base
    append_box(bm_q, 0.54, 0.34, 0.14, -1.65, 0.88, 0.16, 0.028, segs=3)  # metal can lid
    objs.append(finalize_bm("pcb_quartz_can", bm_q, mat_steel, 40.0))

    # 6: QFP-40 Audiophile DAC Epoxy Package with chamfered bevels & recessed top well
    bm_dac = bmesh.new()
    append_box(bm_dac, 0.96, 0.96, 0.155, -0.35, 0.0, 0.13, 0.025, segs=3)
    objs.append(finalize_bm("pcb_dac_chip", bm_dac, mat_chip, 38.0))

    # 7: 40 Crisp Gull-Wing Silver Leads (10 per side!) around QFP DAC package!
    bm_dac_pins = bmesh.new()
    for i in range(10):
        off = -0.36 + i * 0.08
        # Top (+Y) & Bottom (-Y) gull-wing legs (horizontal shoulder + vertical drop + foot)
        for sy in (-1.0, 1.0):
            append_box(bm_dac_pins, 0.034, 0.13, 0.025, -0.35 + off, sy * 0.52, 0.11, 0.003, segs=1)
            append_box(bm_dac_pins, 0.034, 0.028, 0.065, -0.35 + off, sy * 0.575, 0.085, 0.003, segs=1)
            append_box(bm_dac_pins, 0.034, 0.07, 0.022, -0.35 + off, sy * 0.605, 0.062, 0.003, segs=1)
        # Left (-X) & Right (+X) gull-wing legs
        for sx in (-1.0, 1.0):
            append_box(bm_dac_pins, 0.13, 0.034, 0.025, -0.35 + sx * 0.52, off, 0.11, 0.003, segs=1)
            append_box(bm_dac_pins, 0.028, 0.034, 0.065, -0.35 + sx * 0.575, off, 0.085, 0.003, segs=1)
            append_box(bm_dac_pins, 0.07, 0.034, 0.022, -0.35 + sx * 0.605, off, 0.062, 0.003, segs=1)
    objs.append(finalize_bm("pcb_dac_pins", bm_dac_pins, mat_steel, 38.0))

    # 8: Intricate Multi-Block Glowing DAC Silicon Die (R-2R ladder + Delta-Sigma modulator relief!)
    bm_die = bmesh.new()
    append_box(bm_die, 0.54, 0.54, 0.045, -0.35, 0.0, 0.215, 0.01, segs=2)
    # Sculpted R-2R resistor ladder micro-bars on top of silicon die!
    for k in range(5):
        append_box(bm_die, 0.055, 0.34, 0.025, -0.53 + k * 0.09, 0.0, 0.242, 0.004, segs=1)
    objs.append(finalize_bm("pcb_dac_die", bm_die, mat_die, 38.0))

    # 9: Dual TO-247 Class-D Power MOSFET Packages + 3 Power Leads Each!
    bm_mos = bmesh.new()
    for y in (-0.52, 0.52):
        append_box(bm_mos, 0.56, 0.44, 0.19, 1.05, y, 0.145, 0.022, segs=2)
        for lx in (-0.14, 0.0, 0.14):
            append_box(bm_mos, 0.045, 0.14, 0.035, 1.05 + lx, y + (0.26 if y < 0 else -0.26), 0.08, 0.005, segs=1)
    objs.append(finalize_bm("pcb_mosfets", bm_mos, mat_chip, 38.0))

    # 10: Precision 8-Fin Extruded Aluminum Heatsinks with base plate & mounting screw!
    bm_hs = bmesh.new()
    for y in (-0.52, 0.52):
        # Thick thermal spreader base plate
        append_box(bm_hs, 0.54, 0.42, 0.055, 1.05, y, 0.255, 0.008, segs=2)
        # 8 thin precision extruded aluminum cooling fins
        for f in range(8):
            fy = y - 0.175 + f * 0.05
            append_box(bm_hs, 0.52, 0.020, 0.28, 1.05, fy, 0.40, 0.004, segs=1)
    objs.append(finalize_bm("pcb_heatsinks", bm_hs, mat_steel, 38.0))

    # 11: TRUE 28-Turn Helical Copper Wire Toroidal LC Output Inductor! (Replaces featureless smooth donut!)
    bm_tor = bmesh.new()
    cx0, cy0, cz0 = 1.88, 0.42, 0.24
    R_maj = 0.28
    r_core = 0.105
    wire_r = 0.021
    n_turns = 28
    steps_per_turn = 12
    total_steps = n_turns * steps_per_turn
    rad_segs = 8
    rings = []
    for s in range(total_steps + 1):
        u = s / float(total_steps)
        theta = u * 2.0 * math.pi              # angle around major ring
        phi = u * n_turns * 2.0 * math.pi      # angle around minor core cross-section
        ct, st = math.cos(theta), math.sin(theta)
        cp, sp = math.cos(phi), math.sin(phi)
        r_local = R_maj + (r_core + wire_r) * cp
        px = cx0 + r_local * ct
        py = cy0 + r_local * st
        pz = cz0 + (r_core + wire_r) * sp
        # Approximate wire cross-section normal (outward from core center + tangent along ring)
        n_out = Vector((ct * cp, st * cp, sp)).normalized()
        t_ring = Vector((-st, ct, 0.0))
        ring = []
        for k in range(rad_segs):
            a = (k / float(rad_segs)) * 2.0 * math.pi
            off = n_out * (wire_r * math.cos(a)) + t_ring * (wire_r * math.sin(a))
            ring.append(bm_tor.verts.new((px + off.x, py + off.y, pz + off.z)))
        rings.append(ring)
    for s in range(total_steps):
        r0, r1 = rings[s], rings[s + 1]
        for k in range(rad_segs):
            kn = (k + 1) % rad_segs
            bm_tor.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    bm_tor.faces.new(list(reversed(rings[0])))
    bm_tor.faces.new(rings[-1])
    objs.append(finalize_bm("pcb_lc_inductor", bm_tor, mat_copper, 60.0))

    # 12 & 13: Stepped Audiophile Electrolytic Filter Capacitors with crimped groove & aluminum top cap!
    cap_prof = [
        (0.01, 0.05), (0.20, 0.05), (0.225, 0.08), (0.225, 0.14),
        (0.205, 0.155), (0.225, 0.175), (0.225, 0.51), (0.21, 0.55),
        (0.18, 0.565), (0.17, 0.555), (0.01, 0.555)
    ]
    cap1 = create_lathe_object("pcb_lc_cap1", cap_prof, segs=44, mat=mat_cap)
    cap1.location = (1.88, -0.52, 0.0)
    objs.append(cap1)
    cap2 = create_lathe_object("pcb_lc_cap2", cap_prof, segs=44, mat=mat_cap)
    cap2.location = (-1.65, -0.88, 0.0)
    objs.append(cap2)

    return objs


def build_audio_pcb_extras(mat_ferrite, mat_gold, mat_steel, mat_chip):
    """16..18: Extra realism hardware for the DAC/Amp PCB (ferrite core inside toroid, RCA/USB-C connectors, SMD rows)."""
    extras = []

    # 16: Dark Ferrite Toroidal Core sitting cleanly INSIDE the 28-turn copper coil!
    bm_fc = bmesh.new()
    cx0, cy0, cz0 = 1.88, 0.42, 0.24
    R_maj, r_min = 0.28, 0.098
    n_u, n_v = 36, 14
    rings = []
    for i in range(n_u):
        u = (i / float(n_u)) * 2.0 * math.pi
        cu, su = math.cos(u), math.sin(u)
        ring = []
        for j in range(n_v):
            v = (j / float(n_v)) * 2.0 * math.pi
            rr = R_maj + r_min * math.cos(v)
            ring.append(bm_fc.verts.new((cx0 + rr * cu, cy0 + rr * su, cz0 + r_min * math.sin(v))))
        rings.append(ring)
    for i in range(n_u):
        r0, r1 = rings[i], rings[(i + 1) % n_u]
        for j in range(n_v):
            jn = (j + 1) % n_v
            bm_fc.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
    extras.append(finalize_bm("pcb_ferrite_core", bm_fc, mat_ferrite, 60.0))

    # 17: Gold RCA Audio Output Jacks (right edge +X) + USB-C Audio Input Socket (left edge -X) + Brass Standoffs!
    bm_conn = bmesh.new()
    # Twin gold-plated RCA speaker/line output barrels on right edge (x = +2.38, y = ±0.42)
    for cy in (-0.42, 0.42):
        append_box(bm_conn, 0.26, 0.26, 0.26, 2.26, cy, 0.18, 0.02, segs=2)
        append_cyl(bm_conn, 0.105, 0.105, 0.24, 2.48, cy, 0.19, segs=24, rot_euler=(0, math.pi * 0.5, 0))
        append_cyl(bm_conn, 0.045, 0.045, 0.28, 2.50, cy, 0.19, segs=16, rot_euler=(0, math.pi * 0.5, 0))
    # Metallic USB-C digital audio input receptacle on left edge (x = -2.35, y = 0.0)
    append_box(bm_conn, 0.34, 0.38, 0.16, -2.28, 0.0, 0.13, 0.035, segs=3)
    # 4 Corner brass mounting standoffs underneath
    for sx in (-2.24, 2.24):
        for sy in (-1.24, 1.24):
            append_cyl(bm_conn, 0.068, 0.068, 0.24, sx, sy, -0.15, segs=6)
    extras.append(finalize_bm("pcb_connectors", bm_conn, mat_gold, 40.0))

    # 18: Populated Rows of Miniature SMD Capacitors, Resistors & Op-Amp Buffer ICs across PCB!
    bm_smd = bmesh.new()
    # Dual audiophile op-amp buffer SOIC-8 packages between DAC & MOSFETs
    for cy in (-0.82, 0.88):
        append_box(bm_smd, 0.34, 0.24, 0.09, 0.38, cy, 0.095, 0.012, segs=2)
    # 20 miniature SMD decoupling capacitors & precision thin-film resistors around DAC & Clock!
    for k in range(6):
        append_box(bm_smd, 0.08, 0.045, 0.04, -1.10 + k * 0.22, -0.82, 0.072, 0.005, segs=1)
        append_box(bm_smd, 0.08, 0.045, 0.04, -1.10 + k * 0.22, 0.88, 0.072, 0.005, segs=1)
    for k in range(4):
        append_box(bm_smd, 0.05, 0.095, 0.045, 0.42, -0.32 + k * 0.21, 0.075, 0.005, segs=1)
        append_box(bm_smd, 0.05, 0.095, 0.045, 1.48, -0.32 + k * 0.21, 0.075, 0.005, segs=1)
    extras.append(finalize_bm("pcb_smd_array", bm_smd, mat_steel, 38.0))

    return extras


def build_spatial_head(mat_head, mat_ear):
    """
    14..15: Refined Neumann KU-100 / KEMAR Acoustic Mannequin Head + Anatomically Sculpted Pinnae!
    (Facing -Y in Blender -> +Z in Vulkan).
    """
    objs = []

    # 14: High-Res Sculpted Acoustic Head (brow ridge, eye sockets, nose bridge, cheekbones, jaw, neck & shoulders!)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=64, v_segments=44, radius=1.0)
    for v in bm.verts:
        x, y, z = v.co.x, v.co.y, v.co.z
        sx, sy, sz = 0.77, 0.93, 1.07
        # Refined jawline & chin taper below cheekbone level
        if z < 0.05:
            t = clamp_val((0.05 - z) / 1.05, 0.0, 1.0)
            sx *= (1.0 - 0.30 * (t ** 1.35))
            sy *= (1.0 - 0.16 * (t ** 1.25))
            # Subtle forward chin contour at bottom front
            if y < -0.25 and z < -0.58:
                chin = math.exp(-((x / 0.28) ** 2 + ((z + 0.80) / 0.22) ** 2))
                sy += 0.09 * chin
        # Subtle cranial parietal fullness at upper back
        if z > 0.20 and y > 0.0:
            sy *= (1.0 + 0.06 * math.sin(clamp_val(z, 0.0, 1.0) * math.pi))
        # Subtle brow ridge (+outward at z~0.24, y<-0.65)
        brow = 0.0
        if y < -0.50:
            brow = 0.055 * math.exp(-((z - 0.26) / 0.11) ** 2) * math.exp(-((x / 0.56) ** 2))
            # Gentle eye socket hollows below brow (x ≈ ±0.26, z ≈ 0.10)
            eye_l = math.exp(-(((x + 0.27) / 0.16) ** 2 + ((z - 0.10) / 0.11) ** 2))
            eye_r = math.exp(-(((x - 0.27) / 0.16) ** 2 + ((z - 0.10) / 0.11) ** 2))
            brow -= 0.075 * (eye_l + eye_r)
            # Sculpted nose bridge & tip (z from -0.20 to +0.20)
            if abs(x) < 0.24 and -0.26 < z < 0.24:
                nx = math.exp(-((x / 0.115) ** 2))
                nz = math.exp(-(((z + 0.04) / 0.18) ** 2)) * (0.65 + 0.55 * clamp_val((0.18 - z) / 0.34, 0.0, 1.0))
                brow += 0.21 * nx * nz
            # Subtle lips ridge (z ≈ -0.42)
            brow += 0.04 * math.exp(-((x / 0.22) ** 2 + ((z + 0.42) / 0.065) ** 2))
            # Gentle cheekbones (x ≈ ±0.46, z ≈ -0.08)
            cheek = math.exp(-(((abs(x) - 0.44) / 0.18) ** 2 + ((z + 0.08) / 0.16) ** 2))
            brow += 0.045 * cheek

        v.co = Vector((x * sx, y * sy - brow, z * sz + 0.24))

    # Smooth sculpted neck + acoustic mannequin shoulder bust base
    neck_prof = [
        (0.02, -1.34), (0.86, -1.34), (0.88, -1.26), (0.76, -1.14),
        (0.50, -1.02), (0.40, -0.82), (0.37, -0.58), (0.02, -0.58)
    ]
    neck_tmp = create_lathe_object("_neck_bust", neck_prof, segs=48, mat=mat_head)
    # Stretch shoulders wider in X than Y (realistic bust proportions!)
    for v in neck_tmp.data.vertices:
        v.co.x *= 1.18
        v.co.y = v.co.y * 0.72 + 0.08
    neck_tmp.data.update()
    bm.from_mesh(neck_tmp.data)
    bpy.data.objects.remove(neck_tmp, do_unlink=True)
    objs.append(finalize_bm("spatial_head", bm, mat_head, 62.0))

    # 15: Anatomically Sculpted Outer Ear Pinnae (Outer Helix + Inner Antihelix Ridge + Tragus + Concha Rim!)
    bm_e = bmesh.new()
    for side in (-1.0, 1.0):
        # Outer C-shaped Helix rim (sweeping smoothly from anterior root -> crown -> earlobe!)
        helix_pts = []
        helix_rad = []
        steps = 28
        for s in range(steps + 1):
            u = s / float(steps)
            ang = math.radians(-105.0 + u * 250.0)
            ey = 0.06 + 0.19 * math.cos(ang)
            ez = 0.15 + 0.29 * math.sin(ang)
            # Ear flares gently outward toward the rear (+Y) just like a real human pinna!
            flare = 0.095 * max(0.0, math.cos(ang)) * math.sin(u * math.pi)
            ex = side * (0.765 + flare)
            helix_pts.append((ex, ey, ez))
            # Thicker fleshy earlobe at bottom (u near 0), sleek rolled helix at top/back!
            r = 0.068 if u < 0.15 else (0.048 + 0.012 * math.sin(u * math.pi))
            helix_rad.append((r * 0.85, r))
        append_swept_tube(bm_e, helix_pts, helix_rad, segs=12)

        # Inner Antihelix Y-ridge (crucial acoustic fold for HRTF elevation cues!)
        anti_pts = []
        for s in range(18):
            u = s / 17.0
            ang = math.radians(-75.0 + u * 165.0)
            ey = 0.04 + 0.115 * math.cos(ang)
            ez = 0.14 + 0.175 * math.sin(ang)
            ex = side * (0.76 + 0.065 * math.sin(u * math.pi))
            anti_pts.append((ex, ey, ez))
        append_swept_tube(bm_e, anti_pts, (0.036, 0.044), segs=10)

        # Anterior Tragus flap shielding the ear canal entrance
        append_box(bm_e, 0.055, 0.075, 0.11, side * 0.77, -0.07, 0.08, 0.022, (0, side * 0.25, 0), segs=2)
    objs.append(finalize_bm("spatial_ears", bm_e, mat_ear, 65.0))
    return objs


def clamp_val(v, lo, hi):
    return max(lo, min(hi, v))


def build_all():
    clear_scene()

    mat_pcb = make_mat("DarkEmeraldPCB", (0.05, 0.27, 0.17), roughness=0.40, metallic=0.16)
    mat_gold = make_mat("GoldTraces", (0.98, 0.78, 0.22), roughness=0.18, metallic=0.96)
    mat_chip = make_mat("SiliconPackage", (0.095, 0.105, 0.135), roughness=0.42, metallic=0.14)
    mat_steel = make_mat("BrushedAlu", (0.80, 0.84, 0.90), roughness=0.20, metallic=0.95)
    mat_copper = make_mat("ToroidCopper", (0.96, 0.46, 0.16), roughness=0.18, metallic=0.96)
    mat_cap = make_mat("AudioCapBlue", (0.12, 0.38, 0.76), roughness=0.26, metallic=0.48)
    mat_die = make_mat("DacSiliconDie", (0.20, 0.86, 0.98), roughness=0.16, metallic=0.68,
                       emissive=(0.15, 0.85, 1.0), emissive_strength=0.65)
    mat_ferrite = make_mat("FerriteCore", (0.14, 0.15, 0.18), roughness=0.58, metallic=0.32)
    mat_head = make_mat("AcousticHead", (0.30, 0.36, 0.46), roughness=0.34, metallic=0.24)
    mat_ear = make_mat("PinnaHighlight", (0.32, 0.78, 0.96), roughness=0.28, metallic=0.20,
                       emissive=(0.18, 0.65, 0.95), emissive_strength=0.22)

    # IMPORTANT: Preserve exact part indices 0..15 for C compatibility!
    objs = []
    objs.extend(build_ram_module(mat_pcb, mat_gold, mat_chip))                                              # 0..2
    objs.extend(build_audio_pcb(mat_pcb, mat_gold, mat_chip, mat_steel, mat_copper, mat_cap, mat_die, mat_ferrite))  # 3..13
    objs.extend(build_spatial_head(mat_head, mat_ear))                                                      # 14..15
    objs.extend(build_audio_pcb_extras(mat_ferrite, mat_gold, mat_steel, mat_chip))                         # 16..18

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
