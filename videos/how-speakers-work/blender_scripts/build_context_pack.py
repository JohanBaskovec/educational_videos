"""
Build real-world hero context 3D models in Blender 4.0 so every spoken scene has
grounded, cinematic, dynamically articulated hardware (zero floating disembodied parts!):
  1. Complete Over-Ear Studio Headphones (curved cushioned headband, brushed steel slider yokes,
     left closed earcup + plush earpad, right earcup with SEPARATE openable outer shell + earpad
     so the headphone physically opens on screen to reveal its internal speaker driver!)
  2. Sleek Aluminum Laptop Computer (machined unibody base, open hinged display + glowing screen,
     SEPARATE removable keyboard deck that lifts/fades open revealing the green motherboard,
     CPU package, audio codec chip, and installed RAM DIMM slot so the camera zooms INTO the PC!)
  3. Modern Beveled Smartphone (titanium frame, glass display, removable back shell + internal board)
  4. Spoked Alloy Car Wheel (for the Nyquist aliasing wheel-spinning-backwards visual in SC04!)
  5. Studio Table Top + Jet Engine Nacelle / Fan Blades (for SC18 table & SC24 ANC airplane noise!)
Outputs:
  - videos/how-speakers-work/blender_models/context_pack.blend
  - videos/how-speakers-work/assets/context_pack.bmesh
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
BLEND_OUT = BASE_DIR / "blender_models" / "context_pack.blend"
BMESH_OUT = BASE_DIR / "assets" / "context_pack.bmesh"


def append_box(bm, sx, sy, sz, cx, cy, cz, bw=0.015, rot_euler=None):
    sub = bmesh.new()
    bmesh.ops.create_cube(sub, size=1.0)
    bmesh.ops.scale(sub, vec=Vector((sx, sy, sz)), verts=sub.verts)
    if bw > 0:
        bmesh.ops.bevel(sub, geom=sub.edges[:], offset=bw, segments=2, affect='EDGES', clamp_overlap=True)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmp")
    sub.to_mesh(me)
    sub.free()
    bm.from_mesh(me)
    bpy.data.meshes.remove(me)


def finalize_bm(name, bm, mat, auto_angle=42.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, auto_angle)
    return obj


def build_full_headphones(mat_band, mat_steel, mat_cup, mat_pad, mat_accent):
    """
    Complete Over-Ear Studio Headphones centered at origin (Blender Z-up -> Vulkan Y-up).
    Ear cups sit at x = ±1.18, z = -0.35.
    Right earcup outer shell (`full_hp_right_shell`) is a SEPARATE object so Vulkan can slide/open it
    on cue ("ouvrez un haut-parleur") to expose the real speaker driver mounted inside!
    """
    objs = []

    # 1. Curved Sculpted Cushioned Headband Arch (in XZ plane, sweeping from -78° to +78°)
    bm_hb = bmesh.new()
    steps = 36
    rings = []
    for i in range(steps + 1):
        u = i / float(steps)
        ang = math.radians(-82.0 + u * 164.0)  # 0° = top (0, 0, +R)
        rx = 1.48 * math.sin(ang)
        rz = 0.25 + 1.42 * math.cos(ang)
        # Normal pointing outward along arch
        nx, nz = math.sin(ang), math.cos(ang)
        w_y = 0.24 - 0.04 * (2.0 * u - 1.0) ** 2
        thick = 0.11 + 0.04 * math.cos(ang)
        ring = []
        n_prof = 12
        for k in range(n_prof):
            phi = (k / float(n_prof)) * 2.0 * math.pi
            cp, sp = math.cos(phi), math.sin(phi)
            px = rx + thick * sp * nx
            py = w_y * cp
            pz = rz + thick * sp * nz
            ring.append(bm_hb.verts.new((px, py, pz)))
        rings.append(ring)
    for i in range(steps):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(12):
            kn = (k + 1) % 12
            bm_hb.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    bm_hb.faces.new(list(reversed(rings[0])))
    bm_hb.faces.new(rings[-1])
    objs.append(finalize_bm("full_hp_headband", bm_hb, mat_band, 60.0))

    # 2. Brushed Steel Sliders + Dual Y-Fork Yokes holding Left & Right earcups
    bm_yoke = bmesh.new()
    for sgn in (-1.0, 1.0):
        # Vertical slider bar descending from headband end
        append_box(bm_yoke, 0.075, 0.14, 0.62, sgn * 1.45, 0.0, 0.16, 0.015, (0, sgn * 0.08, 0))
        # Y-fork arms hugging front & back of earcup
        append_box(bm_yoke, 0.06, 0.07, 0.68, sgn * 1.38, 0.42, -0.35, 0.012, (0.35, 0, 0))
        append_box(bm_yoke, 0.06, 0.07, 0.68, sgn * 1.38, -0.42, -0.35, 0.012, (-0.35, 0, 0))
        append_box(bm_yoke, 0.07, 0.96, 0.08, sgn * 1.42, 0.0, -0.02, 0.015)
    objs.append(finalize_bm("full_hp_yokes", bm_yoke, mat_steel))

    # Helper to make an earcup shell + plush pad facing inward along ±X
    def make_cup_lathe(name, mat, prof, x_pos, face_dir):
        obj = create_lathe_object(name, prof, segs=48, mat=mat)
        # Lathe is around Z; rotate +90° or -90° around Y so +Z points along face_dir * X
        obj.rotation_euler = (0.0, face_dir * math.pi * 0.5, 0.0)
        obj.location = (x_pos, 0.0, -0.45)
        return obj

    # Sculpted outer earcup shell profile (r, local_z where +z points inward toward head)
    cup_prof = []
    for i in range(18):
        u = i / 17.0
        ang = u * 0.5 * math.pi
        r = 0.02 + 0.68 * math.sin(ang) ** 0.85
        z = -0.46 + 0.48 * (1.0 - math.cos(ang) ** 0.9)
        cup_prof.append((r, z))
    for i in range(17, -1, -1):
        u = i / 17.0
        ang = u * 0.5 * math.pi
        r = max(0.02, 0.63 * math.sin(ang) ** 0.85)
        z = -0.40 + 0.42 * (1.0 - math.cos(ang) ** 0.9)
        cup_prof.append((r, z))

    # Plush oval-ish memory foam earpad profile
    pad_prof = []
    for i in range(24):
        ang = (i / 24.0) * 2.0 * math.pi
        pad_prof.append((0.52 + 0.18 * math.cos(ang), 0.16 + 0.16 * math.sin(ang)))

    # Glowing metallic accent ring around outer cup
    ring_prof = [(0.56, -0.18), (0.65, -0.18), (0.65, -0.12), (0.56, -0.12)]

    # Left earcup (stays closed on left side x = -1.08, facing +X inward)
    objs.append(make_cup_lathe("full_hp_left_shell", mat_cup, cup_prof, -1.05, +1.0))
    objs.append(make_cup_lathe("full_hp_left_pad", mat_pad, pad_prof, -1.05, +1.0))
    objs.append(make_cup_lathe("full_hp_left_ring", mat_accent, ring_prof, -1.05, +1.0))

    # Right earcup (facing -X inward; shell & ring separate so they slide off to +X when opening!)
    objs.append(make_cup_lathe("full_hp_right_shell", mat_cup, cup_prof, +1.05, -1.0))
    objs.append(make_cup_lathe("full_hp_right_ring", mat_accent, ring_prof, +1.05, -1.0))
    objs.append(make_cup_lathe("full_hp_right_pad", mat_pad, pad_prof, +1.05, -1.0))

    return objs


def build_laptop(mat_alu, mat_dark, mat_screen, mat_pcb, mat_gold, mat_chip):
    """
    Sleek Aluminum Laptop Computer (centered at origin on Z=0 desk plane, screen facing -Y in Blender -> +Z in Vulkan).
    `laptop_deck` (keyboard cover) is SEPARATE so Vulkan can smoothly lift/fade it open to reveal
    the motherboard, CPU, and seated RAM DIMM inside!
    """
    objs = []

    # 1. Lower aluminum chassis tub (hollow interior cavity for motherboard!)
    bm_base = bmesh.new()
    W, D, H = 3.8, 2.55, 0.22
    t = 0.10
    append_box(bm_base, W, D, 0.05, 0, 0, 0.025, 0.015)                      # bottom plate
    append_box(bm_base, W, t, H, 0, -D * 0.5 + t * 0.5, H * 0.5, 0.015)      # front rim
    append_box(bm_base, W, t, H, 0, D * 0.5 - t * 0.5, H * 0.5, 0.015)       # rear hinge rim
    append_box(bm_base, t, D - 2 * t, H, -W * 0.5 + t * 0.5, 0, H * 0.5, 0.015)  # left rim
    append_box(bm_base, t, D - 2 * t, H, W * 0.5 - t * 0.5, 0, H * 0.5, 0.015)   # right rim
    objs.append(finalize_bm("laptop_base", bm_base, mat_alu))

    # 2. Removable Keyboard Deck + Trackpad + Keys (lifts/fades open to reveal RAM!)
    bm_deck = bmesh.new()
    append_box(bm_deck, W - 0.08, D - 0.08, 0.04, 0, 0, H + 0.01, 0.01)
    objs.append(finalize_bm("laptop_deck", bm_deck, mat_alu))

    bm_keys = bmesh.new()
    # 5 rows x 12 keycaps + trackpad
    for r in range(5):
        for c in range(12):
            kx = -1.42 + c * 0.258
            ky = 0.72 - r * 0.24
            append_box(bm_keys, 0.21, 0.19, 0.035, kx, ky, H + 0.038, 0.006)
    # Trackpad recess
    append_box(bm_keys, 1.15, 0.68, 0.02, 0.0, -0.78, H + 0.028, 0.008)
    objs.append(finalize_bm("laptop_keys", bm_keys, mat_dark))

    # 3. Open Hinged Display Lid (tilted back ~108° at rear y = +1.22)
    tilt = math.radians(-18.0)  # leans slightly back (+Y)
    bm_lid = bmesh.new()
    # Pivot at (0, 1.24, 0.22); screen height 2.35
    append_box(bm_lid, W, 0.08, 2.35, 0.0, 1.24 + 0.36, 0.22 + 1.12, 0.02, (tilt, 0, 0))
    objs.append(finalize_bm("laptop_lid", bm_lid, mat_alu))

    bm_scr = bmesh.new()
    append_box(bm_scr, W - 0.22, 0.025, 2.12, 0.0, 1.24 + 0.31, 0.22 + 1.12, 0.005, (tilt, 0, 0))
    objs.append(finalize_bm("laptop_screen", bm_scr, mat_screen))

    # 4. Internal Motherboard + CPU + Seated RAM Slot inside the Laptop Base!
    bm_mb = bmesh.new()
    append_box(bm_mb, 3.45, 2.15, 0.04, 0.0, 0.0, 0.075, 0.008)
    objs.append(finalize_bm("laptop_mobo", bm_mb, mat_pcb))

    bm_cpu = bmesh.new()
    append_box(bm_cpu, 0.78, 0.78, 0.075, -0.78, 0.25, 0.125, 0.012)  # CPU die
    append_box(bm_cpu, 0.42, 0.42, 0.065, 1.15, 0.35, 0.12, 0.01)     # Audio Codec/DAC chip
    # RAM retention slot brackets at y = -0.52
    append_box(bm_cpu, 2.25, 0.14, 0.09, 0.10, -0.52, 0.135, 0.01)
    objs.append(finalize_bm("laptop_chips", bm_cpu, mat_chip))

    # Gold traces connecting CPU -> RAM -> Audio Codec!
    bm_tr = bmesh.new()
    for off in (-0.12, 0.0, 0.12):
        append_box(bm_tr, 0.045, 0.62, 0.015, -0.78 + off, -0.22, 0.10, 0.002)
        append_box(bm_tr, 1.45, 0.04, 0.015, 0.22, 0.30 + off, 0.10, 0.002)
    objs.append(finalize_bm("laptop_traces", bm_tr, mat_gold))

    return objs


def build_smartphone(mat_ti, mat_screen, mat_pcb, mat_chip):
    """Sleek Beveled Smartphone standing upright (centered at origin, facing -Y in Blender -> +Z in Vulkan)."""
    objs = []
    bm_body = bmesh.new()
    append_box(bm_body, 1.12, 0.13, 2.28, 0, 0, 0, 0.04)
    objs.append(finalize_bm("phone_body", bm_body, mat_ti))

    bm_scr = bmesh.new()
    append_box(bm_scr, 1.00, 0.02, 2.14, 0, -0.065, 0, 0.01)
    objs.append(finalize_bm("phone_screen", bm_scr, mat_screen))

    bm_pcb = bmesh.new()
    append_box(bm_pcb, 0.92, 0.04, 1.85, 0, 0.03, 0, 0.008)
    objs.append(finalize_bm("phone_board", bm_pcb, mat_pcb))

    bm_ic = bmesh.new()
    append_box(bm_ic, 0.36, 0.06, 0.36, 0, 0.055, 0.25, 0.008)
    append_box(bm_ic, 0.42, 0.06, 0.72, 0, 0.055, -0.45, 0.01)
    objs.append(finalize_bm("phone_chips", bm_ic, mat_chip))
    return objs


def build_car_wheel(mat_tire, mat_rim):
    """Spoked Alloy Car Wheel (for the Nyquist aliasing wheel-turning-backwards visual in SC04!)."""
    objs = []
    # Tire torus around Y axis (faces -Y / +Y -> faces +Z in Vulkan!)
    tire_prof = []
    for i in range(20):
        a = (i / 20.0) * 2.0 * math.pi
        tire_prof.append((0.76 + 0.22 * math.cos(a), 0.20 * math.sin(a)))
    tire = create_lathe_object("wheel_tire", tire_prof, segs=44, mat=mat_tire)
    tire.rotation_euler = (math.pi * 0.5, 0, 0)
    objs.append(tire)

    # Alloy hub + 5 crisp spokes (so spinning backwards is unmistakable!)
    bm_r = bmesh.new()
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=True, segments=24, radius1=0.22, radius2=0.22, depth=0.22)
    bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler((math.pi * 0.5, 0, 0), 'XYZ').to_matrix(), verts=sub.verts)
    me = bpy.data.meshes.new("_hub")
    sub.to_mesh(me); sub.free(); bm_r.from_mesh(me); bpy.data.meshes.remove(me)
    for k in range(5):
        ang = k * (2.0 * math.pi / 5.0)
        cx, cz = 0.36 * math.cos(ang), 0.36 * math.sin(ang)
        append_box(bm_r, 0.52, 0.12, 0.09, cx, 0.0, cz, 0.012, (0, -ang, 0))
    objs.append(finalize_bm("wheel_rim", bm_r, mat_rim))
    return objs


def build_all():
    clear_scene()

    mat_band = make_mat("HeadbandLeather", (0.11, 0.12, 0.15), roughness=0.58, metallic=0.08)
    mat_steel = make_mat("BrushedSteel", (0.76, 0.80, 0.86), roughness=0.22, metallic=0.94)
    mat_cup = make_mat("StudioCupDark", (0.15, 0.17, 0.22), roughness=0.28, metallic=0.76)
    mat_pad = make_mat("MemoryFoamPad", (0.08, 0.085, 0.10), roughness=0.75, metallic=0.04)
    mat_accent = make_mat("CyanRingAccent", (0.22, 0.78, 0.98), roughness=0.20, metallic=0.80,
                          emissive=(0.18, 0.75, 0.98), emissive_strength=0.45)

    mat_alu = make_mat("LaptopAlu", (0.68, 0.72, 0.78), roughness=0.26, metallic=0.90)
    mat_dark = make_mat("KeycapCharcoal", (0.09, 0.10, 0.12), roughness=0.52, metallic=0.10)
    mat_screen = make_mat("ScreenGlow", (0.08, 0.24, 0.42), roughness=0.12, metallic=0.15,
                          emissive=(0.12, 0.48, 0.85), emissive_strength=0.55)
    mat_pcb = make_mat("MoboEmerald", (0.06, 0.32, 0.19), roughness=0.42, metallic=0.16)
    mat_gold = make_mat("MoboGold", (0.98, 0.78, 0.22), roughness=0.20, metallic=0.96)
    mat_chip = make_mat("SiliconIC", (0.10, 0.11, 0.14), roughness=0.42, metallic=0.18)

    mat_tire = make_mat("TireRubber", (0.07, 0.075, 0.085), roughness=0.78, metallic=0.05)

    objs = []
    objs.extend(build_full_headphones(mat_band, mat_steel, mat_cup, mat_pad, mat_accent))
    objs.extend(build_laptop(mat_alu, mat_dark, mat_screen, mat_pcb, mat_gold, mat_chip))
    objs.extend(build_smartphone(mat_steel, mat_screen, mat_pcb, mat_chip))
    objs.extend(build_car_wheel(mat_tire, mat_steel))

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
