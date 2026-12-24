#ifndef VK_CINEMA_H
#define VK_CINEMA_H

#include <stdint.h>
#include <vulkan/vulkan.h>
#include "math3d.h"
#include "vk_engine.h"

#define CIN_SHADOW_SIZE 2048
#define CIN_MAX_MESHES  256
#define CIN_MAX_MATS    32
#define CIN_MAX_BGS     128
#define CIN_MAX_SLABS   8
#define CIN_MAX_PARTS   64

typedef struct {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
    float ao, tint;
} CinVertex; // 40 bytes

typedef struct {
    Mat4 viewProj;
    Mat4 lightViewProj;
    Vec4 camPos;
    Vec4 camRight;
    Vec4 camUp;
    Vec4 sunDir;       // xyz = toward sun, w = sunIntensity
    Vec4 sunColor;     // rgb = linear sunlight color, w = shadowStrength
    Vec4 skyZenith;    // rgb = upper sky hemisphere, w = envIntensity
    Vec4 skyHorizon;   // rgb = horizon / aerial fog color, w = sssBoost
    Vec4 groundBounce; // rgb = lower bounce color, w = normalStrength
    Vec4 dofParams;    // x = focusDist, y = focusRange, z = maxBokehPx, w = bloomStrength
    Vec4 envParams;    // x = envMode, y = fogStart, z = fogEnd, w = timeSec
    Vec4 pointLight;   // xyz = world pos, w = intensity
    Vec4 pointColor;   // rgb = color, w = radius
} CinFrameUBO;

typedef struct {
    Mat4 model;
    Vec4 baseColor;
    Vec4 emissive;
    Vec4 matParams; // x=roughScale, y=metallic, z=mode(0=std,1=foliageCutout,2=glass,3=bio,4=terrainBlend), w=uvScale
} CinPush;

typedef struct {
    VkImage img;
    VkDeviceMemory mem;
    VkImageView view;
    uint32_t w, h;
} CinTex;

typedef struct {
    char key[32];
    CinTex alb;
    CinTex nrm;
    VkDescriptorSet set;
} CinMaterial;

typedef struct {
    VkBuffer vbuf, ibuf;
    VkDeviceMemory vmem, imem;
    CinVertex *vptr;
    uint32_t *iptr;
    uint32_t vcap, vused, icap, iused;
} CinSlab;

typedef struct {
    int slab_id;
    int32_t vertex_offset;
    uint32_t first_index;
    uint32_t index_count;
} CinGpuMesh;

typedef struct {
    char name[64];
    char mat_key[32];
    int mesh_id;
    int mat_id;
    Vec4 base_color;
    Vec4 emissive;
    Vec4 mat_params;
} CinPart;

typedef struct {
    CinPart parts[CIN_MAX_PARTS];
    int count;
} CinModel;

typedef struct {
    uint32_t width, height;

    VkInstance instance;
    VkPhysicalDevice phys_dev;
    VkDevice device;
    uint32_t queue_family;
    VkQueue queue;
    VkCommandPool cmd_pool;
    VkCommandBuffer cmd;
    VkFence fence;

    // Samplers
    VkSampler samp_repeat;
    VkSampler samp_clamp;
    VkSampler samp_shadow;

    // Pass 1: 2048x2048 Sun Shadow Map (D32_SFLOAT)
    CinTex shadow_depth;
    VkRenderPass rp_shadow;
    VkFramebuffer fb_shadow;

    // Pass 2: 1920x1080 HDR Scene Color (R16G16B16A16_SFLOAT) + Depth (D32_SFLOAT, sampled for DoF!)
    CinTex hdr_color;
    CinTex hdr_depth;
    VkRenderPass rp_scene;
    VkFramebuffer fb_scene;

    // Pass 3: 1920x1080 LDR Post-Process Target (R8G8B8A8_UNORM) -> readback buffer
    CinTex ldr_color;
    VkRenderPass rp_post;
    VkFramebuffer fb_post;

    VkBuffer readback_buf;
    VkDeviceMemory readback_mem;
    uint8_t *readback_ptr;

    VkBuffer ubo_buf;
    VkDeviceMemory ubo_mem;
    CinFrameUBO *ubo_ptr;

    // Descriptor layouts & sets
    VkDescriptorSetLayout dsl_frame; // set 0: UBO + shadowMap + backdrop
    VkDescriptorSetLayout dsl_mat;   // set 1: albedo + normalRough
    VkDescriptorSetLayout dsl_post;  // set 2: hdrColor + hdrDepth
    VkDescriptorPool desc_pool;

    VkDescriptorSet frame_sets[CIN_MAX_BGS]; // 1 frame set per loaded backdrop
    CinTex backdrops[CIN_MAX_BGS];
    int bg_count;
    int active_bg;

    VkDescriptorSet post_set;

    CinMaterial mats[CIN_MAX_MATS];
    int mat_count;

    // Pipelines
    VkPipelineLayout pl_shadow;
    VkPipelineLayout pl_scene;
    VkPipelineLayout pl_bg;
    VkPipelineLayout pl_glow;
    VkPipelineLayout pl_post;

    VkPipeline pipe_shadow;
    VkPipeline pipe_bg;
    VkPipeline pipe_opaque;
    VkPipeline pipe_trans;
    VkPipeline pipe_glow;
    VkPipeline pipe_post;

    int active_pipe; // 0=none,1=shadow,2=bg,3=opaque,4=trans,5=glow,6=post
    int active_slab;
    int active_mat;

    CinSlab slabs[CIN_MAX_SLABS];
    int slab_count;
    CinGpuMesh meshes[CIN_MAX_MESHES];
    int mesh_count;
} VkCinema;

// Orthographic projection matrix helper for sun shadow map (Vulkan Z in [0,1])
static inline Mat4 m4_ortho_vk(float l, float r, float b, float t, float zn, float zf) {
    Mat4 m = {{0}};
    m.m[0]  = 2.0f / (r - l);
    m.m[5]  = -2.0f / (t - b); // Vulkan Y-down
    m.m[10] = 1.0f / (zn - zf);
    m.m[12] = -(r + l) / (r - l);
    m.m[13] = (t + b) / (t - b);
    m.m[14] = zn / (zn - zf);
    m.m[15] = 1.0f;
    return m;
}

int vk_cinema_init(VkCinema *c, uint32_t width, uint32_t height);
void vk_cinema_destroy(VkCinema *c);

int vk_cinema_load_material(VkCinema *c, const char *key, const char *alb_ctex, const char *nrm_ctex);
int vk_cinema_find_material(const VkCinema *c, const char *key);
int vk_cinema_load_backdrop(VkCinema *c, const char *ctex_path);

int vk_cinema_upload_mesh(VkCinema *c, const CinVertex *verts, uint32_t vcount, const uint32_t *indices, uint32_t icount);
int vk_cinema_load_model(VkCinema *c, CinModel *out, const char *cmesh_path);

void vk_cinema_begin_frame(VkCinema *c, const CinFrameUBO *ubo, int bg_idx);
void vk_cinema_begin_frame_25d(VkCinema *c, const CinFrameUBO *ubo, int bg_idx);
void vk_cinema_draw_shadow(VkCinema *c, int mesh_id, int mat_id, const CinPush *push);
void vk_cinema_begin_scene_pass(VkCinema *c);
void vk_cinema_draw_mesh(VkCinema *c, int mesh_id, int mat_id, const CinPush *push, int transparent);
void vk_cinema_draw_glow(VkCinema *c, const GlowPush *push);
uint8_t *vk_cinema_finish_post_readback(VkCinema *c);

void cin_model_draw_shadow(VkCinema *c, const CinModel *m, Mat4 model);
void cin_model_draw_part(VkCinema *c, const CinModel *m, int part_idx, Mat4 model, float alpha_scale, int shadow_only);

#endif // VK_CINEMA_H
