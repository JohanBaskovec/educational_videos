#ifndef BMESH_LOADER_H
#define BMESH_LOADER_H

#include "vk_engine.h"

#define BMESH_MAX_PARTS 64

typedef struct {
    char name[64];
    int mesh_id;
    Vec4 base_color;
    Vec4 emissive;
    Vec4 mat_params;
} BmeshPart;

typedef struct {
    BmeshPart parts[BMESH_MAX_PARTS];
    int count;
} BmeshModel;

int bmesh_load(VkEngine *vk, BmeshModel *out, const char *path);
int bmesh_find(const BmeshModel *m, const char *name);
void bmesh_draw_part(VkEngine *vk, const BmeshModel *m, int part_idx, Mat4 model, float alpha_scale);
void bmesh_draw_part_tint(VkEngine *vk, const BmeshModel *m, int part_idx, Mat4 model,
                          Vec4 base_override, Vec4 emis_override, float alpha_scale);

#endif // BMESH_LOADER_H
