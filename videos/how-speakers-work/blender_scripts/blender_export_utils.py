"""Shared Blender 4.0 -> c_vulkan (.bmesh) mesh & material export utilities."""
import math
import struct
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, base_color, roughness=0.4, metallic=0.0,
             emissive=(0.0, 0.0, 0.0), emissive_strength=0.0,
             alpha=1.0, glass_fresnel=0.0, unlit=0.0):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (base_color[0], base_color[1], base_color[2], 1.0)
        bsdf.inputs["Roughness"].default_value = roughness
        bsdf.inputs["Metallic"].default_value = metallic
        if "Alpha" in bsdf.inputs:
            bsdf.inputs["Alpha"].default_value = alpha
        if "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (emissive[0], emissive[1], emissive[2], 1.0)
            bsdf.inputs["Emission Strength"].default_value = emissive_strength
    # Store exact c_vulkan PBR metadata on material custom properties
    mat["vk_base"] = [float(base_color[0]), float(base_color[1]), float(base_color[2]), float(alpha)]
    mat["vk_emis"] = [float(emissive[0]), float(emissive[1]), float(emissive[2]), float(emissive_strength)]
    mat["vk_params"] = [float(roughness), float(metallic), float(glass_fresnel), float(unlit)]
    return mat


def assign_mat(obj, mat):
    if obj.data.materials:
        obj.data.materials[0] = mat
    else:
        obj.data.materials.append(mat)


def set_smooth_weighted(obj, auto_angle_deg=38.0):
    mesh = obj.data
    n = len(mesh.polygons)
    if n > 0:
        mesh.polygons.foreach_set("use_smooth", [True] * n)
    if hasattr(mesh, "use_auto_smooth"):
        mesh.use_auto_smooth = True
        mesh.auto_smooth_angle = math.radians(auto_angle_deg)
    mesh.update()


def create_lathe_object(name, profile_rz, segs=72, theta_start=0.0, theta_len=2.0 * math.pi,
                        cap_ends=False, mat=None, closed_profile=True):
    """
    Create a smooth surface of revolution around Blender's Z axis.
    profile_rz: list of (radius, z) tuples.
    If theta_len < 2*pi and cap_ends=True and closed_profile=True, caps both cut faces cleanly!
    """
    bm = bmesh.new()
    full_circle = (abs(theta_len - 2.0 * math.pi) < 1e-4)
    n_rings = segs if full_circle else (segs + 1)
    n_prof = len(profile_rz)

    rings = []
    for i in range(n_rings):
        t = (i / float(segs)) * theta_len + theta_start
        ct, st = math.cos(t), math.sin(t)
        ring = []
        for r, z in profile_rz:
            v = bm.verts.new((r * ct, r * st, z))
            ring.append(v)
        rings.append(ring)

    bm.verts.ensure_lookup_table()
    n_seg_edges = n_prof if closed_profile else (n_prof - 1)
    for i in range(segs):
        r0 = rings[i]
        r1 = rings[(i + 1) % n_rings]
        for j in range(n_seg_edges):
            jn = (j + 1) % n_prof
            v00, v01 = r0[j], r0[jn]
            v11, v10 = r1[jn], r1[j]
            if (v00.co - v01.co).length < 1e-6 or (v10.co - v11.co).length < 1e-6:
                continue
            try:
                bm.faces.new((v00, v10, v11, v01))
            except ValueError:
                pass

    if not full_circle and cap_ends and closed_profile and n_prof >= 3:
        try:
            bm.faces.new(rings[0])
        except ValueError:
            pass
        try:
            bm.faces.new(list(reversed(rings[-1])))
        except ValueError:
            pass

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    if mat:
        assign_mat(obj, mat)
    set_smooth_weighted(obj, 35.0)
    return obj


def bisect_cutaway(obj, plane_co=(0.0, 0.0, 0.0), plane_no=(0.0, -1.0, 0.0), fill=True):
    """Duplicate object and slice away half (keeping side opposite plane_no), capping cut face."""
    dup = obj.copy()
    dup.data = obj.data.copy()
    dup.name = obj.name + "_cut"
    bpy.context.collection.objects.link(dup)

    bm = bmesh.new()
    bm.from_mesh(dup.data)
    # Transform plane to local space
    inv = dup.matrix_world.inverted()
    p_co = inv @ Vector(plane_co)
    p_no = (inv.to_3x3().transposed().inverted() @ Vector(plane_no)).normalized()

    geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
    bmesh.ops.bisect_plane(
        bm,
        geom=geom,
        plane_co=p_co,
        plane_no=p_no,
        clear_outer=True,
        clear_inner=False,
        use_snap_center=False,
    )
    if fill:
        # Fill boundary loops lying on the cut plane
        cut_edges = [
            e for e in bm.edges
            if e.is_boundary
            and abs((e.verts[0].co - p_co).dot(p_no)) < 1e-3
            and abs((e.verts[1].co - p_co).dot(p_no)) < 1e-3
        ]
        if cut_edges:
            try:
                bmesh.ops.contextual_create(bm, geom=cut_edges)
            except Exception:
                pass
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(dup.data)
    bm.free()
    set_smooth_weighted(dup, 35.0)
    return dup


def export_bmesh(objects, out_path: Path, axis_mode="z_to_y"):
    """
    Export list of Blender mesh objects to compact binary .bmesh for c_vulkan.
    axis_mode:
      "z_to_y": Blender (X, Y, Z_up) -> Vulkan (X, Z, -Y) [right-handed, Y-up]
      "identity": keep Blender coords
    """
    out_path.parent.mkdir(parents=True, exist_ok=True)
    depsgraph = bpy.context.evaluated_depsgraph_get()

    parts_bytes = []
    valid_count = 0

    for obj in objects:
        if obj.type != "MESH":
            continue
        eval_obj = obj.evaluated_get(depsgraph)
        mesh = eval_obj.to_mesh()
        mesh.calc_normals_split()
        mesh.calc_loop_triangles()

        mat_world = eval_obj.matrix_world
        norm_mat = mat_world.to_3x3().inverted().transposed()

        # Deduplicate split vertices by (pos, normal) quantized
        vert_map = {}
        verts = []
        indices = []

        for tri in mesh.loop_triangles:
            tri_idx = []
            for li in tri.loops:
                loop = mesh.loops[li]
                v_co = mat_world @ mesh.vertices[loop.vertex_index].co
                n_co = (norm_mat @ loop.normal).normalized()
                if axis_mode == "z_to_y":
                    px, py, pz = v_co.x, v_co.z, -v_co.y
                    nx, ny, nz = n_co.x, n_co.z, -n_co.y
                else:
                    px, py, pz = v_co.x, v_co.y, v_co.z
                    nx, ny, nz = n_co.x, n_co.y, n_co.z
                key = (
                    round(px, 5), round(py, 5), round(pz, 5),
                    round(nx, 4), round(ny, 4), round(nz, 4),
                )
                idx = vert_map.get(key)
                if idx is None:
                    idx = len(verts)
                    vert_map[key] = idx
                    verts.append((px, py, pz, nx, ny, nz))
                tri_idx.append(idx)
            indices.extend(tri_idx)

        eval_obj.to_mesh_clear()
        if not indices:
            continue

        # Extract PBR material params
        base = (0.7, 0.7, 0.7, 1.0)
        emis = (0.0, 0.0, 0.0, 0.0)
        params = (0.45, 0.0, 0.0, 0.0)
        if obj.data.materials and obj.data.materials[0]:
            m = obj.data.materials[0]
            if "vk_base" in m:
                base = tuple(m["vk_base"])
            if "vk_emis" in m:
                emis = tuple(m["vk_emis"])
            if "vk_params" in m:
                params = tuple(m["vk_params"])

        name_b = obj.name.encode("utf-8")[:63]
        name_b = name_b + b"\x00" * (64 - len(name_b))

        buf = bytearray()
        buf.extend(name_b)
        buf.extend(struct.pack("<4f4f4f", *base, *emis, *params))
        buf.extend(struct.pack("<2I", len(verts), len(indices)))
        for v in verts:
            buf.extend(struct.pack("<6f", *v))
        buf.extend(struct.pack(f"<{len(indices)}I", *indices))
        parts_bytes.append(bytes(buf))
        valid_count += 1

    with open(out_path, "wb") as f:
        f.write(b"BMSH")
        f.write(struct.pack("<I", valid_count))
        for pb in parts_bytes:
            f.write(pb)

    total_kb = out_path.stat().st_size / 1024.0
    print(f"[EXPORT] {out_path.name}: {valid_count} parts, {total_kb:.1f} KB")
