"""
Build ultra-detailed Electronics & Spatial Head Pack in Blender 4.0:
  - RAM DIMM Stick (beveled PCB, gold edge fingers, 8 DRAM chips)
  - Audio DAC & Class-D Amplifier Studio PCB:
      * Dark matte-emerald motherboard with gold mounting pads
      * Stainless steel Quartz Crystal Oscillator can + I2S gold bus traces
      * QFN DAC chip package + removable lid revealing silicon die & R-2R resistors
      * Dual Class-D Power MOSFETs with aluminum heatsinks
      * Toroidal LC output filter inductor (copper windings on ferrite core) & electrolytic caps
  - Stylized Acoustic 3D Head with sculpted Pinna (Outer Ears) for Spatial Audio / HRTF
Outputs:
  - videos/how-speakers-work/blender_models/electronics_pack.blend
  - videos/how-speakers-work/assets/electronics_pack.bmesh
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
BLEND_OUT = BASE_DIR / "blender_models" / "electronics_pack.blend"
BMESH_OUT = BASE_DIR / "assets" / "electronics_pack.bmesh"


def append_box(bm, sx, sy, sz, cx, cy, cz, bw=0.012, rot_euler=None):
    sub = bmesh.new()
    bmesh.ops.create_cube(sub, size=1.0)
    bmesh.ops.scale(sub, vec=Vector((sx, sy, sz)), verts=sub.verts)
    if bw > 0:
        bmesh.ops.bevel(sub, geom=sub.edges[:], offset=bw, segments=2, affect='EDGES', clamp_overlap=True)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Matrix.Euler(rot_euler, 'XYZ'), verts=sub.verts)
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


def build_ram_module(mat_pcb, mat_gold, mat_chip):
    objs = []
    bm_pcb = bmesh.new()
    append_box(bm_pcb, 4.4, 0.08, 1.15, 0, 0, 0, 0.015)
    objs.append(finalize_bm("ram_pcb", bm_pcb, mat_pcb))

    # Gold contact fingers along bottom edge
    bm_pins = bmesh.new()
    for i in range(28):
        x = -2.02 + i * 0.149
        if abs(x - 0.15) < 0.09:
            continue  # key notch
        append_box(bm_pins, 0.085, 0.10, 0.22, x, 0, -0.50, 0.004)
    objs.append(finalize_bm("ram_gold_pins", bm_pins, mat_gold))

    # 8 DRAM IC chips mounted on PCB
    bm_chips = bmesh.new()
    for i in range(8):
        x = -1.75 + i * 0.50
        append_box(bm_chips, 0.36, 0.14, 0.52, x, 0.04, 0.12, 0.012)
    objs.append(finalize_bm("ram_chips", bm_chips, mat_chip))
    return objs


def build_audio_pcb(mat_pcb, mat_gold, mat_chip, mat_steel, mat_copper, mat_cap, mat_die):
    """High-detail Audio DAC + Class-D Amp PCB lying flat on XY plane (normal +Z in Blender -> +Y in Vulkan)."""
    objs = []

    # Main PCB board
    bm_b = bmesh.new()
    append_box(bm_b, 4.8, 2.8, 0.10, 0, 0, 0, 0.02)
    objs.append(finalize_bm("audio_pcb_board", bm_b, mat_pcb))

    # Gold I2S bus traces (3 parallel traces from left connector to DAC) + output traces
    bm_t = bmesh.new()
    for k, y in enumerate([-0.35, 0.0, 0.35]):
        append_box(bm_t, 1.55, 0.055, 0.025, -1.45, y, 0.058, 0.004)
    # DAC -> Amp traces
    for y in [-0.22, 0.22]:
        append_box(bm_t, 1.10, 0.065, 0.025, 0.55, y, 0.058, 0.004)
    # Amp -> LC Filter -> Output
    for y in [-0.30, 0.30]:
        append_box(bm_t, 1.15, 0.09, 0.025, 1.65, y, 0.058, 0.004)
    objs.append(finalize_bm("audio_pcb_traces", bm_t, mat_gold))

    # Quartz Crystal Oscillator metal can (at x=-1.65, y=0.88)
    bm_q = bmesh.new()
    append_box(bm_q, 0.56, 0.36, 0.18, -1.65, 0.88, 0.14, 0.03)
    objs.append(finalize_bm("pcb_quartz_can", bm_q, mat_steel))

    # QFN DAC Package (x=-0.35, y=0.0) with pins & inner glowing silicon die
    bm_dac = bmesh.new()
    append_box(bm_dac, 0.92, 0.92, 0.16, -0.35, 0.0, 0.13, 0.02)
    objs.append(finalize_bm("pcb_dac_chip", bm_dac, mat_chip))

    bm_dac_pins = bmesh.new()
    for i in range(6):
        off = -0.35 + i * 0.14
        append_box(bm_dac_pins, 0.055, 0.16, 0.05, -0.35 + off, 0.50, 0.08, 0.005)
        append_box(bm_dac_pins, 0.055, 0.16, 0.05, -0.35 + off, -0.50, 0.08, 0.005)
        append_box(bm_dac_pins, 0.16, 0.055, 0.05, -0.85, off, 0.08, 0.005)
        append_box(bm_dac_pins, 0.16, 0.055, 0.05, 0.15, off, 0.08, 0.005)
    objs.append(finalize_bm("pcb_dac_pins", bm_dac_pins, mat_steel))

    bm_die = bmesh.new()
    append_box(bm_die, 0.48, 0.48, 0.06, -0.35, 0.0, 0.22, 0.008)
    objs.append(finalize_bm("pcb_dac_die", bm_die, mat_die))

    # Dual Class-D Power MOSFETs (at x=1.05, y=±0.48) with finned aluminum heatsinks
    bm_mos = bmesh.new()
    for y in [-0.52, 0.52]:
        append_box(bm_mos, 0.52, 0.42, 0.18, 1.05, y, 0.14, 0.02)
    objs.append(finalize_bm("pcb_mosfets", bm_mos, mat_chip))

    bm_hs = bmesh.new()
    for y in [-0.52, 0.52]:
        for f in range(4):
            append_box(bm_hs, 0.46, 0.045, 0.26, 1.05, y - 0.135 + f * 0.09, 0.34, 0.006)
    objs.append(finalize_bm("pcb_heatsinks", bm_hs, mat_steel))

    # Toroidal Copper LC Output Inductor (at x=1.88, y=0.38)
    bm_tor = bmesh.new()
    R_maj, r_min = 0.28, 0.11
    n_u, n_v = 40, 16
    rings = []
    for i in range(n_u):
        u = (i / float(n_u)) * 2.0 * math.pi
        cu, su = math.cos(u), math.sin(u)
        ring = []
        for j in range(n_v):
            v = (j / float(n_v)) * 2.0 * math.pi
            rr = R_maj + r_min * math.cos(v)
            ring.append(bm_tor.verts.new((1.88 + rr * cu, 0.42 + rr * su, 0.22 + r_min * math.sin(v))))
        rings.append(ring)
    for i in range(n_u):
        r0, r1 = rings[i], rings[(i + 1) % n_u]
        for j in range(n_v):
            jn = (j + 1) % n_v
            bm_tor.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
    objs.append(finalize_bm("pcb_lc_inductor", bm_tor, mat_copper, 60.0))

    # Electrolytic Filter Capacitors (x=1.88, y=-0.52 and x=-1.65, y=-0.88)
    cap_prof = [(0.01, 0.05), (0.20, 0.05), (0.22, 0.08), (0.22, 0.52), (0.20, 0.56), (0.01, 0.56)]
    cap1 = create_lathe_object("pcb_lc_cap1", cap_prof, segs=32, mat=mat_cap)
    cap1.location = (1.88, -0.52, 0.0)
    objs.append(cap1)
    cap2 = create_lathe_object("pcb_lc_cap2", cap_prof, segs=32, mat=mat_cap)
    cap2.location = (-1.65, -0.88, 0.0)
    objs.append(cap2)

    return objs


def build_spatial_head(mat_head, mat_ear):
    """Stylized acoustic mannequin head + sculpted outer ear pinnae (facing -Y in Blender -> +Z in Vulkan)."""
    objs = []

    # Sculpted mannequin cranium + jaw + neck via subdivided deformed sphere/lathe
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=48, v_segments=32, radius=1.0)
    for v in bm.verts:
        x, y, z = v.co.x, v.co.y, v.co.z
        # Slightly narrower side-to-side, taller head, subtle jaw taper at bottom
        sx = 0.78
        sy = 0.92
        sz = 1.05
        if z < 0.0:
            t = abs(z)
            sx *= (1.0 - 0.24 * t)
            sy *= (1.0 - 0.14 * t)
        # Subtle nose bridge protrusion at front (-Y)
        nose = 0.0
        if y < -0.55 and abs(x) < 0.22 and -0.22 < z < 0.22:
            nx = max(0.0, 1.0 - (x / 0.20) ** 2)
            nz = max(0.0, 1.0 - ((z + 0.02) / 0.22) ** 2)
            nose = 0.18 * nx * nz
        v.co = Vector((x * sx, y * sy - nose, z * sz + 0.22))
    # Add smooth cylindrical neck base
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=True, segments=32, radius1=0.46, radius2=0.38, depth=0.68)
    bmesh.ops.translate(sub, vec=Vector((0, 0.06, -0.92)), verts=sub.verts)
    me = bpy.data.meshes.new("_neck")
    sub.to_mesh(me)
    sub.free()
    bm.from_mesh(me)
    bpy.data.meshes.remove(me)
    objs.append(finalize_bm("spatial_head", bm, mat_head, 60.0))

    # Sculpted Left & Right Pinna (Outer Ears with C-curve ridge!)
    bm_e = bmesh.new()
    for side in (-1.0, 1.0):
        steps = 20
        rings = []
        r_tube = 0.068
        for s in range(steps + 1):
            u = s / float(steps)
            ang = math.radians(-115 + u * 235)
            # C-shaped ear helix on YZ plane at x = side * 0.78
            ey = 0.06 + 0.18 * math.cos(ang)
            ez = 0.16 + 0.26 * math.sin(ang)
            ex = side * (0.78 + 0.05 * math.sin(math.pi * u))
            ring = []
            for k in range(12):
                phi = (k / 12.0) * 2.0 * math.pi
                ring.append(bm_e.verts.new((
                    ex + side * r_tube * 0.75 * math.cos(phi),
                    ey + r_tube * math.sin(phi) * math.cos(ang),
                    ez + r_tube * math.sin(phi) * math.sin(ang),
                )))
            rings.append(ring)
        for s in range(steps):
            r0, r1 = rings[s], rings[s + 1]
            for k in range(12):
                kn = (k + 1) % 12
                bm_e.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
        bm_e.faces.new(list(reversed(rings[0])))
        bm_e.faces.new(rings[-1])
    objs.append(finalize_bm("spatial_ears", bm_e, mat_ear, 60.0))
    return objs


def build_all():
    clear_scene()

    mat_pcb = make_mat("DarkEmeraldPCB", (0.06, 0.28, 0.18), roughness=0.42, metallic=0.14)
    mat_gold = make_mat("GoldTraces", (0.98, 0.78, 0.24), roughness=0.20, metallic=0.96)
    mat_chip = make_mat("SiliconPackage", (0.10, 0.11, 0.14), roughness=0.45, metallic=0.12)
    mat_steel = make_mat("BrushedAlu", (0.78, 0.82, 0.88), roughness=0.22, metallic=0.94)
    mat_copper = make_mat("ToroidCopper", (0.95, 0.46, 0.16), roughness=0.20, metallic=0.96)
    mat_cap = make_mat("AudioCapBlue", (0.14, 0.42, 0.78), roughness=0.30, metallic=0.35)
    mat_die = make_mat("DacSiliconDie", (0.20, 0.86, 0.98), roughness=0.18, metallic=0.65,
                       emissive=(0.15, 0.85, 1.0), emissive_strength=0.65)
    mat_head = make_mat("AcousticHead", (0.28, 0.34, 0.44), roughness=0.36, metallic=0.22)
    mat_ear = make_mat("PinnaHighlight", (0.32, 0.78, 0.96), roughness=0.30, metallic=0.18,
                       emissive=(0.18, 0.65, 0.95), emissive_strength=0.22)

    objs = []
    objs.extend(build_ram_module(mat_pcb, mat_gold, mat_chip))
    objs.extend(build_audio_pcb(mat_pcb, mat_gold, mat_chip, mat_steel, mat_copper, mat_cap, mat_die))
    objs.extend(build_spatial_head(mat_head, mat_ear))

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
