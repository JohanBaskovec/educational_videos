"""
High-detail botanical & structural-biology Blender 4.0 sculpting utilities.
Provides authentic 7-lobed oak leaves, displaced bark/root tubes, ferns,
metaball-to-mesh Cryo-EM protein surfaces, and organic displaced rocks/cells.
"""
import math
import bmesh
import bpy
from mathutils import Euler, Matrix, Vector, noise


def _ortho_frame(dir_v: Vector, hint_up: Vector = Vector((0.0, 0.0, 1.0))):
    f = dir_v.normalized()
    if abs(f.dot(hint_up)) > 0.96:
        hint_up = Vector((1.0, 0.0, 0.0))
    r = f.cross(hint_up).normalized()
    u = r.cross(f).normalized()
    return f, r, u


def oak_leaf_half_width(u: float) -> float:
    """Unmistakable Quercus robur oak leaf: 3 deep rounded lobe pairs + broad rounded apical dome."""
    if u <= 0.08:
        return 0.018
    t = (u - 0.08) / 0.92
    # Central blade core tapering smoothly toward petiole & apex
    core = 0.14 * (math.sin(math.pi * (t ** 0.68)) ** 0.75)
    # Three deep, smoothly rounded lateral oak lobe pairs
    lobe1 = 0.21 * math.exp(-((t - 0.27) / 0.085) ** 2)
    lobe2 = 0.34 * math.exp(-((t - 0.53) / 0.095) ** 2)
    lobe3 = 0.29 * math.exp(-((t - 0.77) / 0.085) ** 2)
    # Broad semicircular rounded apical lobe (never a sharp needle tip!)
    apex = 0.0
    if t > 0.84:
        at = (t - 0.84) / 0.16
        apex = 0.18 * math.sqrt(max(0.0, 1.0 - at * at))
    return max(0.012, core + lobe1 + lobe2 + lobe3 + apex)


def append_oak_leaf(bm, origin, dir_vec, up_vec=Vector((0, 0, 1)), length=0.34, width=0.22,
                    curl=0.18, detail_steps=16, add_midrib=False):
    """Append a true sculpted 3D smoothly-lobed oak leaf with arched blade, gentle V-fold, and rounded lobes."""
    origin = Vector(origin)
    f, r, u = _ortho_frame(Vector(dir_vec), Vector(up_vec))

    rows = []
    for i in range(detail_steps + 1):
        s = i / float(detail_steps)
        hw = oak_leaf_half_width(s) * width
        # Gentle natural arch along length + soft downward tip droop
        arch_z = math.sin(s * math.pi) * (length * 0.13) - (s * s) * (length * curl)
        center = origin + f * (s * length) + u * arch_z
        if i == 0 or i == detail_steps:
            v = bm.verts.new(center)
            rows.append([v])
        else:
            # 3 vertices across leaf width: soft V-cup along central midrib
            cup = hw * 0.14
            vl = bm.verts.new(center - r * hw + u * cup)
            vm = bm.verts.new(center - u * (hw * 0.05))
            vr = bm.verts.new(center + r * hw + u * cup)
            rows.append([vl, vm, vr])

    # Triangulate base & tip, quads along body
    v_start = rows[0][0]
    r1 = rows[1]
    bm.faces.new((v_start, r1[1], r1[0]))
    bm.faces.new((v_start, r1[2], r1[1]))

    for i in range(1, detail_steps - 1):
        a = rows[i]
        b = rows[i + 1]
        bm.faces.new((a[0], a[1], b[1], b[0]))
        bm.faces.new((a[1], a[2], b[2], b[1]))

    r_prev = rows[detail_steps - 1]
    v_end = rows[detail_steps][0]
    bm.faces.new((r_prev[0], r_prev[1], v_end))
    bm.faces.new((r_prev[1], r_prev[2], v_end))

    if add_midrib:
        # Raised woody midrib vein along underside/top for hero close-up leaves
        rib_pts = []
        rib_r = []
        for i in range(detail_steps):
            s = i / float(detail_steps)
            arch_z = math.sin(s * math.pi) * (length * 0.14) - (s * s) * (length * curl)
            rib_pts.append(origin + f * (s * length) + u * (arch_z - 0.008 * length))
            rib_r.append(length * (0.022 * (1.0 - 0.78 * s)))
        append_displaced_tube(bm, rib_pts, rib_r, segs=6, bark_amp=0.0, cap_ends=True)


def append_displaced_tube(bm, pts, radii, segs=16, bark_amp=0.0, bark_freq=6.0,
                          flute_count=0, flute_amp=0.0, cap_ends=True):
    """Sweep a smooth tube with optional 3D sculpted bark furrows, root fluting, and gnarled knots."""
    n = len(pts)
    if n < 2:
        return
    rings = []
    prev_n = None
    for i in range(n):
        p = Vector(pts[i])
        u_t = i / float(n - 1)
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
            nrm = prev_n - t * prev_n.dot(t)
            if nrm.length < 1e-5:
                nrm = Vector((0, 0, 1))
            nrm.normalize()
            b = t.cross(nrm).normalized()
        prev_n = nrm
        r_base = radii[i] if isinstance(radii, list) else float(radii)
        ring = []
        for k in range(segs):
            phi = (k / float(segs)) * 2.0 * math.pi
            r_cur = r_base
            if flute_count > 0 and flute_amp > 0.0:
                # Root-buttress vertical fluting strongest at bottom
                flute_w = (1.0 - u_t) ** 1.6
                r_cur *= (1.0 + flute_amp * flute_w * math.cos(phi * flute_count + u_t * 1.4))
            if bark_amp > 0.0:
                # Anisotropic longitudinal bark ridges in 3D world space!
                dir_r = nrm * math.cos(phi) + b * math.sin(phi)
                wp = p + dir_r * r_base
                nv = noise.noise(Vector((wp.x * bark_freq, wp.y * bark_freq, wp.z * (bark_freq * 0.28))))
                ridge = 1.0 - abs(nv) * 1.6
                r_cur *= (1.0 + bark_amp * (ridge - 0.35))
            off = nrm * (r_cur * math.cos(phi)) + b * (r_cur * math.sin(phi))
            ring.append(bm.verts.new(p + off))
        rings.append(ring)

    for i in range(n - 1):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(segs):
            kn = (k + 1) % segs
            bm.faces.new((r0[k], r1[k], r1[kn], r0[kn]))
    if cap_ends:
        try:
            bm.faces.new(list(reversed(rings[0])))
        except ValueError:
            pass
        try:
            bm.faces.new(rings[-1])
        except ValueError:
            pass


def append_fern_frond(bm, base, yaw, length=0.72, arch=0.35, pairs=10):
    """Sculpted arching forest fern frond with paired angled pinnae leaflets."""
    base = Vector(base)
    ca, sa = math.cos(yaw), math.sin(yaw)
    fwd = Vector((ca, sa, 0.0))
    right = Vector((-sa, ca, 0.0))
    up = Vector((0.0, 0.0, 1.0))

    # Central stem (rachis)
    pts = []
    rads = []
    for i in range(pairs + 2):
        u = i / float(pairs + 1)
        p = base + fwd * (u * length) + up * (math.sin(u * math.pi * 0.82) * length * arch + 0.04)
        pts.append(p)
        rads.append(0.012 * (1.0 - 0.75 * u))
    append_displaced_tube(bm, pts, rads, segs=4, cap_ends=False)

    # Angled pinnae blades along both sides
    for i in range(1, pairs + 1):
        u = i / float(pairs + 1)
        p = pts[i]
        env = math.sin(u * math.pi) ** 0.7
        plen = length * 0.24 * env
        pw = length * 0.048 * env
        for side in (-1.0, 1.0):
            pdir = (right * side * 0.85 + fwd * 0.42 + up * 0.12).normalized()
            p_mid = p + pdir * (plen * 0.55) + up * (pw * 0.35)
            p_tip = p + pdir * plen
            v0 = bm.verts.new(p)
            v1 = bm.verts.new(p_mid + fwd * pw)
            v2 = bm.verts.new(p_tip)
            v3 = bm.verts.new(p_mid - fwd * pw)
            bm.faces.new((v0, v1, v2, v3))


def append_displaced_sphere(bm, center, radius, subdiv=2, scale=(1, 1, 1),
                            noise_amp=0.14, noise_freq=2.2, seed_off=(0, 0, 0)):
    """Smooth organic rock/cell/lobe displaced by continuous 3D Perlin noise (zero random spikes!)."""
    sub = bmesh.new()
    bmesh.ops.create_icosphere(sub, subdivisions=subdiv, radius=radius)
    so = Vector(seed_off)
    c = Vector(center)
    for v in sub.verts:
        n_val = noise.noise(v.co * noise_freq + so) + 0.45 * noise.noise(v.co * (noise_freq * 2.1) - so)
        disp = 1.0 + noise_amp * n_val
        v.co = Vector((
            v.co.x * scale[0] * disp + c.x,
            v.co.y * scale[1] * disp + c.y,
            v.co.z * scale[2] * disp + c.z,
        ))
    me = bpy.data.meshes.new("_tmp_dsp")
    sub.to_mesh(me)
    sub.free()
    bm.from_mesh(me)
    bpy.data.meshes.remove(me)


def create_metaball_mesh_object(name, elements, resolution=0.065, threshold=0.6, mat=None, auto_angle=65.0):
    """
    Create a true fused solvent-accessible / biological organic surface using Blender 4.0 Metaballs!
    elements: list of (pos_xyz, radius) or (pos_xyz, radius, type_str, size_xyz, rot_euler)
    """
    mb = bpy.data.metaballs.new(name + "_mb")
    mb.resolution = resolution
    mb.render_resolution = resolution
    mb.threshold = threshold

    for item in elements:
        el = mb.elements.new()
        el.co = Vector(item[0])
        el.radius = float(item[1])
        if len(item) >= 3 and item[2]:
            el.type = item[2]  # 'BALL', 'CAPSULE', 'ELLIPSOID', 'CUBE'
        if len(item) >= 4 and item[3]:
            el.size_x, el.size_y, el.size_z = item[3]
        if len(item) >= 5 and item[4]:
            el.rotation = Euler(item[4], 'XYZ').to_quaternion()

    mb_obj = bpy.data.objects.new(name + "_mbobj", mb)
    bpy.context.collection.objects.link(mb_obj)
    bpy.context.view_layer.update()

    depsgraph = bpy.context.evaluated_depsgraph_get()
    eval_obj = mb_obj.evaluated_get(depsgraph)
    mesh = bpy.data.meshes.new_from_object(eval_obj)
    mesh.name = name

    # Cleanly remove temporary metaball object/data
    bpy.data.objects.remove(mb_obj, do_unlink=True)
    bpy.data.metaballs.remove(mb)

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    if mat:
        obj.data.materials.append(mat)
    n = len(mesh.polygons)
    if n > 0:
        mesh.polygons.foreach_set("use_smooth", [True] * n)
    if hasattr(mesh, "use_auto_smooth"):
        mesh.use_auto_smooth = True
        mesh.auto_smooth_angle = math.radians(auto_angle)
    mesh.update()
    return obj
