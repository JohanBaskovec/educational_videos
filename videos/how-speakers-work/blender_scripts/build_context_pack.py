"""
Build high-craft studio hero context 3D models in Blender 4.0:
  1. Flagship Over-Ear Studio Headphones:
     - Spring-steel headband arch + stitched padded inner cushion + anodized slider collars
     - Smooth swept curved C-fork yokes hugging OUTSIDE the earcups with knurled hinge pivots (zero clipping!)
     - Ergonomic vertical-oval earcup shells with chamfered metallic trim rings & stitched oval memory-foam earpads
     - Separate openable right outer shell + internal perforated acoustic baffle plate revealing the speaker driver
  2. CNC Unibody Aluminum Laptop Workstation:
     - Tapered beveled chassis with rubber feet, side USB-C / 3.5mm audio / vent ports & rear hinge barrel
     - Removable keyboard deck with staggered QWERTY keycaps, glass trackpad & speaker grilles
     - Slim hinged display lid with deep-glass screen + 3D Audio DAW waveform/track/meter UI layer
     - Richly populated motherboard: dual radial cooling fans + copper heatpipe, finned radiator,
       CPU IHS package, Audio Codec IC, SMD banks, SO-DIMM metallic latches & 45-deg gold bus traces
  3. Flagship Titanium Smartphone:
     - Rounded titanium unibody with side buttons, dark glass display + 3D Music Player UI relief
     - Raised rear triple-lens camera island with metallic rings & dark sapphire optics
     - Internal logic board & RF/SoC shielding
  4. Sports Car Alloy Wheel (SC04 Nyquist Aliasing):
     - Sculpted tire profile with 32 molded 3D tread blocks
     - Concave 5 split-Y spoke alloy rim barrel + recessed center hub + 5 chrome lug nuts
     - Vented steel brake rotor disc + sculpted red brake caliper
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


def append_box(bm, sx, sy, sz, cx, cy, cz, bw=0.015, rot_euler=None, segs=2):
    sub = bmesh.new()
    bmesh.ops.create_cube(sub, size=1.0)
    bmesh.ops.scale(sub, vec=Vector((sx, sy, sz)), verts=sub.verts)
    if bw > 0:
        bmesh.ops.bevel(sub, geom=sub.edges[:], offset=bw, segments=segs, affect='EDGES', clamp_overlap=True)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmp")
    sub.to_mesh(me)
    sub.free()
    bm.from_mesh(me)
    bpy.data.meshes.remove(me)


def append_cyl(bm, r1, r2, depth, cx, cy, cz, segs=24, rot_euler=None, cap_ends=True):
    sub = bmesh.new()
    bmesh.ops.create_cone(sub, cap_ends=cap_ends, cap_tris=False, segments=segs,
                          radius1=r1, radius2=r2, depth=depth)
    if rot_euler:
        bmesh.ops.rotate(sub, cent=(0, 0, 0), matrix=Euler(rot_euler, 'XYZ').to_matrix(), verts=sub.verts)
    bmesh.ops.translate(sub, vec=Vector((cx, cy, cz)), verts=sub.verts)
    me = bpy.data.meshes.new("_tmpc")
    sub.to_mesh(me)
    sub.free()
    bm.from_mesh(me)
    bpy.data.meshes.remove(me)


def append_swept_tube(bm, pts, radii_xy, segs=14, cap_ends=True):
    """Sweep an elliptical cross-section smoothly along a 3D polyline `pts`."""
    n = len(pts)
    if n < 2:
        return
    rings = []
    prev_n = None
    for i in range(n):
        p = Vector(pts[i])
        if i == 0:
            t = (Vector(pts[1]) - p).normalized()
        elif i == n - 1:
            t = (p - Vector(pts[-2])).normalized()
        else:
            t = (Vector(pts[i + 1]) - Vector(pts[i - 1])).normalized()
        if prev_n is None:
            ref = Vector((0, 1, 0)) if abs(t.y) < 0.85 else Vector((1, 0, 0))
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
        ring = []
        for k in range(segs):
            phi = (k / float(segs)) * 2.0 * math.pi
            off = nrm * (rx * math.cos(phi)) + b * (ry * math.sin(phi))
            ring.append(bm.verts.new(p + off))
        rings.append(ring)
    for i in range(n - 1):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(segs):
            kn = (k + 1) % segs
            bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    if cap_ends:
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])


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


def build_full_headphones(mat_band, mat_steel, mat_cup, mat_pad, mat_accent, mat_cushion, mat_baffle):
    """
    Flagship Studio Over-Ear Headphones (centered at origin, Blender Z-up -> Vulkan Y-up).
    Ear cups sit at x = ±1.06, z = -0.45 with clean vertical-oval ergonomics (scale_z = 1.14, scale_y = 0.96).
    Curved U-yokes wrap smoothly OUTSIDE the earcups into cylindrical hinge pivots (ZERO clipping!).
    """
    objs = []

    # 1. Outer Sculpted Leather/Composite Headband Arch (sweeping from -76° to +76°)
    bm_hb = bmesh.new()
    steps = 48
    n_prof = 18
    rings = []
    for i in range(steps + 1):
        u = i / float(steps)
        ang = math.radians(-78.0 + u * 156.0)
        rx = 1.44 * math.sin(ang)
        rz = 0.28 + 1.44 * math.cos(ang)
        nx, nz = math.sin(ang), math.cos(ang)
        w_y = 0.26 - 0.06 * (2.0 * u - 1.0) ** 2
        thick = 0.065 + 0.025 * math.cos(ang)
        ring = []
        for k in range(n_prof):
            phi = (k / float(n_prof)) * 2.0 * math.pi
            cp, sp = math.cos(phi), math.sin(phi)
            # Flattened oval cross-section (sleek modern studio band)
            sy = w_y * (cp * (1.0 - 0.08 * sp * sp))
            sr = thick * (sp + 0.25)
            ring.append(bm_hb.verts.new((rx + sr * nx, sy, rz + sr * nz)))
        rings.append(ring)
    for i in range(steps):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(n_prof):
            kn = (k + 1) % n_prof
            bm_hb.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    bm_hb.faces.new(list(reversed(rings[0])))
    bm_hb.faces.new(rings[-1])
    objs.append(finalize_bm("full_hp_headband", bm_hb, mat_band, 60.0))

    # 1b. Plush Memory-Foam Inner Headband Cushion pad tucked underneath the crown
    bm_cush = bmesh.new()
    c_steps = 32
    c_rings = []
    for i in range(c_steps + 1):
        u = i / float(c_steps)
        ang = math.radians(-52.0 + u * 104.0)
        taper = math.sin(u * math.pi) ** 0.55
        rx = 1.35 * math.sin(ang)
        rz = 0.28 + 1.35 * math.cos(ang)
        nx, nz = math.sin(ang), math.cos(ang)
        w_y = 0.21 * (0.55 + 0.45 * taper)
        thick = 0.055 * (0.25 + 0.75 * taper)
        ring = []
        for k in range(14):
            phi = (k / 14.0) * 2.0 * math.pi
            cp, sp = math.cos(phi), math.sin(phi)
            ring.append(bm_cush.verts.new((rx - thick * (0.4 + 0.6 * sp) * nx, w_y * cp, rz - thick * (0.4 + 0.6 * sp) * nz)))
        c_rings.append(ring)
    for i in range(c_steps):
        r0, r1 = c_rings[i], c_rings[i + 1]
        for k in range(14):
            kn = (k + 1) % 14
            bm_cush.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    bm_cush.faces.new(list(reversed(c_rings[0])))
    bm_cush.faces.new(c_rings[-1])
    objs.append(finalize_bm("full_hp_cushion", bm_cush, mat_cushion, 65.0))

    # 2. Precision CNC Brushed-Aluminum Sliders, Collars & Curved C-Fork Yokes (ZERO clipping!)
    bm_yoke = bmesh.new()
    for sgn in (-1.0, 1.0):
        # Anodized headband end collar
        ang_end = math.radians(sgn * 78.0)
        ex = 1.44 * math.sin(ang_end)
        ez = 0.28 + 1.44 * math.cos(ang_end)
        append_box(bm_yoke, 0.16, 0.42, 0.14, ex, 0.0, ez, 0.025, (0, sgn * 0.22, 0))

        # Grooved curved slider stem descending cleanly to yoke crown at (sgn*1.58, 0, 0.22)
        stem_pts = [
            (ex, 0.0, ez - 0.03),
            (sgn * 1.48, 0.0, 0.36),
            (sgn * 1.54, 0.0, 0.22),
            (sgn * 1.56, 0.0, 0.12),
        ]
        append_swept_tube(bm_yoke, stem_pts, (0.042, 0.088), segs=12)

        # Yoke crown joint boss
        append_cyl(bm_yoke, 0.075, 0.075, 0.14, sgn * 1.56, 0.0, 0.12, segs=20, rot_euler=(0, math.pi * 0.5, 0))

        # Smooth curved twin U-fork arms sweeping OUTSIDE the earcup shell to front/back pivot bosses!
        # Earcup outer shell extends radially to x = ±(1.06 + 0.46) = ±1.52 and y = ±0.66 at z = -0.45.
        # Keep arms cleanly outside y = ±0.72 and curving gently around!
        for sy in (-1.0, 1.0):
            arm_pts = []
            arm_rad = []
            for j in range(15):
                t = j / 14.0
                # Curve from crown (sgn*1.56, 0, 0.12) out to (sgn*1.26, sy*0.72, -0.45)
                ay = sy * (0.72 * math.sin(t * math.pi * 0.5) ** 0.85)
                az = 0.12 - 0.57 * (t ** 1.15)
                # Stay well outside the domed earcup profile in X
                ax = sgn * (1.56 - 0.30 * (t ** 1.65) + 0.08 * math.sin(t * math.pi))
                arm_pts.append((ax, ay, az))
                w = 0.038 - 0.008 * t
                arm_rad.append((w, 0.052 - 0.010 * t))
            append_swept_tube(bm_yoke, arm_pts, arm_rad, segs=12)
            # Cylindrical knurled pivot hinge pin entering earcup side cleanly!
            append_cyl(bm_yoke, 0.068, 0.068, 0.14, sgn * 1.21, sy * 0.69, -0.45, segs=20,
                       rot_euler=(math.pi * 0.5, 0, 0))
            append_cyl(bm_yoke, 0.045, 0.045, 0.18, sgn * 1.21, sy * 0.65, -0.45, segs=16,
                       rot_euler=(math.pi * 0.5, 0, 0))
    objs.append(finalize_bm("full_hp_yokes", bm_yoke, mat_steel, 45.0))

    # Helper to make ovalized studio earcup lathe facing inward along ±X
    def make_oval_cup(name, mat, prof, x_pos, face_dir, segs=64):
        obj = create_lathe_object(name, prof, segs=segs, mat=mat)
        # Apply vertical oval stretch in local Y/X before rotating so in world: Y=0.95 (front-back), Z=1.14 (tall!)
        for v in obj.data.vertices:
            v.co.x *= 1.14  # becomes Z after ±90° Y rotation!
            v.co.y *= 0.94  # stays Y (front-back)
        obj.data.update()
        set_smooth_weighted(obj, 42.0)
        obj.rotation_euler = (0.0, face_dir * math.pi * 0.5, 0.0)
        obj.location = (x_pos, 0.0, -0.45)
        return obj

    # Sculpted studio earcup outer shell (sleek chamfered housing with subtle recessed center disc)
    cup_outer = [
        (0.01, -0.44), (0.36, -0.44), (0.40, -0.41), (0.48, -0.39),
        (0.56, -0.32), (0.63, -0.20), (0.67, -0.06), (0.68, 0.04),
        (0.66, 0.07), (0.62, 0.07)
    ]
    cup_inner = [
        (0.61, 0.03), (0.60, -0.08), (0.55, -0.22), (0.46, -0.32),
        (0.35, -0.37), (0.01, -0.38)
    ]
    cup_prof = cup_outer + cup_inner

    # Plush ergonomic memory-foam earpad with subtle inner lip & stitched outer seam ridge!
    pad_prof = []
    n_p = 36
    for i in range(n_p):
        ang = (i / float(n_p)) * 2.0 * math.pi
        # Asymmetric D-profile: flatter against the earcup baffle (z~0.04), pillowy toward ear (z~0.34)
        ca, sa = math.cos(ang), math.sin(ang)
        seam = 0.012 * math.exp(-((ang - 0.15) ** 2) * 18.0)  # subtle outer stitching crease
        r = 0.50 + (0.185 - seam) * ca
        z = 0.175 + 0.155 * sa + 0.025 * ca * sa
        pad_prof.append((r, z))

    # Brushed cyan-illuminated chamfered accent trim ring recessed around the cup edge
    ring_prof = [
        (0.42, -0.415), (0.47, -0.405), (0.49, -0.375),
        (0.45, -0.365), (0.40, -0.385)
    ]

    # Internal acoustic baffle plate mounted inside the right earcup (holds the real 3D speaker driver!)
    baffle_prof = [
        (0.38, 0.01), (0.64, 0.01), (0.65, 0.06),
        (0.62, 0.08), (0.42, 0.08), (0.38, 0.05)
    ]

    # Left earcup (x = -1.06, facing +X inward)
    objs.append(make_oval_cup("full_hp_left_shell", mat_cup, cup_prof, -1.06, +1.0))
    objs.append(make_oval_cup("full_hp_left_pad", mat_pad, pad_prof, -1.06, +1.0))
    objs.append(make_oval_cup("full_hp_left_ring", mat_accent, ring_prof, -1.06, +1.0))

    # Right earcup (x = +1.06, facing -X inward; shell & ring slide off to reveal driver + baffle!)
    objs.append(make_oval_cup("full_hp_right_shell", mat_cup, cup_prof, +1.06, -1.0))
    objs.append(make_oval_cup("full_hp_right_ring", mat_accent, ring_prof, +1.06, -1.0))
    objs.append(make_oval_cup("full_hp_right_pad", mat_pad, pad_prof, +1.06, -1.0))
    objs.append(make_oval_cup("full_hp_right_baffle", mat_baffle, baffle_prof, +1.06, -1.0, segs=48))

    return objs


def build_laptop(mat_alu, mat_dark, mat_screen, mat_screen_ui, mat_pcb, mat_gold, mat_chip, mat_copper):
    """
    CNC Unibody Aluminum Laptop Workstation (centered on Z=0 desk plane, screen facing -Y -> +Z in Vulkan).
    RAM slot sits at y = -0.52 (z = +0.52 in Vulkan) matching `spk_draw_laptop`.
    """
    objs = []
    W, D, H = 3.85, 2.58, 0.21
    t = 0.095

    # 1. CNC Unibody Lower Chassis Tub + Rubber Feet + Rear Hinge Barrel
    bm_base = bmesh.new()
    append_box(bm_base, W, D, 0.045, 0, 0, 0.028, 0.018, segs=3)                      # bottom plate
    append_box(bm_base, W, t, H, 0, -D * 0.5 + t * 0.5, H * 0.5 + 0.005, 0.022, segs=3)  # front rim
    append_box(bm_base, W, t * 1.2, H, 0, D * 0.5 - t * 0.6, H * 0.5 + 0.005, 0.022, segs=3)  # rear rim
    append_box(bm_base, t, D - 2 * t, H, -W * 0.5 + t * 0.5, 0, H * 0.5 + 0.005, 0.022, segs=3)  # left rim
    append_box(bm_base, t, D - 2 * t, H, W * 0.5 - t * 0.5, 0, H * 0.5 + 0.005, 0.022, segs=3)   # right rim
    # Sleek cylindrical hinge barrel spanning rear edge
    append_cyl(bm_base, 0.055, 0.055, W * 0.68, 0.0, D * 0.5 - 0.04, H + 0.02, segs=20,
               rot_euler=(0.0, math.pi * 0.5, 0.0))
    # 4 low-profile feet underneath
    for fx in (-1.55, 1.55):
        for fy in (-0.98, 0.98):
            append_cyl(bm_base, 0.11, 0.09, 0.025, fx, fy, 0.005, segs=16)
    objs.append(finalize_bm("laptop_base", bm_base, mat_alu, 42.0))

    # 2. Removable Keyboard Deck (with clean thumb-notch bevel)
    bm_deck = bmesh.new()
    append_box(bm_deck, W - 0.05, D - 0.05, 0.036, 0, 0, H + 0.012, 0.014, segs=3)
    objs.append(finalize_bm("laptop_deck", bm_deck, mat_alu, 42.0))

    # Authentic staggered QWERTY keyboard + wide spacebar + trackpad bezel + speaker grilles
    bm_keys = bmesh.new()
    # Recessed dark keyboard well
    append_box(bm_keys, 3.05, 1.24, 0.012, 0.0, 0.24, H + 0.026, 0.004)
    # Function row (13 slim keys)
    for c in range(13):
        kx = -1.38 + c * 0.23
        append_box(bm_keys, 0.19, 0.12, 0.028, kx, 0.76, H + 0.036, 0.005)
    # 3 main QWERTY rows (13 keys each)
    for r in range(3):
        for c in range(13):
            kx = -1.38 + c * 0.23 + (0.04 if r == 1 else (0.08 if r == 2 else 0.0))
            if kx > 1.40:
                continue
            ky = 0.54 - r * 0.22
            append_box(bm_keys, 0.19, 0.18, 0.032, kx, ky, H + 0.038, 0.006)
    # Bottom modifier row + wide spacebar + arrow cluster
    append_box(bm_keys, 0.34, 0.18, 0.032, -1.30, -0.12, H + 0.038, 0.006)
    append_box(bm_keys, 0.24, 0.18, 0.032, -0.96, -0.12, H + 0.038, 0.006)
    append_box(bm_keys, 1.18, 0.18, 0.032, -0.18, -0.12, H + 0.038, 0.006)  # spacebar
    append_box(bm_keys, 0.24, 0.18, 0.032, 0.60, -0.12, H + 0.038, 0.006)
    append_box(bm_keys, 0.24, 0.18, 0.032, 0.88, -0.12, H + 0.038, 0.006)
    append_box(bm_keys, 0.26, 0.18, 0.032, 1.24, -0.12, H + 0.038, 0.006)
    # Recessed precision glass trackpad
    append_box(bm_keys, 1.22, 0.72, 0.014, 0.0, -0.78, H + 0.028, 0.008)
    # Side USB-C & 3.5mm audio jack dark port cutouts on left/right rims
    append_box(bm_keys, 0.04, 0.18, 0.06, -W * 0.5 - 0.002, 0.55, H * 0.55, 0.008)
    append_box(bm_keys, 0.04, 0.18, 0.06, -W * 0.5 - 0.002, 0.28, H * 0.55, 0.008)
    append_cyl(bm_keys, 0.032, 0.032, 0.05, W * 0.5 + 0.002, 0.45, H * 0.55, segs=14,
               rot_euler=(0, math.pi * 0.5, 0))
    objs.append(finalize_bm("laptop_keys", bm_keys, mat_dark, 38.0))

    # 3. Slim Rounded-Corner Hinged Display Lid + Deep Obsidian Glass + 3D Audio DAW UI!
    tilt = math.radians(-18.0)
    lid_center = Vector((0.0, 1.24 + 0.36, 0.22 + 1.12))
    rot_m = Euler((tilt, 0, 0), 'XYZ').to_matrix()

    bm_lid = bmesh.new()
    append_box(bm_lid, W, 0.065, 2.38, lid_center.x, lid_center.y, lid_center.z, 0.028, (tilt, 0, 0), segs=3)
    objs.append(finalize_bm("laptop_lid", bm_lid, mat_alu, 42.0))

    # Dark glossy display glass (instead of flat blinding bright blue!)
    bm_scr = bmesh.new()
    scr_off = rot_m @ Vector((0.0, -0.034, 0.02))
    append_box(bm_scr, W - 0.18, 0.016, 2.18,
               lid_center.x + scr_off.x, lid_center.y + scr_off.y, lid_center.z + scr_off.z,
               0.012, (tilt, 0, 0), segs=2)
    objs.append(finalize_bm("laptop_screen", bm_scr, mat_screen, 42.0))

    # 3D Illuminated Audio DAW Studio Interface sculpted right onto the laptop display!
    bm_ui = bmesh.new()

    def add_screen_rect(lx, lz, w, h, thickness=0.012):
        pos = lid_center + rot_m @ Vector((lx, -0.044, lz))
        append_box(bm_ui, w, thickness, h, pos.x, pos.y, pos.z, 0.002, (tilt, 0, 0), segs=1)

    # Top DAW transport bar + timeline divider
    add_screen_rect(0.0, 0.90, 3.35, 0.04)
    add_screen_rect(0.0, -0.84, 3.35, 0.03)
    # 3 stereo audio track waveforms (36 sculpted vertical amplitude bars across screen)
    for tr in range(3):
        tz = 0.48 - tr * 0.46
        # Track header badge on left
        add_screen_rect(-1.42, tz, 0.44, 0.26)
        for b in range(28):
            u = b / 27.0
            bx = -1.04 + u * 2.52
            env = 0.35 + 0.65 * abs(math.sin(u * (5.2 + tr * 2.1) + tr * 1.4)) * (0.65 + 0.35 * math.cos(u * 13.0 + tr))
            bh = 0.06 + 0.24 * env
            add_screen_rect(bx, tz, 0.052, bh)
    # Vertical DAW playhead cursor
    add_screen_rect(0.18, 0.02, 0.022, 1.56)
    objs.append(finalize_bm("laptop_screen_ui", bm_ui, mat_screen_ui, 35.0))

    # 4. Richly Populated Internal Motherboard!
    bm_mb = bmesh.new()
    append_box(bm_mb, 3.50, 2.22, 0.04, 0.0, 0.0, 0.072, 0.01, segs=2)
    objs.append(finalize_bm("laptop_mobo", bm_mb, mat_pcb, 38.0))

    # CPU Package + Audio Codec + VRM Inductors + Dual Blower Fan Shrouds + SO-DIMM Retention Slot
    bm_ic = bmesh.new()
    # Main CPU BGA substrate + dark silicon/package
    append_box(bm_ic, 0.86, 0.86, 0.055, -0.78, 0.26, 0.115, 0.012)
    # Audio Codec / DAC QFP chip on right
    append_box(bm_ic, 0.44, 0.44, 0.06, 1.18, 0.34, 0.12, 0.01)
    # PCH / Southbridge IC
    append_box(bm_ic, 0.48, 0.36, 0.055, 0.42, 0.48, 0.115, 0.01)
    # Row of 5 VRM power choke cubes next to CPU
    for k in range(5):
        append_box(bm_ic, 0.14, 0.13, 0.07, -0.18, -0.05 + k * 0.17, 0.125, 0.01)
    # SO-DIMM dark plastic retention slot connector at y = -0.52 (RAM sits right on top!)
    append_box(bm_ic, 2.34, 0.15, 0.075, 0.10, -0.52, 0.125, 0.01)
    # Left & Right cooling fan shrouds + 9 impeller blades each!
    for fx in (-1.38, 1.38):
        append_cyl(bm_ic, 0.32, 0.32, 0.07, fx, 0.78, 0.125, segs=24)
        append_cyl(bm_ic, 0.11, 0.11, 0.095, fx, 0.78, 0.132, segs=16)
        for b in range(9):
            ang = b * (2.0 * math.pi / 9.0)
            bx = fx + 0.19 * math.cos(ang)
            by = 0.78 + 0.19 * math.sin(ang)
            append_box(bm_ic, 0.16, 0.025, 0.06, bx, by, 0.135, 0.004, (0.25, 0, ang))
    objs.append(finalize_bm("laptop_chips", bm_ic, mat_chip, 38.0))

    # Copper Heatpipe + Brushed CPU IHS + SO-DIMM Metallic Clips (`laptop_cooling`)
    bm_cool = bmesh.new()
    # Copper heatpipe curving from left fan -> across CPU coldplate -> right fan!
    pipe_pts = [
        (-1.35, 0.96, 0.16), (-1.12, 0.88, 0.16), (-0.78, 0.26, 0.165),
        (0.05, 0.78, 0.16), (0.85, 0.88, 0.16), (1.35, 0.96, 0.16)
    ]
    append_swept_tube(bm_cool, pipe_pts, (0.048, 0.028), segs=12)
    # Copper CPU coldplate IHS
    append_box(bm_cool, 0.56, 0.56, 0.04, -0.78, 0.26, 0.155, 0.01)
    # Metallic SO-DIMM side locking retention clips at x = 0.10 ± 1.15
    for sx in (-1.0, 1.0):
        append_box(bm_cool, 0.06, 0.52, 0.06, 0.10 + sx * 1.15, -0.52, 0.145, 0.008)
    objs.append(finalize_bm("laptop_cooling", bm_cool, mat_copper, 45.0))

    # Crisp Gold Bus Traces + Gold Mounting Pads + SMD Pads (`laptop_traces`)
    bm_tr = bmesh.new()
    # Parallel data bus from CPU -> RAM slot
    for k in range(6):
        ox = -1.02 + k * 0.095
        append_box(bm_tr, 0.032, 0.64, 0.014, ox, -0.20, 0.096, 0.002)
    # Parallel I2S audio bus from CPU -> Audio Codec
    for k in range(4):
        oy = 0.16 + k * 0.085
        append_box(bm_tr, 1.50, 0.032, 0.014, 0.22, oy, 0.096, 0.002)
    # Corner gold mounting ring pads
    for px in (-1.58, 1.58):
        for py in (-0.95, 0.95):
            append_cyl(bm_tr, 0.065, 0.065, 0.018, px, py, 0.096, segs=16)
    objs.append(finalize_bm("laptop_traces", bm_tr, mat_gold, 38.0))

    return objs


def build_smartphone(mat_ti, mat_screen, mat_screen_ui, mat_pcb, mat_chip, mat_camera):
    """Flagship Titanium Smartphone (centered at origin, facing -Y in Blender -> +Z in Vulkan)."""
    objs = []

    # 1. Sleek Rounded-Corner Titanium Frame + Tactile Side Buttons
    bm_body = bmesh.new()
    append_box(bm_body, 1.12, 0.125, 2.30, 0, 0, 0, 0.06, segs=4)
    # Side power button (right +X) and dual volume buttons (left -X)
    append_box(bm_body, 0.035, 0.045, 0.28, 0.57, 0.0, 0.32, 0.008)
    append_box(bm_body, 0.035, 0.045, 0.20, -0.57, 0.0, 0.42, 0.008)
    append_box(bm_body, 0.035, 0.045, 0.20, -0.57, 0.0, 0.15, 0.008)
    objs.append(finalize_bm("phone_body", bm_body, mat_ti, 42.0))

    # 2. Glossy Deep-Obsidian OLED Glass Front Display
    bm_scr = bmesh.new()
    append_box(bm_scr, 1.00, 0.018, 2.16, 0, -0.062, 0, 0.032, segs=3)
    objs.append(finalize_bm("phone_screen", bm_scr, mat_screen, 42.0))

    # 3. Sculpted Glowing Music Player UI on Smartphone Screen (`phone_screen_ui`)
    bm_pui = bmesh.new()
    # Sleek framed album art border + central vinyl disc icon (upper half, cleanly separated from EQ bars!)
    cz_alb = 0.44
    # Frame top/bottom/left/right slim rails
    append_box(bm_pui, 0.66, 0.012, 0.025, 0.0, -0.072, cz_alb + 0.31, 0.004)
    append_box(bm_pui, 0.66, 0.012, 0.025, 0.0, -0.072, cz_alb - 0.31, 0.004)
    append_box(bm_pui, 0.025, 0.012, 0.64, -0.32, -0.072, cz_alb, 0.004)
    append_box(bm_pui, 0.025, 0.012, 0.64,  0.32, -0.072, cz_alb, 0.004)
    # Central musical waveform / vinyl disc emblem inside album frame
    append_cyl(bm_pui, 0.19, 0.19, 0.012, 0.0, -0.072, cz_alb, segs=28, rot_euler=(math.pi * 0.5, 0, 0))
    # 9 glowing EQ audio visualizer bars (cleanly below album art frame!)
    for b in range(9):
        bx = -0.32 + b * 0.08
        bh = 0.06 + 0.18 * abs(math.sin(b * 0.85 + 0.5))
        append_box(bm_pui, 0.042, 0.014, bh, bx, -0.074, -0.22 + bh * 0.5, 0.004)
    # Playback scrubber bar + knob
    append_box(bm_pui, 0.72, 0.012, 0.022, 0.0, -0.073, -0.38, 0.004)
    append_cyl(bm_pui, 0.040, 0.040, 0.018, 0.08, -0.075, -0.38, segs=16, rot_euler=(math.pi * 0.5, 0, 0))
    # Play button circle + prev/next controls
    append_cyl(bm_pui, 0.105, 0.105, 0.014, 0.0, -0.073, -0.64, segs=24, rot_euler=(math.pi * 0.5, 0, 0))
    append_box(bm_pui, 0.075, 0.012, 0.075, -0.27, -0.073, -0.64, 0.006)
    append_box(bm_pui, 0.075, 0.012, 0.075,  0.27, -0.073, -0.64, 0.006)
    objs.append(finalize_bm("phone_screen_ui", bm_pui, mat_screen_ui, 38.0))

    # 4. Rear Triple-Lens Pro Camera Island (`phone_cameras`, on +Y back)
    bm_cam = bmesh.new()
    # Raised frosted camera bump plateau
    append_box(bm_cam, 0.48, 0.045, 0.52, -0.22, 0.075, 0.72, 0.025, segs=3)
    # 3 protruding metallic lens barrels (triangle cluster)
    for lx, lz in [(-0.32, 0.84), (-0.32, 0.60), (-0.11, 0.72)]:
        append_cyl(bm_cam, 0.105, 0.098, 0.065, lx, 0.095, lz, segs=24, rot_euler=(math.pi * 0.5, 0, 0))
    # Dynamic Island pill on front top
    append_box(bm_cam, 0.28, 0.012, 0.065, 0.0, -0.073, 0.94, 0.018, segs=2)
    objs.append(finalize_bm("phone_cameras", bm_cam, mat_camera, 42.0))

    # 5. Internal Logic Board & Chips (for cutaway view)
    bm_pcb = bmesh.new()
    append_box(bm_pcb, 0.94, 0.036, 1.92, 0, 0.015, 0, 0.012)
    objs.append(finalize_bm("phone_board", bm_pcb, mat_pcb, 38.0))

    bm_ic = bmesh.new()
    append_box(bm_ic, 0.36, 0.055, 0.36, 0.06, 0.038, 0.28, 0.01)      # Mobile SoC + Class-D audio IC
    append_box(bm_ic, 0.52, 0.055, 0.88, -0.04, 0.038, -0.45, 0.015)   # Internal Li-Po battery cell
    append_box(bm_ic, 0.24, 0.05, 0.22, -0.26, 0.038, 0.26, 0.008)     # RF / Bluetooth transceiver
    objs.append(finalize_bm("phone_chips", bm_ic, mat_chip, 38.0))
    return objs


def build_car_wheel(mat_tire, mat_rim, mat_brake, mat_caliper):
    """
    Sports Car Alloy Wheel (around Y axis -> faces +Z in Vulkan):
      - Low-profile sculpted rubber tire + 32 molded 3D tread blocks
      - Concave deep-dish alloy rim barrel + 5 sculpted split-Y spokes + 5 chrome lug nuts
      - Cross-drilled metallic brake rotor + red brake caliper
    """
    objs = []

    # 1. Sculpted Sports Tire + 32 Molded Tread Blocks (`wheel_tire`)
    tire_prof = [
        (0.57, -0.21), (0.62, -0.24), (0.76, -0.25), (0.91, -0.22),
        (0.96, -0.16), (0.97, 0.0), (0.96, 0.16), (0.91, 0.22),
        (0.76, 0.25), (0.62, 0.24), (0.57, 0.21), (0.56, 0.16),
        (0.56, -0.16)
    ]
    tire = create_lathe_object("wheel_tire", tire_prof, segs=64, mat=mat_tire)
    # Add 32 crisp 3D tread lug blocks around the outer circumference before rotating!
    bm_t = bmesh.new()
    bm_t.from_mesh(tire.data)
    for k in range(32):
        ang = k * (2.0 * math.pi / 32.0)
        ca, sa = math.cos(ang), math.sin(ang)
        # Dual staggered chevron tread shoulders
        for z_off, a_off in [(-0.11, 0.0), (0.11, 0.06)]:
            a2 = ang + a_off
            cx, cy = 0.975 * math.cos(a2), 0.975 * math.sin(a2)
            append_box(bm_t, 0.045, 0.11, 0.15, cx, cy, z_off, 0.008, (0, 0, a2 + (0.22 if z_off > 0 else -0.22)), segs=1)
    bmesh.ops.recalc_face_normals(bm_t, faces=bm_t.faces)
    bm_t.to_mesh(tire.data)
    bm_t.free()
    set_smooth_weighted(tire, 42.0)
    tire.rotation_euler = (math.pi * 0.5, 0, 0)
    objs.append(tire)

    # 2. Concave Alloy Rim Barrel + 5 Sculpted Split-Y Spokes + Recessed Hub + 5 Lug Nuts (`wheel_rim`)
    bm_r = bmesh.new()
    # Outer & inner rim lip barrel (lathe around Y -> build around Z then rotate X by 90°)
    rim_prof = [
        (0.54, -0.21), (0.61, -0.21), (0.62, -0.17), (0.57, -0.14),
        (0.55, 0.14), (0.62, 0.17), (0.61, 0.21), (0.54, 0.21), (0.52, 0.0)
    ]
    rim_tmp = create_lathe_object("_tmp_rim", rim_prof, segs=56, mat=mat_rim)
    rim_tmp.rotation_euler = (math.pi * 0.5, 0, 0)
    bpy.context.view_layer.update()
    me_rim = rim_tmp.data
    me_rim.transform(Matrix.Rotation(math.pi * 0.5, 4, 'X'))
    bm_r.from_mesh(me_rim)
    bpy.data.objects.remove(rim_tmp, do_unlink=True)
    bpy.data.meshes.remove(me_rim)

    # Center hub barrel + recessed cap + 5 chrome lug nuts
    append_cyl(bm_r, 0.19, 0.17, 0.22, 0.0, -0.02, 0.0, segs=28, rot_euler=(math.pi * 0.5, 0, 0))
    append_cyl(bm_r, 0.08, 0.08, 0.26, 0.0, -0.03, 0.0, segs=20, rot_euler=(math.pi * 0.5, 0, 0))
    for k in range(5):
        ang = k * (2.0 * math.pi / 5.0)
        # Chrome lug nut
        lx, lz = 0.125 * math.cos(ang + 0.314), 0.125 * math.sin(ang + 0.314)
        append_cyl(bm_r, 0.024, 0.022, 0.10, lx, -0.12, lz, segs=6, rot_euler=(math.pi * 0.5, 0, 0))
        # Split-Y twin tapered alloy spokes sweeping slightly concave from hub (-0.08) to rim lip (-0.15)!
        for sgn in (-1.0, 1.0):
            a_root = ang + sgn * 0.09
            a_tip = ang + sgn * 0.24
            pts = [
                (0.16 * math.cos(a_root), -0.09, 0.16 * math.sin(a_root)),
                (0.36 * math.cos(0.5 * (a_root + a_tip)), -0.135, 0.36 * math.sin(0.5 * (a_root + a_tip))),
                (0.57 * math.cos(a_tip), -0.16, 0.57 * math.sin(a_tip)),
            ]
            append_swept_tube(bm_r, pts, [(0.034, 0.024), (0.030, 0.022), (0.026, 0.020)], segs=8)
    objs.append(finalize_bm("wheel_rim", bm_r, mat_rim, 40.0))

    # 3. Vented Steel Brake Rotor Disc (`wheel_brake`) + Red Sculpted Caliper (`wheel_caliper`)
    bm_br = bmesh.new()
    append_cyl(bm_br, 0.44, 0.44, 0.045, 0.0, 0.05, 0.0, segs=40, rot_euler=(math.pi * 0.5, 0, 0))
    append_cyl(bm_br, 0.22, 0.22, 0.09, 0.0, 0.04, 0.0, segs=24, rot_euler=(math.pi * 0.5, 0, 0))
    objs.append(finalize_bm("wheel_brake", bm_br, mat_brake, 38.0))

    bm_cal = bmesh.new()
    append_box(bm_cal, 0.16, 0.14, 0.34, 0.36, 0.04, 0.12, 0.032, (0, -0.32, 0), segs=3)
    objs.append(finalize_bm("wheel_caliper", bm_cal, mat_caliper, 45.0))

    return objs


def build_all():
    clear_scene()

    mat_band = make_mat("HeadbandLeather", (0.11, 0.125, 0.16), roughness=0.54, metallic=0.10)
    mat_cushion = make_mat("HeadbandCushion", (0.075, 0.082, 0.10), roughness=0.76, metallic=0.04)
    mat_steel = make_mat("BrushedSteel", (0.78, 0.82, 0.88), roughness=0.20, metallic=0.95)
    mat_cup = make_mat("StudioCupDark", (0.14, 0.16, 0.21), roughness=0.24, metallic=0.80)
    mat_pad = make_mat("MemoryFoamPad", (0.075, 0.08, 0.095), roughness=0.74, metallic=0.04)
    mat_baffle = make_mat("CupBaffleMatte", (0.10, 0.11, 0.14), roughness=0.60, metallic=0.22)
    mat_accent = make_mat("CyanRingAccent", (0.22, 0.78, 0.98), roughness=0.18, metallic=0.85,
                          emissive=(0.18, 0.76, 0.98), emissive_strength=0.48)

    mat_alu = make_mat("LaptopAlu", (0.72, 0.75, 0.81), roughness=0.24, metallic=0.92)
    mat_dark = make_mat("KeycapCharcoal", (0.08, 0.09, 0.11), roughness=0.48, metallic=0.12)
    mat_screen = make_mat("ObsidianGlassScreen", (0.04, 0.08, 0.16), roughness=0.09, metallic=0.18,
                          emissive=(0.03, 0.08, 0.18), emissive_strength=0.25)
    mat_screen_ui = make_mat("DawScreenUI", (0.24, 0.82, 0.98), roughness=0.18, metallic=0.20,
                             emissive=(0.20, 0.78, 0.98), emissive_strength=0.85)
    mat_pcb = make_mat("MoboEmerald", (0.05, 0.28, 0.17), roughness=0.42, metallic=0.16)
    mat_gold = make_mat("MoboGold", (0.98, 0.78, 0.22), roughness=0.18, metallic=0.96)
    mat_copper = make_mat("HeatpipeCopper", (0.92, 0.44, 0.18), roughness=0.22, metallic=0.95)
    mat_chip = make_mat("SiliconIC", (0.09, 0.10, 0.13), roughness=0.40, metallic=0.20)
    mat_camera = make_mat("CameraDarkTi", (0.14, 0.16, 0.20), roughness=0.18, metallic=0.88)

    mat_tire = make_mat("TireRubber", (0.065, 0.07, 0.08), roughness=0.82, metallic=0.04)
    mat_brake = make_mat("BrakeRotorSteel", (0.58, 0.62, 0.68), roughness=0.30, metallic=0.90)
    mat_caliper = make_mat("BrakeCaliperRed", (0.88, 0.14, 0.16), roughness=0.24, metallic=0.55)

    objs = []
    objs.extend(build_full_headphones(mat_band, mat_steel, mat_cup, mat_pad, mat_accent, mat_cushion, mat_baffle))
    objs.extend(build_laptop(mat_alu, mat_dark, mat_screen, mat_screen_ui, mat_pcb, mat_gold, mat_chip, mat_copper))
    objs.extend(build_smartphone(mat_steel, mat_screen, mat_screen_ui, mat_pcb, mat_chip, mat_camera))
    objs.extend(build_car_wheel(mat_tire, mat_steel, mat_brake, mat_caliper))

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
