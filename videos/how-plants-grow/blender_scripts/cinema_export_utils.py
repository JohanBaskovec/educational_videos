"""
Cinema Vulkan (.cmesh) exporter for Blender 4.0:
- Computes TRUE raytraced Ambient Occlusion per vertex via Blender's accelerated BVHTree!
- Generates clean UVs (existing UV map, box-mapped organic UVs, planar terrain/cliff UVs, cylindrical UVs).
- Assigns per-island / per-leaf organic tint variation for natural foliage & biological richness.
- Writes compact binary CMSH files consumed directly by c_vulkan/src/vk_cinema.c.
"""
import math
import random
import struct
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def make_cin_mat(name, mat_key="plain", base_color=(1.0, 1.0, 1.0), alpha=1.0,
                 emissive=(0.0, 0.0, 0.0), emissive_strength=0.0,
                 rough_scale=1.0, metallic=0.0, mode=0.0, uv_scale=1.0,
                 uv_mode="box", ao_strength=1.0, leaf_tint_var=False):
    mat = bpy.data.materials.new(name=name)
    mat["cin_key"] = mat_key
    mat["cin_base"] = [float(base_color[0]), float(base_color[1]), float(base_color[2]), float(alpha)]
    mat["cin_emis"] = [float(emissive[0]), float(emissive[1]), float(emissive[2]), float(emissive_strength)]
    mat["cin_params"] = [float(rough_scale), float(metallic), float(mode), float(uv_scale)]
    mat["cin_uv_mode"] = uv_mode
    mat["cin_ao_strength"] = float(ao_strength)
    mat["cin_leaf_tint"] = 1 if leaf_tint_var else 0
    return mat


def _fib_hemisphere_dirs(n=14):
    """Uniformly distributed cosine-weighted Fibonacci hemisphere directions around +Z."""
    dirs = []
    golden = math.pi * (3.0 - math.sqrt(5.0))
    for i in range(n):
        u = (i + 0.5) / float(n)
        z = math.sqrt(max(0.05, 1.0 - u * 0.92))
        r = math.sqrt(max(0.0, 1.0 - z * z))
        th = i * golden
        dirs.append(Vector((r * math.cos(th), r * math.sin(th), z)).normalized())
    return dirs


def _build_scene_bvh(objects, exclude_keys=("oak_leaf",)):
    """Build combined world-space BVHTree of opaque scene geometry for fast raytraced vertex AO."""
    depsgraph = bpy.context.evaluated_depsgraph_get()
    all_verts = []
    all_tris = []
    v_off = 0

    for obj in objects:
        if obj.type != "MESH":
            continue
        mat = obj.data.materials[0] if obj.data.materials else None
        if mat and mat.get("cin_key", "") in exclude_keys:
            continue
        if mat and mat["cin_base"][3] < 0.95:
            continue
        eval_obj = obj.evaluated_get(depsgraph)
        me = eval_obj.to_mesh()
        me.calc_loop_triangles()
        mw = obj.matrix_world
        for v in me.vertices:
            all_verts.append(mw @ v.co)
        for tri in me.loop_triangles:
            all_tris.append((tri.vertices[0] + v_off, tri.vertices[1] + v_off, tri.vertices[2] + v_off))
        v_off += len(me.vertices)
        eval_obj.to_mesh_clear()

    if not all_tris:
        return None
    return BVHTree.FromPolygons(all_verts, all_tris)


def _compute_vertex_ao(bvh, pos: Vector, nrm: Vector, hemi_dirs, max_dist=1.6, bias=0.015):
    if bvh is None:
        return 1.0
    n = nrm.normalized()
    up = Vector((0, 0, 1)) if abs(n.z) < 0.92 else Vector((1, 0, 0))
    t = up.cross(n).normalized()
    b = n.cross(t).normalized()
    orig = pos + n * bias
    hits = 0.0
    for hd in hemi_dirs:
        wdir = t * hd.x + b * hd.y + n * hd.z
        loc, _, _, dist = bvh.ray_cast(orig, wdir, max_dist)
        if loc is not None:
            # Closer occluders darken creases much more strongly
            hits += (1.0 - dist / max_dist) ** 0.75
    occ = hits / float(len(hemi_dirs))
    return max(0.18, min(1.0, 1.0 - occ * 1.15))


def _box_uv(p: Vector, n: Vector, scale=1.0):
    ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
    if az >= ax and az >= ay:
        return (p.x * scale, p.y * scale)
    elif ax >= ay:
        return (p.y * scale, p.z * scale)
    else:
        return (p.x * scale, p.z * scale)


def _cyl_uv(p: Vector, scale=1.0):
    ang = math.atan2(p.y, p.x) / (2.0 * math.pi) + 0.5
    return (ang * 3.0 * scale, p.z * scale)


def export_cmesh(objects, out_path: Path, axis_mode="z_to_y", ao_samples=12, ao_dist=1.65):
    """
    Export Blender mesh objects to Cinema Vulkan .cmesh with:
    - Exact UVs (existing Blender UV or box/planar/cylindrical projection)
    - Raytraced BVH Ambient Occlusion per vertex (plus canopy radial AO for foliage!)
    - Per-leaf / per-polygon organic tint variation
    """
    out_path.parent.mkdir(parents=True, exist_ok=True)
    depsgraph = bpy.context.evaluated_depsgraph_get()

    bvh = _build_scene_bvh(objects) if ao_samples > 0 else None
    hemi_dirs = _fib_hemisphere_dirs(ao_samples) if ao_samples > 0 else []

    parts_bytes = []
    valid_count = 0

    for obj in objects:
        if obj.type != "MESH":
            continue
        eval_obj = obj.evaluated_get(depsgraph)
        me = eval_obj.to_mesh()
        me.calc_loop_triangles()
        if len(me.loop_triangles) == 0:
            eval_obj.to_mesh_clear()
            continue

        mat = obj.data.materials[0] if obj.data.materials else None
        mat_key = mat.get("cin_key", "plain") if mat else "plain"
        base = list(mat["cin_base"]) if (mat and "cin_base" in mat) else [1.0, 1.0, 1.0, 1.0]
        emis = list(mat["cin_emis"]) if (mat and "cin_emis" in mat) else [0.0, 0.0, 0.0, 0.0]
        params = list(mat["cin_params"]) if (mat and "cin_params" in mat) else [1.0, 0.0, 0.0, 1.0]
        uv_mode = mat.get("cin_uv_mode", "box") if mat else "box"
        ao_str = float(mat.get("cin_ao_strength", 1.0)) if mat else 1.0
        is_leaf_tint = bool(mat.get("cin_leaf_tint", 0)) if mat else False

        mw = obj.matrix_world
        nmat = mw.to_3x3().inverted_safe().transposed()
        uv_layer = me.uv_layers.active.data if me.uv_layers.active else None

        # Precompute bounding center for foliage canopy-depth radial AO!
        if is_leaf_tint and len(me.vertices) > 0:
            xs = [(mw @ v.co).x for v in me.vertices]
            ys = [(mw @ v.co).y for v in me.vertices]
            zs = [(mw @ v.co).z for v in me.vertices]
            c_center = Vector(((min(xs) + max(xs)) * 0.5, (min(ys) + max(ys)) * 0.5, (min(zs) + max(zs)) * 0.5))
            c_rad = max(0.5, max(max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)) * 0.5)
        else:
            c_center, c_rad = Vector((0, 0, 0)), 1.0

        # Precompute per-vertex BVH raytraced AO once per unique mesh vertex (super fast!)
        vert_ao = [1.0] * len(me.vertices)
        if bvh is not None and ao_str > 0.01 and not is_leaf_tint:
            for vi, v in enumerate(me.vertices):
                wp = mw @ v.co
                wn = (nmat @ v.normal).normalized()
                raw_ao = _compute_vertex_ao(bvh, wp, wn, hemi_dirs, max_dist=ao_dist)
                vert_ao[vi] = 1.0 - (1.0 - raw_ao) * ao_str
        elif is_leaf_tint:
            # Volumetric canopy ambient occlusion: inner/lower leaves richly shaded, outer/upper leaves sunlit!
            for vi, v in enumerate(me.vertices):
                wp = mw @ v.co
                d = (wp - c_center).length / c_rad
                h_boost = max(0.0, min(1.0, (wp.z - (c_center.z - c_rad * 0.7)) / (c_rad * 1.4)))
                vert_ao[vi] = max(0.32, min(1.0, 0.36 + 0.44 * d + 0.30 * h_boost))

        verts_flat = []
        indices = []
        vmap = {}

        # Optional UV normalization for Sapling 'leafUV' (rescales u from [0.14, 0.86] -> [0.0, 1.0])
        u_min, u_max = 0.0, 1.0
        if uv_mode == "sapling_leaf" and uv_layer is not None:
            us = [d.uv.x for d in uv_layer]
            if us:
                u_min, u_max = min(us), max(us)
                if u_max - u_min < 1e-4:
                    u_min, u_max = 0.0, 1.0

        for tri in me.loop_triangles:
            # Deterministic organic per-polygon tint (for varied leaves/cells!)
            poly_id = tri.polygon_index
            tint_val = ((poly_id * 2654435761) & 0xFFFF) / 65535.0 if is_leaf_tint else 0.5

            for li in tri.loops:
                vi = me.loops[li].vertex_index
                wp = mw @ me.vertices[vi].co
                wn = (nmat @ me.loops[li].normal).normalized() if tri.use_smooth else (nmat @ tri.normal).normalized()
                if wn.length < 1e-6:
                    wn = Vector((0, 0, 1))

                if uv_mode == "sapling_leaf" and uv_layer is not None:
                    uv_raw = uv_layer[li].uv
                    u = (uv_raw.x - u_min) / (u_max - u_min)
                    v = 1.0 - uv_raw.y  # Flip Y so stem sits at base (v=1 in image), tip at top (v=0)!
                elif uv_mode == "keep" and uv_layer is not None:
                    uv_raw = uv_layer[li].uv
                    u, v = uv_raw.x, 1.0 - uv_raw.y
                elif uv_mode == "planar_xy":
                    u, v = wp.x * 0.28, wp.y * 0.28
                elif uv_mode == "planar_xz_cliff":
                    # Maps full subsoil cutaway cliff (x in [-7.2,7.2], z in [-3.0,0.72]) seamlessly onto subsoil photo!
                    u = max(0.0, min(1.0, (wp.x + 7.2) / 14.4))
                    v = max(0.0, min(1.0, 1.0 - (wp.z + 3.0) / 3.72))
                elif uv_mode == "cyl":
                    u, v = _cyl_uv(me.vertices[vi].co, 1.0)
                else:
                    u, v = _box_uv(wp, wn, 0.72)

                if axis_mode == "z_to_y":
                    px, py, pz = wp.x, wp.z, -wp.y
                    nx, ny, nz = wn.x, wn.z, -wn.y
                else:
                    px, py, pz = wp.x, wp.y, wp.z
                    nx, ny, nz = wn.x, wn.y, wn.z

                ao = vert_ao[vi]
                key = (vi, round(nx, 3), round(ny, 3), round(nz, 3), round(u, 4), round(v, 4), round(tint_val, 3))
                idx = vmap.get(key)
                if idx is None:
                    idx = len(verts_flat) // 10
                    vmap[key] = idx
                    verts_flat.extend((px, py, pz, nx, ny, nz, u, v, ao, tint_val))
                indices.append(idx)

        eval_obj.to_mesh_clear()

        vc = len(verts_flat) // 10
        ic = len(indices)
        name_b = obj.name.encode("utf-8")[:63].ljust(64, b"\x00")
        key_b = mat_key.encode("utf-8")[:31].ljust(32, b"\x00")
        hdr = (
            name_b + key_b
            + struct.pack("<4f4f4fII", *base, *emis, *params, vc, ic)
        )
        vbuf = struct.pack(f"<{len(verts_flat)}f", *verts_flat)
        ibuf = struct.pack(f"<{ic}I", *indices)
        parts_bytes.append(hdr + vbuf + ibuf)
        valid_count += 1

    with open(out_path, "wb") as f:
        f.write(b"CMSH")
        f.write(struct.pack("<I", valid_count))
        for pb in parts_bytes:
            f.write(pb)

    kb = out_path.stat().st_size / 1024.0
    print(f"[CMESH] {out_path.name}: {valid_count} parts, {kb:.1f} KB (BVH AO={'ON' if bvh else 'OFF'})")
