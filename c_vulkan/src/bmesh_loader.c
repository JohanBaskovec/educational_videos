#include "bmesh_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int bmesh_load(VkEngine *vk, BmeshModel *out, const char *path) {
    memset(out, 0, sizeof(*out));
    FILE *f = vk_fopen_exe_rel(path, "rb");
    if (!f) {
        fprintf(stderr, "bmesh_load: failed to open %s\n", path);
        return -1;
    }

    char magic[4];
    uint32_t part_count = 0;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "BMSH", 4) != 0 ||
        fread(&part_count, sizeof(uint32_t), 1, f) != 1) {
        fprintf(stderr, "bmesh_load: invalid header in %s\n", path);
        fclose(f);
        return -1;
    }

    if (part_count > BMESH_MAX_PARTS) part_count = BMESH_MAX_PARTS;

    for (uint32_t p = 0; p < part_count; p++) {
        BmeshPart *bp = &out->parts[out->count];
        float base[4], emis[4], params[4];
        uint32_t vcount = 0, icount = 0;

        if (fread(bp->name, 1, 64, f) != 64 ||
            fread(base, sizeof(float), 4, f) != 4 ||
            fread(emis, sizeof(float), 4, f) != 4 ||
            fread(params, sizeof(float), 4, f) != 4 ||
            fread(&vcount, sizeof(uint32_t), 1, f) != 1 ||
            fread(&icount, sizeof(uint32_t), 1, f) != 1) {
            fprintf(stderr, "bmesh_load: truncated part %u in %s\n", p, path);
            fclose(f);
            return -1;
        }
        bp->name[63] = '\0';
        bp->base_color = v4(base[0], base[1], base[2], base[3]);
        bp->emissive = v4(emis[0], emis[1], emis[2], emis[3]);
        bp->mat_params = v4(params[0], params[1], params[2], params[3]);

        MeshData md;
        mesh_init(&md);
        md.verts = (Vertex *)malloc(sizeof(Vertex) * vcount);
        md.indices = (uint32_t *)malloc(sizeof(uint32_t) * icount);
        md.vert_count = md.vert_cap = vcount;
        md.index_count = md.index_cap = icount;

        if (!md.verts || !md.indices ||
            fread(md.verts, sizeof(Vertex), vcount, f) != vcount ||
            fread(md.indices, sizeof(uint32_t), icount, f) != icount) {
            fprintf(stderr, "bmesh_load: truncated geometry in %s (%s)\n", path, bp->name);
            mesh_free(&md);
            fclose(f);
            return -1;
        }

        bp->mesh_id = vk_engine_upload_mesh(vk, &md);
        mesh_free(&md);
        if (bp->mesh_id < 0) {
            fprintf(stderr, "bmesh_load: GPU upload failed for %s\n", bp->name);
            fclose(f);
            return -1;
        }
        out->count++;
    }

    fclose(f);
    return 0;
}

int bmesh_find(const BmeshModel *m, const char *name) {
    for (int i = 0; i < m->count; i++) {
        if (strcmp(m->parts[i].name, name) == 0) return i;
    }
    return -1;
}

void bmesh_draw_part(VkEngine *vk, const BmeshModel *m, int part_idx, Mat4 model, float alpha_scale) {
    if (part_idx < 0 || part_idx >= m->count) return;
    const BmeshPart *bp = &m->parts[part_idx];
    float a = bp->base_color.w * alpha_scale;
    if (a <= 0.01f) return;
    PbrPush push;
    push.model = model;
    push.baseColor = v4(bp->base_color.x, bp->base_color.y, bp->base_color.z, a);
    push.emissive = bp->emissive;
    push.matParams = bp->mat_params;
    int trans = (a < 0.99f || bp->mat_params.z > 0.5f) ? 1 : 0;
    vk_engine_draw_mesh(vk, bp->mesh_id, &push, trans);
}

void bmesh_draw_part_tint(VkEngine *vk, const BmeshModel *m, int part_idx, Mat4 model,
                          Vec4 base_override, Vec4 emis_override, float alpha_scale) {
    if (part_idx < 0 || part_idx >= m->count) return;
    const BmeshPart *bp = &m->parts[part_idx];
    float a = base_override.w * alpha_scale;
    if (a <= 0.01f) return;
    PbrPush push;
    push.model = model;
    push.baseColor = v4(base_override.x, base_override.y, base_override.z, a);
    push.emissive = emis_override;
    push.matParams = bp->mat_params;
    int trans = (a < 0.99f || bp->mat_params.z > 0.5f) ? 1 : 0;
    vk_engine_draw_mesh(vk, bp->mesh_id, &push, trans);
}
