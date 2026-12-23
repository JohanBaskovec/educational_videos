#ifndef VK_ENGINE_H
#define VK_ENGINE_H

#include <stdint.h>
#include <vulkan/vulkan.h>
#include "math3d.h"
#include "mesh.h"

#define MAX_GPU_MESHES 256

typedef struct {
    Mat4 viewProj;
    Vec4 camPos;
    Vec4 camRight;
    Vec4 camUp;
    Vec4 bulbLight; // xyz = world pos, w = intensity
} FrameUBO;

typedef struct {
    Mat4 model;
    Vec4 baseColor;  // rgb = albedo, a = opacity
    Vec4 emissive;   // rgb = emissive color, a = intensity
    Vec4 matParams;  // x = roughness, y = metallic, z = glassFresnel, w = unlit
} PbrPush;

typedef struct {
    Vec4 centerAndSize; // xyz = world pos, w = radius
    Vec4 colorInner;    // rgb = core color, a = opacity
    Vec4 colorOuter;    // rgb = halo color, a = 0
} GlowPush;

#define MAX_GPU_SLABS 8

typedef struct {
    VkBuffer vbuf;
    VkDeviceMemory vmem;
    Vertex *vptr;
    uint32_t vcap;
    uint32_t vused;

    VkBuffer ibuf;
    VkDeviceMemory imem;
    uint32_t *iptr;
    uint32_t icap;
    uint32_t iused;
} GpuSlab;

typedef struct {
    int slab_id;
    int32_t vertex_offset;
    uint32_t first_index;
    uint32_t index_count;
} GpuMesh;

typedef struct {
    uint32_t width;
    uint32_t height;
    VkSampleCountFlagBits msaa;

    VkInstance instance;
    VkPhysicalDevice phys_dev;
    VkDevice device;
    uint32_t queue_family;
    VkQueue queue;

    VkCommandPool cmd_pool;
    VkCommandBuffer cmd;
    VkFence fence;

    // Offscreen images (optional MSAA color + resolved RGBA8 color + depth)
    VkImage msaa_img;
    VkDeviceMemory msaa_mem;
    VkImageView msaa_view;

    VkImage color_img;
    VkDeviceMemory color_mem;
    VkImageView color_view;

    VkImage depth_img;
    VkDeviceMemory depth_mem;
    VkImageView depth_view;

    VkRenderPass render_pass;
    VkFramebuffer framebuffer;

    // Host-visible staging buffer for zero-copy readback to Cairo/FFmpeg
    VkBuffer readback_buf;
    VkDeviceMemory readback_mem;
    uint8_t *readback_ptr;

    // Per-frame UBO
    VkBuffer ubo_buf;
    VkDeviceMemory ubo_mem;
    FrameUBO *ubo_ptr;

    VkDescriptorSetLayout desc_layout;
    VkDescriptorPool desc_pool;
    VkDescriptorSet desc_set;

    VkPipelineLayout pbr_layout;
    VkPipelineLayout glow_layout;
    VkPipeline pipe_opaque;
    VkPipeline pipe_trans;
    VkPipeline pipe_glow;

    int active_pipe; // 0=none, 1=opaque, 2=trans, 3=glow
    int active_slab; // currently bound mega-slab (-1=none)

    GpuSlab slabs[MAX_GPU_SLABS];
    int slab_count;

    GpuMesh meshes[MAX_GPU_MESHES];
    int mesh_count;
} VkEngine;

#include <stdio.h>
FILE *vk_fopen_exe_rel(const char *rel_path, const char *mode);

int vk_engine_init(VkEngine *vk, uint32_t width, uint32_t height, VkSampleCountFlagBits msaa);
void vk_engine_destroy(VkEngine *vk);

int vk_engine_upload_mesh(VkEngine *vk, const MeshData *mesh);

void vk_engine_begin_frame(VkEngine *vk, const FrameUBO *ubo);
void vk_engine_draw_mesh(VkEngine *vk, int mesh_id, const PbrPush *push, int transparent);
void vk_engine_draw_glow(VkEngine *vk, const GlowPush *push);
uint8_t *vk_engine_end_frame_readback(VkEngine *vk);

#endif // VK_ENGINE_H
