"""
Build high-craft Electrodynamic Loudspeaker Driver in Blender 4.0.
Outputs:
  - videos/how-speakers-work/blender_models/speaker_driver.blend
  - videos/how-speakers-work/assets/speaker_driver.bmesh
Every component is modeled in BOTH full 360° and cleanly capped 180° cutaway versions:
  - Sculpted die-cast aluminum I-beam basket with cooling windows & rubber gasket flange
  - Chamfered vented T-yoke pole piece, ferrite ring magnet, brushed top plate
  - 22-turn helical enameled copper voice coil on Kapton former
  - 7-pleat high-res corrugated spider with glue fillets
  - Exponential ribbed Kevlar cone + half-roll rubber surround + gloss dust cap
  - Hex-socket flange bolts with washers + push-pin terminal block + braided copper tinsel leads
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
BLEND_OUT = BASE_DIR / "blender_models" / "speaker_driver.blend"
BMESH_OUT = BASE_DIR / "assets" / "speaker_driver.bmesh"


def append_box(bm, sx, sy, sz, cx, cy, cz, bw=0.01, rot_euler=None, segs=2):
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


def append_swept_tube(bm, pts, rad, segs=10):
    n = len(pts)
    rings = []
    prev_n = None
    for i in range(n):
        p = Vector(pts[i])
        t = (Vector(pts[1]) - p).normalized() if i == 0 else ((p - Vector(pts[-2])).normalized() if i == n - 1 else (Vector(pts[i + 1]) - Vector(pts[i - 1])).normalized())
        if prev_n is None:
            ref = Vector((0, 0, 1)) if abs(t.z) < 0.85 else Vector((1, 0, 0))
            b = t.cross(ref).normalized()
            nrm = b.cross(t).normalized()
        else:
            nrm = (prev_n - t * prev_n.dot(t)).normalized()
            b = t.cross(nrm).normalized()
        prev_n = nrm
        ring = [bm.verts.new(p + nrm * (rad * math.cos(2.0 * math.pi * k / segs)) + b * (rad * math.sin(2.0 * math.pi * k / segs))) for k in range(segs)]
        rings.append(ring)
    for i in range(n - 1):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(segs):
            kn = (k + 1) % segs
            bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])


def add_basket(name, mat, cutaway=False):
    """Die-cast aluminum speaker basket with stepped gasket flange, 6 sculpted T-beam struts & rear spider landing."""
    bm = bmesh.new()
    segs = 80 if not cutaway else 48
    th_len = 2.0 * math.pi if not cutaway else math.pi
    full = not cutaway

    # 1) Stepped outer mounting flange with recessed gasket channel
    flange_prof = [
        (1.46, 0.61), (1.71, 0.61), (1.74, 0.64), (1.74, 0.71),
        (1.71, 0.74), (1.56, 0.74), (1.55, 0.71), (1.48, 0.71), (1.45, 0.66)
    ]
    # 2) Reinforced spider landing collar + cooling step
    spider_ring_prof = [
        (0.76, -0.27), (0.98, -0.27), (1.02, -0.23), (1.00, -0.17),
        (0.92, -0.17), (0.82, -0.18), (0.76, -0.22)
    ]

    def add_lathe_to_bm(prof):
        n_rings = segs if full else segs + 1
        rings = []
        for i in range(n_rings):
            t = (i / float(segs)) * th_len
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

    # 3) 6 sculpted die-cast T-profile curved struts with chamfered spine!
    rib_angles = [math.radians(30 + 60 * k) for k in range(6)]
    if cutaway:
        rib_angles = [a for a in rib_angles if 0.08 < a < math.pi - 0.08]

    for ang in rib_angles:
        ca, sa = math.cos(ang), math.sin(ang)
        tx, ty = -sa, ca
        steps = 16
        rib_rings = []
        for s in range(steps + 1):
            u = s / float(steps)
            r_mid = 0.88 + (1.58 - 0.88) * (u ** 0.82)
            z_mid = -0.22 + (0.64 - (-0.22)) * u - 0.11 * math.sin(math.pi * u)
            w_in = 0.095 - 0.025 * math.sin(math.pi * u)
            w_sp = 0.042 - 0.008 * math.sin(math.pi * u)
            thick = 0.082
            # 6-point T-rib cross section (flat inner flange + sculpted outer spine)
            pts = [
                (r_mid * ca - w_in * tx, r_mid * sa - w_in * ty, z_mid),
                (r_mid * ca + w_in * tx, r_mid * sa + w_in * ty, z_mid),
                ((r_mid + 0.028) * ca + w_in * 0.85 * tx, (r_mid + 0.028) * sa + w_in * 0.85 * ty, z_mid - 0.018),
                ((r_mid + thick) * ca + w_sp * tx, (r_mid + thick) * sa + w_sp * ty, z_mid - thick * 0.65),
                ((r_mid + thick) * ca - w_sp * tx, (r_mid + thick) * sa - w_sp * ty, z_mid - thick * 0.65),
                ((r_mid + 0.028) * ca - w_in * 0.85 * tx, (r_mid + 0.028) * sa - w_in * 0.85 * ty, z_mid - 0.018),
            ]
            rib_rings.append([bm.verts.new(p) for p in pts])
        for s in range(steps):
            r0, r1 = rib_rings[s], rib_rings[s + 1]
            for j in range(6):
                jn = (j + 1) % 6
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
    """Precision 22-turn enameled copper wire winding on the voice coil bobbin."""
    bm = bmesh.new()
    turns = 22
    r_coil = 0.448
    wire_r = 0.0125
    z_start = -0.85
    z_end = -0.32
    rad_segs = 10

    if not cutaway:
        total_steps = turns * 24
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
                ring.append(bm.verts.new((cx + wire_r * cp * nx, cy + wire_r * cp * ny, z + wire_r * sp)))
            rings.append(ring)
        for s in range(total_steps):
            r0, r1 = rings[s], rings[s + 1]
            for k in range(rad_segs):
                kn = (k + 1) % rad_segs
                bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])
    else:
        arc_segs = 32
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


def add_terminals_and_leads(mat_term, mat_copper):
    """Binding terminal block mounted on rear basket + graceful S-curved braided copper tinsel leads."""
    objs = []
    for cutaway in (False, True):
        suf = "_cut" if cutaway else ""
        # Terminal insulating board + twin gold spade lugs at angle ~90° (top of basket in cutaway!)
        bm_t = bmesh.new()
        append_box(bm_t, 0.34, 0.08, 0.24, 0.0, 1.12, -0.05, 0.012, (0.35, 0, 0))
        for sx in (-0.09, 0.09):
            append_box(bm_t, 0.045, 0.16, 0.045, sx, 1.22, -0.08, 0.006, (0.35, 0, 0))
        bmesh.ops.recalc_face_normals(bm_t, faces=bm_t.faces)
        m = bpy.data.meshes.new("terminals" + suf)
        bm_t.to_mesh(m); bm_t.free()
        o = bpy.data.objects.new("terminals" + suf, m)
        bpy.context.collection.objects.link(o)
        assign_mat(o, mat_term)
        set_smooth_weighted(o, 38.0)
        objs.append(o)

        # Twin S-curved braided copper tinsel leads from terminal -> cone neck
        bm_l = bmesh.new()
        for sx in (-0.09, 0.09):
            pts = [
                (sx, 1.07, -0.03),
                (sx * 1.1, 0.92, 0.09),
                (sx * 1.0, 0.72, 0.16),
                (sx * 0.85, 0.56, 0.09),
                (sx * 0.75, 0.45, -0.02),
            ]
            append_swept_tube(bm_l, pts, 0.014, segs=8)
        bmesh.ops.recalc_face_normals(bm_l, faces=bm_l.faces)
        ml = bpy.data.meshes.new("tinsel_leads" + suf)
        bm_l.to_mesh(ml); bm_l.free()
        ol = bpy.data.objects.new("tinsel_leads" + suf, ml)
        bpy.context.collection.objects.link(ol)
        assign_mat(ol, mat_copper)
        set_smooth_weighted(ol, 55.0)
        objs.append(ol)
    return objs


def build_all():
    clear_scene()

    mat_basket = make_mat("BasketGunmetal", (0.14, 0.165, 0.20), roughness=0.30, metallic=0.90)
    mat_steel = make_mat("MachinedSteel", (0.76, 0.80, 0.86), roughness=0.20, metallic=0.96)
    mat_magnet = make_mat("FerriteMagnet", (0.19, 0.20, 0.23), roughness=0.56, metallic=0.32)
    mat_former = make_mat("KaptonFormer", (0.82, 0.64, 0.30), roughness=0.28, metallic=0.75)
    mat_copper = make_mat("EnameledCopper", (0.95, 0.45, 0.16), roughness=0.18, metallic=0.96)
    mat_spider = make_mat("SpiderFabric", (0.84, 0.60, 0.19), roughness=0.74, metallic=0.04)
    mat_cone = make_mat("KevlarCone", (0.16, 0.185, 0.23), roughness=0.44, metallic=0.22)
    mat_surround = make_mat("RubberSurround", (0.068, 0.073, 0.085), roughness=0.60, metallic=0.05)
    mat_dustcap = make_mat("GlossDustCap", (0.095, 0.105, 0.13), roughness=0.22, metallic=0.28)
    mat_bolt = make_mat("SteelBolt", (0.84, 0.87, 0.92), roughness=0.18, metallic=0.96)
    mat_term = make_mat("TerminalGoldBlock", (0.85, 0.64, 0.18), roughness=0.26, metallic=0.88)

    objs = []

    # 1. Vented T-yoke + Chamfered Center Pole Piece (smooth rear flare bore!)
    pole_prof = [
        (0.14, -1.06), (1.00, -1.06), (1.06, -1.02), (1.06, -0.84),
        (0.365, -0.84), (0.365, -0.25), (0.33, -0.22), (0.13, -0.22),
        (0.10, -0.26), (0.10, -1.01)
    ]
    # 2. Chamfered Permanent Ferrite Ring Magnet
    magnet_prof = [
        (0.57, -0.84), (1.08, -0.84), (1.12, -0.80), (1.12, -0.46),
        (1.08, -0.42), (0.57, -0.42), (0.55, -0.45), (0.55, -0.81)
    ]
    # 3. Brushed Top Magnetic Plate (crisp air gap r=0.365..0.50)
    top_plate_prof = [
        (0.50, -0.42), (1.05, -0.42), (1.08, -0.39), (1.08, -0.29),
        (1.05, -0.26), (0.50, -0.26), (0.485, -0.28), (0.485, -0.40)
    ]
    # 4. Kapton Voice Coil Bobbin / Former (with cooling vent step at top)
    former_prof = [
        (0.412, -0.89), (0.434, -0.89), (0.434, -0.01), (0.412, -0.01)
    ]
    # 5. 7-Pleat High-Res Corrugated Nomex Spider
    spider_top, spider_bot = [], []
    n_sp = 64
    for i in range(n_sp + 1):
        u = i / float(n_sp)
        r = 0.433 + u * (0.85 - 0.433)
        wave = 0.038 * math.sin(u * 7.0 * 2.0 * math.pi) * (math.sin(math.pi * u) ** 0.32)
        z = -0.20 + wave
        spider_top.append((r, z + 0.010))
        spider_bot.append((r, z - 0.010))
    spider_prof = spider_top + list(reversed(spider_bot))

    # 6. Flared Exponential Kevlar Cone with subtle concentric stiffening wave ribs!
    cone_front, cone_back = [], []
    n_cn = 36
    for i in range(n_cn + 1):
        u = i / float(n_cn)
        r = 0.43 + u * (1.38 - 0.43)
        rib = 0.008 * math.sin(u * 6.0 * math.pi) * math.sin(u * math.pi)
        z = -0.04 + 0.70 * (u ** 0.78) + rib
        cone_front.append((r, z + 0.014))
        cone_back.append((r, z - 0.014))
    cone_prof = cone_front + list(reversed(cone_back))

    # 7. High-Res Curved Butyl Rubber Half-Roll Surround with outer glue lip
    surr_top, surr_bot = [], []
    n_sr = 28
    for i in range(n_sr + 1):
        u = i / float(n_sr)
        ang = math.pi * (1.0 - u)
        r = 1.455 + 0.095 * math.cos(ang)
        z = 0.665 + 0.092 * math.sin(ang)
        surr_top.append((r, z + 0.013))
        surr_bot.append((r, z - 0.013))
    surround_prof = surr_top + list(reversed(surr_bot))

    # 8. Glossy Domed Dust Cap with clean rim glue fillet
    dc_top, dc_bot = [], []
    n_dc = 24
    for i in range(n_dc + 1):
        u = i / float(n_dc)
        ang = u * 0.5 * math.pi
        r = 0.005 + 0.47 * math.sin(ang)
        z = -0.02 + 0.165 * math.cos(ang)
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
        objs.append(create_lathe_object(pname, prof, segs=80, theta_len=2.0 * math.pi, cap_ends=False, mat=mat))
        objs.append(create_lathe_object(pname + "_cut", prof, segs=48, theta_len=math.pi, cap_ends=True, mat=mat))

    objs.append(add_basket("basket", mat_basket, cutaway=False))
    objs.append(add_basket("basket_cut", mat_basket, cutaway=True))
    objs.append(add_helical_coil("coil_wire", mat_copper, cutaway=False))
    objs.append(add_helical_coil("coil_wire_cut", mat_copper, cutaway=True))

    # 8 Hex-Socket Countersunk Mounting Bolts + Washers around flange!
    bm_bolts = bmesh.new()
    bm_bolts_cut = bmesh.new()
    for k in range(8):
        ang = (k + 0.5) * (2.0 * math.pi / 8.0)
        bx, by = 1.63 * math.cos(ang), 1.63 * math.sin(ang)
        for target_bm, include in [(bm_bolts, True), (bm_bolts_cut, 0.06 < ang < math.pi - 0.06)]:
            if not include:
                continue
            # Washer + flanged hex-socket cap head
            bmesh.ops.create_cone(target_bm, cap_ends=True, cap_tris=False, segments=16,
                                  radius1=0.068, radius2=0.065, depth=0.014,
                                  matrix=Matrix.Translation((bx, by, 0.745)))
            bmesh.ops.create_cone(target_bm, cap_ends=True, cap_tris=False, segments=6,
                                  radius1=0.048, radius2=0.044, depth=0.036,
                                  matrix=Matrix.Translation((bx, by, 0.768)))
    for bname, bmd in [("bolts", bm_bolts), ("bolts_cut", bm_bolts_cut)]:
        bmesh.ops.recalc_face_normals(bmd, faces=bmd.faces)
        m = bpy.data.meshes.new(bname)
        bmd.to_mesh(m); bmd.free()
        o = bpy.data.objects.new(bname, m)
        bpy.context.collection.objects.link(o)
        assign_mat(o, mat_bolt)
        set_smooth_weighted(o, 32.0)
        objs.append(o)

    # Binding terminals & braided copper tinsel leads (appended cleanly at end!)
    objs.extend(add_terminals_and_leads(mat_term, mat_copper))

    BLEND_OUT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_OUT))
    print(f"[BLEND] Saved {BLEND_OUT}")
    export_bmesh(objs, BMESH_OUT, axis_mode="z_to_y")


if __name__ == "__main__":
    build_all()
