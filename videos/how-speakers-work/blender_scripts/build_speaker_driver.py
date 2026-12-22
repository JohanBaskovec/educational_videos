"""
Build ultra-detailed Electrodynamic Loudspeaker Driver in Blender 4.0.
Outputs:
  - videos/how-speakers-work/blender_models/speaker_driver.blend
  - videos/how-speakers-work/assets/speaker_driver.bmesh
Every component is modeled in BOTH full 360° and cleanly capped 180° cutaway versions
so Vulkan can render exploded views, cross-sections, and real-time voice-coil excursion!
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
BLEND_OUT = BASE_DIR / "blender_models" / "speaker_driver.blend"
BMESH_OUT = BASE_DIR / "assets" / "speaker_driver.bmesh"


def add_basket(name, mat, cutaway=False):
    """Die-cast aluminum speaker basket with outer flange, 6 sculpted ribs, bolt bosses, and rear landing."""
    bm = bmesh.new()
    segs = 64 if not cutaway else 36
    th0 = 0.0 if not cutaway else 0.0
    th_len = 2.0 * math.pi if not cutaway else math.pi
    full = not cutaway

    # 1) Outer mounting flange ring (z from 0.62 to 0.72, r from 1.48 to 1.72)
    flange_prof = [
        (1.48, 0.62), (1.70, 0.62), (1.72, 0.65),
        (1.72, 0.70), (1.69, 0.72), (1.49, 0.72), (1.46, 0.68)
    ]
    # 2) Spider landing ring (z from -0.26 to -0.18, r from 0.80 to 0.96)
    spider_ring_prof = [
        (0.78, -0.26), (0.96, -0.26), (0.98, -0.20),
        (0.94, -0.18), (0.80, -0.18)
    ]

    def add_lathe_to_bm(prof):
        n_rings = segs if full else segs + 1
        rings = []
        for i in range(n_rings):
            t = th0 + (i / float(segs)) * th_len
            ct, st = math.cos(t), math.sin(t)
            rings.append([bm.verts.new((r * ct, r * st, z)) for (r, z) in prof])
        np = len(prof)
        for i in range(segs):
            r0, r1 = rings[i], rings[(i + 1) % n_rings]
            for j in range(np):
                jn = (j + 1) % np
                try:
                    bm.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
                except ValueError:
                    pass
        if not full:
            try:
                bm.faces.new(rings[0])
                bm.faces.new(list(reversed(rings[-1])))
            except ValueError:
                pass

    add_lathe_to_bm(flange_prof)
    add_lathe_to_bm(spider_ring_prof)

    # 3) 6 sculpted curved structural struts connecting spider landing to outer flange
    rib_angles = [math.radians(30 + 60 * k) for k in range(6)]
    if cutaway:
        rib_angles = [a for a in rib_angles if 0.05 < a < math.pi - 0.05]

    for ang in rib_angles:
        ca, sa = math.cos(ang), math.sin(ang)
        tx, ty = -sa, ca  # tangent
        steps = 12
        rib_rings = []
        for s in range(steps + 1):
            u = s / float(steps)
            r_mid = 0.88 + (1.56 - 0.88) * (u ** 0.85)
            z_mid = -0.22 + (0.65 - (-0.22)) * u - 0.09 * math.sin(math.pi * u)
            w = 0.075 - 0.015 * math.sin(math.pi * u)
            thick = 0.055
            # Cross-section: 4 corners
            pts = [
                (r_mid * ca - w * tx, r_mid * sa - w * ty, z_mid),
                (r_mid * ca + w * tx, r_mid * sa + w * ty, z_mid),
                ((r_mid + thick) * ca + w * 0.7 * tx, (r_mid + thick) * sa + w * 0.7 * ty, z_mid - thick * 0.6),
                ((r_mid + thick) * ca - w * 0.7 * tx, (r_mid + thick) * sa - w * 0.7 * ty, z_mid - thick * 0.6),
            ]
            rib_rings.append([bm.verts.new(p) for p in pts])
        for s in range(steps):
            r0, r1 = rib_rings[s], rib_rings[s + 1]
            for j in range(4):
                jn = (j + 1) % 4
                try:
                    bm.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
                except ValueError:
                    pass
        try:
            bm.faces.new(list(reversed(rib_rings[0])))
            bm.faces.new(rib_rings[-1])
        except ValueError:
            pass

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, 38.0)
    return obj


def add_helical_coil(name, mat, cutaway=False):
    """Genuine 20-turn enameled copper wire winding on the voice coil bobbin."""
    bm = bmesh.new()
    turns = 18
    r_coil = 0.445
    wire_r = 0.0135
    z_start = -0.84
    z_end = -0.34
    rad_segs = 10

    if not cutaway:
        # True continuous 3D helix
        total_steps = turns * 28
        rings = []
        for s in range(total_steps + 1):
            u = s / float(total_steps)
            ang = u * turns * 2.0 * math.pi
            z = z_start + u * (z_end - z_start)
            cx, cy = r_coil * math.cos(ang), r_coil * math.sin(ang)
            nx, ny = math.cos(ang), math.sin(ang)
            ring = []
            for k in range(rad_segs):
                phi = (k / float(rad_segs)) * 2.0 * math.pi
                cp, sp = math.cos(phi), math.sin(phi)
                px = cx + wire_r * cp * nx
                py = cy + wire_r * cp * ny
                pz = z + wire_r * sp
                ring.append(bm.verts.new((px, py, pz)))
            rings.append(ring)
        for s in range(total_steps):
            r0, r1 = rings[s], rings[s + 1]
            for k in range(rad_segs):
                kn = (k + 1) % rad_segs
                bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])
    else:
        # Stacked 180-degree copper wire rings with solid capped cross-sections!
        arc_segs = 28
        for t_idx in range(turns):
            z = z_start + (t_idx + 0.5) / float(turns) * (z_end - z_start)
            rings = []
            for s in range(arc_segs + 1):
                ang = (s / float(arc_segs)) * math.pi
                cx, cy = r_coil * math.cos(ang), r_coil * math.sin(ang)
                nx, ny = math.cos(ang), math.sin(ang)
                ring = []
                for k in range(rad_segs):
                    phi = (k / float(rad_segs)) * 2.0 * math.pi
                    cp, sp = math.cos(phi), math.sin(phi)
                    ring.append(bm.verts.new((cx + wire_r * cp * nx, cy + wire_r * cp * ny, z + wire_r * sp)))
                rings.append(ring)
            for s in range(arc_segs):
                r0, r1 = rings[s], rings[s + 1]
                for k in range(rad_segs):
                    kn = (k + 1) % rad_segs
                    bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
            bm.faces.new(list(reversed(rings[0])))
            bm.faces.new(rings[-1])

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    set_smooth_weighted(obj, 55.0)
    return obj


def build_all():
    clear_scene()

    # Studio PBR materials calibrated for Vulkan ACES shader
    mat_basket = make_mat("BasketGunmetal", (0.14, 0.16, 0.19), roughness=0.34, metallic=0.88)
    mat_steel = make_mat("MachinedSteel", (0.72, 0.76, 0.82), roughness=0.22, metallic=0.95)
    mat_magnet = make_mat("FerriteMagnet", (0.20, 0.21, 0.24), roughness=0.58, metallic=0.35)
    mat_former = make_mat("KaptonFormer", (0.78, 0.62, 0.32), roughness=0.32, metallic=0.72)
    mat_copper = make_mat("EnameledCopper", (0.94, 0.44, 0.16), roughness=0.20, metallic=0.96)
    mat_spider = make_mat("SpiderFabric", (0.82, 0.58, 0.18), roughness=0.76, metallic=0.04)
    mat_cone = make_mat("KevlarCone", (0.16, 0.18, 0.22), roughness=0.48, metallic=0.18)
    mat_surround = make_mat("RubberSurround", (0.07, 0.075, 0.085), roughness=0.62, metallic=0.05)
    mat_dustcap = make_mat("GlossDustCap", (0.10, 0.11, 0.13), roughness=0.26, metallic=0.25)
    mat_bolt = make_mat("SteelBolt", (0.82, 0.85, 0.90), roughness=0.20, metallic=0.95)

    objs = []

    # Profiles (r, z) for lathe parts — shared between full (2*pi) and cutaway (pi)
    # 1. T-yoke + Center Pole Piece (with vented bore r=0.10)
    pole_prof = [
        (0.10, -1.04), (1.02, -1.04), (1.05, -1.00), (1.05, -0.84),
        (0.36, -0.84), (0.36, -0.26), (0.33, -0.23), (0.12, -0.23), (0.10, -0.26)
    ]
    # 2. Permanent Ring Magnet
    magnet_prof = [
        (0.58, -0.84), (1.08, -0.84), (1.10, -0.81), (1.10, -0.45),
        (1.08, -0.42), (0.58, -0.42), (0.56, -0.45), (0.56, -0.81)
    ]
    # 3. Top Magnetic Plate (creates narrow radial air gap between r=0.36 and r=0.50!)
    top_plate_prof = [
        (0.50, -0.42), (1.04, -0.42), (1.06, -0.39), (1.06, -0.29),
        (1.04, -0.26), (0.50, -0.26), (0.49, -0.28), (0.49, -0.40)
    ]
    # 4. Voice Coil Bobbin / Former (sits squarely in air gap r=0.415..0.432)
    former_prof = [
        (0.415, -0.88), (0.433, -0.88), (0.433, -0.02), (0.415, -0.02)
    ]
    # 5. Corrugated Spider (5 crisp sinusoidal waves between r=0.433 and r=0.84)
    spider_top = []
    spider_bot = []
    n_sp = 44
    for i in range(n_sp + 1):
        u = i / float(n_sp)
        r = 0.433 + u * (0.84 - 0.433)
        wave = 0.036 * math.sin(u * 5.0 * 2.0 * math.pi) * math.sin(math.pi * u) ** 0.35
        z = -0.20 + wave
        spider_top.append((r, z + 0.011))
        spider_bot.append((r, z - 0.011))
    spider_prof = spider_top + list(reversed(spider_bot))

    # 6. Flared Exponential Speaker Cone (r=0.43 to 1.38, z=-0.04 to 0.66)
    cone_front = []
    cone_back = []
    n_cn = 24
    for i in range(n_cn + 1):
        u = i / float(n_cn)
        r = 0.43 + u * (1.38 - 0.43)
        z = -0.04 + 0.70 * (u ** 0.78)
        cone_front.append((r, z + 0.014))
        cone_back.append((r, z - 0.014))
    cone_prof = cone_front + list(reversed(cone_back))

    # 7. Curved Rubber Half-Roll Surround (r=1.36 to 1.54)
    surr_top = []
    surr_bot = []
    n_sr = 20
    for i in range(n_sr + 1):
        u = i / float(n_sr)
        ang = math.pi * (1.0 - u)
        r = 1.45 + 0.09 * math.cos(ang)
        z = 0.66 + 0.085 * math.sin(ang)
        surr_top.append((r, z + 0.013))
        surr_bot.append((r, z - 0.013))
    surround_prof = surr_top + list(reversed(surr_bot))

    # 8. Glossy Domed Dust Cap (r=0.01 to 0.48)
    dc_top = []
    dc_bot = []
    n_dc = 18
    for i in range(n_dc + 1):
        u = i / float(n_dc)
        ang = u * 0.5 * math.pi
        r = 0.005 + 0.465 * math.sin(ang)
        z = -0.02 + 0.16 * math.cos(ang)
        dc_top.append((r, z + 0.012))
        dc_bot.append((r, z - 0.012))
    dustcap_prof = dc_top + list(reversed(dc_bot))

    parts = [
        ("pole_yoke", pole_prof, mat_steel),
        ("magnet", magnet_prof, mat_magnet),
        ("top_plate", top_plate_prof, mat_steel),
        ("coil_former", former_prof, mat_former),
        ("spider", spider_prof, mat_spider),
        ("cone", cone_prof, mat_cone),
        ("surround", surround_prof, mat_surround),
        ("dustcap", dustcap_prof, mat_dustcap),
    ]

    for pname, prof, mat in parts:
        objs.append(create_lathe_object(pname, prof, segs=72, theta_len=2.0 * math.pi, cap_ends=False, mat=mat))
        objs.append(create_lathe_object(pname + "_cut", prof, segs=44, theta_len=math.pi, cap_ends=True, mat=mat))

    # Basket & helical copper voice coil (full + cutaway)
    objs.append(add_basket("basket", mat_basket, cutaway=False))
    objs.append(add_basket("basket_cut", mat_basket, cutaway=True))
    objs.append(add_helical_coil("coil_wire", mat_copper, cutaway=False))
    objs.append(add_helical_coil("coil_wire_cut", mat_copper, cutaway=True))

    # Flange mounting bolts (8 bolts around flange)
    bm_bolts = bmesh.new()
    bm_bolts_cut = bmesh.new()
    for k in range(8):
        ang = (k + 0.5) * (2.0 * math.pi / 8.0)
        bx, by = 1.61 * math.cos(ang), 1.61 * math.sin(ang)
        mat_t = Matrix.Translation((bx, by, 0.735))
        bmesh.ops.create_cone(bm_bolts, cap_ends=True, cap_tris=False, segments=12,
                              radius1=0.048, radius2=0.042, depth=0.032, matrix=mat_t)
        if 0.05 < ang < math.pi - 0.05:
            bmesh.ops.create_cone(bm_bolts_cut, cap_ends=True, cap_tris=False, segments=12,
                                  radius1=0.048, radius2=0.042, depth=0.032, matrix=mat_t)
    for bname, bmd in [("bolts", bm_bolts), ("bolts_cut", bm_bolts_cut)]:
        bmesh.ops.recalc_face_normals(bmd, faces=bmd.faces)
        m = bpy.data.meshes.new(bname)
        bmd.to_mesh(m)
        bmd.free()
        o = bpy.data.objects.new(bname, m)
        bpy.context.collection.objects.link(o)
        assign_mat(o, mat_bolt)
        set_smooth_weighted(o, 35.0)
        objs.append(o)

    # Save real .blend file
    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")

    # Export binary .bmesh (Y-up in Vulkan -> speaker cone faces +Z or +Y cleanly;
    # here axis_mode='z_to_y' makes speaker cone face +Y, easily rotated to face +X/+Z in Vulkan!)
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
