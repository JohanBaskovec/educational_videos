#define _POSIX_C_SOURCE 200809L
#include "vk_cinema.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VK_CHECK(expr) do { \
    VkResult _r = (expr); \
    if (_r != VK_SUCCESS) { \
        fprintf(stderr, "[CinemaVK] Vulkan error %d at %s:%d (%s)\n", (int)_r, __FILE__, __LINE__, #expr); \
        return -1; \
    } \
} while (0)

static uint32_t cin_find_mem(VkPhysicalDevice phys, uint32_t bits, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) {
        if ((bits & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & props) == props)) return i;
    }
    fprintf(stderr, "[CinemaVK] Failed to find memory type\n");
    exit(1);
}

static int cin_create_buf(VkCinema *c, VkDeviceSize sz, VkBufferUsageFlags usage,
                          VkMemoryPropertyFlags props, VkBuffer *buf, VkDeviceMemory *mem) {
    VkBufferCreateInfo bi = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz,
        .usage = usage, .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    VK_CHECK(vkCreateBuffer(c->device, &bi, NULL, buf));
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(c->device, *buf, &req);
    VkMemoryAllocateInfo ai = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = cin_find_mem(c->phys_dev, req.memoryTypeBits, props),
    };
    VK_CHECK(vkAllocateMemory(c->device, &ai, NULL, mem));
    VK_CHECK(vkBindBufferMemory(c->device, *buf, *mem, 0));
    return 0;
}

static uint32_t cin_calc_mips(uint32_t w, uint32_t h) {
    uint32_t m = 1;
    uint32_t d = (w > h) ? w : h;
    while (d > 1) { d >>= 1; m++; }
    return m;
}

static int cin_create_tex_empty(VkCinema *c, uint32_t w, uint32_t h, uint32_t mip_levels, VkFormat fmt,
                                VkImageUsageFlags usage, VkImageAspectFlags aspect, CinTex *out) {
    memset(out, 0, sizeof(*out));
    out->w = w; out->h = h;
    if (mip_levels < 1) mip_levels = 1;
    VkImageCreateInfo ii = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D, .format = fmt,
        .extent = {w, h, 1}, .mipLevels = mip_levels, .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = usage, .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VK_CHECK(vkCreateImage(c->device, &ii, NULL, &out->img));
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(c->device, out->img, &req);
    VkMemoryAllocateInfo ai = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = cin_find_mem(c->phys_dev, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
    };
    VK_CHECK(vkAllocateMemory(c->device, &ai, NULL, &out->mem));
    VK_CHECK(vkBindImageMemory(c->device, out->img, out->mem, 0));
    VkImageViewCreateInfo vi = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = out->img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = fmt,
        .subresourceRange = { .aspectMask = aspect, .baseMipLevel = 0, .levelCount = mip_levels, .layerCount = 1 },
    };
    VK_CHECK(vkCreateImageView(c->device, &vi, NULL, &out->view));
    return 0;
}

static void cin_destroy_tex(VkCinema *c, CinTex *t) {
    if (t->view) vkDestroyImageView(c->device, t->view, NULL);
    if (t->img) vkDestroyImage(c->device, t->img, NULL);
    if (t->mem) vkFreeMemory(c->device, t->mem, NULL);
    memset(t, 0, sizeof(*t));
}

static int cin_upload_rgba_tex(VkCinema *c, const uint8_t *rgba, uint32_t w, uint32_t h, CinTex *out) {
    uint32_t mips = (w > 1 && h > 1) ? cin_calc_mips(w, h) : 1;
    VkImageUsageFlags usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    if (mips > 1) usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (cin_create_tex_empty(c, w, h, mips, VK_FORMAT_R8G8B8A8_UNORM, usage, VK_IMAGE_ASPECT_COLOR_BIT, out) != 0) return -1;

    VkDeviceSize sz = (VkDeviceSize)w * h * 4;
    VkBuffer stg;
    VkDeviceMemory smem;
    if (cin_create_buf(c, sz, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                       &stg, &smem) != 0) return -1;
    void *ptr = NULL;
    vkMapMemory(c->device, smem, 0, sz, 0, &ptr);
    memcpy(ptr, rgba, (size_t)sz);
    vkUnmapMemory(c->device, smem);

    vkResetCommandBuffer(c->cmd, 0);
    VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
    vkBeginCommandBuffer(c->cmd, &bi);

    VkImageMemoryBarrier b1 = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = out->img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, 1 },
        .srcAccessMask = 0, .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
    };
    vkCmdPipelineBarrier(c->cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b1);

    VkBufferImageCopy reg = {
        .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
        .imageExtent = {w, h, 1},
    };
    vkCmdCopyBufferToImage(c->cmd, stg, out->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);

    int32_t mw = (int32_t)w, mh = (int32_t)h;
    for (uint32_t m = 1; m < mips; m++) {
        VkImageMemoryBarrier to_src = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = out->img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 1, 0, 1 },
            .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
        };
        vkCmdPipelineBarrier(c->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &to_src);

        int32_t nw = (mw > 1) ? (mw / 2) : 1;
        int32_t nh = (mh > 1) ? (mh / 2) : 1;
        VkImageBlit blit = {
            .srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 0, 1 },
            .srcOffsets = { {0, 0, 0}, {mw, mh, 1} },
            .dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, m, 0, 1 },
            .dstOffsets = { {0, 0, 0}, {nw, nh, 1} },
        };
        vkCmdBlitImage(c->cmd, out->img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       out->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

        VkImageMemoryBarrier to_read = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = out->img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 1, 0, 1 },
            .srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
        };
        vkCmdPipelineBarrier(c->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &to_read);
        mw = nw; mh = nh;
    }

    VkImageMemoryBarrier b2 = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = out->img, .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, mips - 1, 1, 0, 1 },
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
    };
    vkCmdPipelineBarrier(c->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &b2);

    vkEndCommandBuffer(c->cmd);
    vkResetFences(c->device, 1, &c->fence);
    VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &c->cmd };
    vkQueueSubmit(c->queue, 1, &si, c->fence);
    vkWaitForFences(c->device, 1, &c->fence, VK_TRUE, UINT64_MAX);

    vkDestroyBuffer(c->device, stg, NULL);
    vkFreeMemory(c->device, smem, NULL);
    return 0;
}

static int cin_load_ctex_file(VkCinema *c, const char *path, CinTex *out) {
    FILE *f = vk_fopen_exe_rel(path, "rb");
    if (!f) {
        fprintf(stderr, "[CinemaVK] Failed to open texture %s\n", path);
        return -1;
    }
    char magic[4];
    uint32_t w = 0, h = 0;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "CTEX", 4) != 0 ||
        fread(&w, sizeof(uint32_t), 1, f) != 1 || fread(&h, sizeof(uint32_t), 1, f) != 1) {
        fclose(f);
        return -1;
    }
    size_t sz = (size_t)w * h * 4;
    uint8_t *buf = (uint8_t *)malloc(sz);
    if (!buf || fread(buf, 1, sz, f) != sz) {
        free(buf); fclose(f);
        return -1;
    }
    fclose(f);
    int rc = cin_upload_rgba_tex(c, buf, w, h, out);
    free(buf);
    return rc;
}

static VkShaderModule cin_load_shader(VkDevice dev, const char *path) {
    FILE *f = vk_fopen_exe_rel(path, "rb");
    if (!f) { fprintf(stderr, "[CinemaVK] Missing shader %s\n", path); return VK_NULL_HANDLE; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t *code = (uint32_t *)malloc((size_t)sz);
    if (fread(code, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); free(code); return VK_NULL_HANDLE; }
    fclose(f);
    VkShaderModuleCreateInfo ci = { .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = (size_t)sz, .pCode = code };
    VkShaderModule mod = VK_NULL_HANDLE;
    vkCreateShaderModule(dev, &ci, NULL, &mod);
    free(code);
    return mod;
}

int vk_cinema_init(VkCinema *c, uint32_t width, uint32_t height) {
    memset(c, 0, sizeof(*c));
    c->width = width;
    c->height = height;

    VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .pApplicationName = "CinemaVulkan", .apiVersion = VK_API_VERSION_1_2 };
    VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app };
    VK_CHECK(vkCreateInstance(&ici, NULL, &c->instance));

    uint32_t dcnt = 0;
    VK_CHECK(vkEnumeratePhysicalDevices(c->instance, &dcnt, NULL));
    VkPhysicalDevice *devs = (VkPhysicalDevice *)malloc(sizeof(VkPhysicalDevice) * dcnt);
    VK_CHECK(vkEnumeratePhysicalDevices(c->instance, &dcnt, devs));
    c->phys_dev = devs[0];
    for (uint32_t i = 0; i < dcnt; i++) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(devs[i], &p);
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) { c->phys_dev = devs[i]; break; }
    }
    free(devs);

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(c->phys_dev, &props);
    VkPhysicalDeviceFeatures feats;
    vkGetPhysicalDeviceFeatures(c->phys_dev, &feats);
    fprintf(stderr, "[CinemaVK] Device: %s (%ux%u HDR + %u ShadowMap + Mipmaps + 16x Aniso + Bokeh DoF)\n",
            props.deviceName, width, height, CIN_SHADOW_SIZE);

    uint32_t qfc = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(c->phys_dev, &qfc, NULL);
    VkQueueFamilyProperties *qfs = (VkQueueFamilyProperties *)malloc(sizeof(VkQueueFamilyProperties) * qfc);
    vkGetPhysicalDeviceQueueFamilyProperties(c->phys_dev, &qfc, qfs);
    c->queue_family = UINT32_MAX;
    for (uint32_t i = 0; i < qfc; i++) if (qfs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { c->queue_family = i; break; }
    free(qfs);
    if (c->queue_family == UINT32_MAX) return -1;

    VkPhysicalDeviceFeatures enabled_feats = {0};
    enabled_feats.samplerAnisotropy = feats.samplerAnisotropy;

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = { .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueFamilyIndex = c->queue_family, .queueCount = 1, .pQueuePriorities = &prio };
    VkDeviceCreateInfo dci = { .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &qci, .pEnabledFeatures = &enabled_feats };
    VK_CHECK(vkCreateDevice(c->phys_dev, &dci, NULL, &c->device));
    vkGetDeviceQueue(c->device, c->queue_family, 0, &c->queue);

    VkCommandPoolCreateInfo cpci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, .queueFamilyIndex = c->queue_family };
    VK_CHECK(vkCreateCommandPool(c->device, &cpci, NULL, &c->cmd_pool));
    VkCommandBufferAllocateInfo cbai = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = c->cmd_pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1 };
    VK_CHECK(vkAllocateCommandBuffers(c->device, &cbai, &c->cmd));
    VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VK_CHECK(vkCreateFence(c->device, &fci, NULL, &c->fence));

    // Samplers: full trilinear mipmapping + 16x Anisotropic Filtering!
    float max_aniso = (props.limits.maxSamplerAnisotropy < 16.0f) ? props.limits.maxSamplerAnisotropy : 16.0f;
    VkSamplerCreateInfo sci = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT, .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT, .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .anisotropyEnable = feats.samplerAnisotropy ? VK_TRUE : VK_FALSE,
        .maxAnisotropy = max_aniso,
        .minLod = 0.0f, .maxLod = VK_LOD_CLAMP_NONE,
    };
    VK_CHECK(vkCreateSampler(c->device, &sci, NULL, &c->samp_repeat));
    sci.addressModeU = sci.addressModeV = sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.anisotropyEnable = VK_FALSE;
    VK_CHECK(vkCreateSampler(c->device, &sci, NULL, &c->samp_clamp));
    sci.magFilter = VK_FILTER_NEAREST; sci.minFilter = VK_FILTER_NEAREST;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = sci.addressModeV = sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    sci.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    sci.maxLod = 1.0f;
    VK_CHECK(vkCreateSampler(c->device, &sci, NULL, &c->samp_shadow));

    // Render targets (1 mip level)
    if (cin_create_tex_empty(c, CIN_SHADOW_SIZE, CIN_SHADOW_SIZE, 1, VK_FORMAT_D32_SFLOAT,
                             VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                             VK_IMAGE_ASPECT_DEPTH_BIT, &c->shadow_depth) != 0) return -1;
    if (cin_create_tex_empty(c, width, height, 1, VK_FORMAT_R16G16B16A16_SFLOAT,
                             VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                             VK_IMAGE_ASPECT_COLOR_BIT, &c->hdr_color) != 0) return -1;
    if (cin_create_tex_empty(c, width, height, 1, VK_FORMAT_D32_SFLOAT,
                             VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                             VK_IMAGE_ASPECT_DEPTH_BIT, &c->hdr_depth) != 0) return -1;
    if (cin_create_tex_empty(c, width, height, 1, VK_FORMAT_R8G8B8A8_UNORM,
                             VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                             VK_IMAGE_ASPECT_COLOR_BIT, &c->ldr_color) != 0) return -1;

    // Pass 1 RenderPass: Shadow Depth
    {
        VkAttachmentDescription datt = {
            .format = VK_FORMAT_D32_SFLOAT, .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
        };
        VkAttachmentReference dref = { 0, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
        VkSubpassDescription sp = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .pDepthStencilAttachment = &dref };
        VkSubpassDependency dep = {
            .srcSubpass = 0, .dstSubpass = VK_SUBPASS_EXTERNAL,
            .srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, .dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            .srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
        };
        VkRenderPassCreateInfo rpci = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &datt, .subpassCount = 1, .pSubpasses = &sp, .dependencyCount = 1, .pDependencies = &dep };
        VK_CHECK(vkCreateRenderPass(c->device, &rpci, NULL, &c->rp_shadow));
        VkFramebufferCreateInfo fbci = { .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = c->rp_shadow, .attachmentCount = 1, .pAttachments = &c->shadow_depth.view, .width = CIN_SHADOW_SIZE, .height = CIN_SHADOW_SIZE, .layers = 1 };
        VK_CHECK(vkCreateFramebuffer(c->device, &fbci, NULL, &c->fb_shadow));
    }

    // Pass 2 RenderPass: HDR Scene Color + Depth
    {
        VkAttachmentDescription atts[2] = {
            { .format = VK_FORMAT_R16G16B16A16_SFLOAT, .samples = VK_SAMPLE_COUNT_1_BIT,
              .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
              .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
              .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
            { .format = VK_FORMAT_D32_SFLOAT, .samples = VK_SAMPLE_COUNT_1_BIT,
              .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
              .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
              .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL },
        };
        VkAttachmentReference cref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkAttachmentReference dref = { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
        VkSubpassDescription sp = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &cref, .pDepthStencilAttachment = &dref };
        VkSubpassDependency dep = {
            .srcSubpass = 0, .dstSubpass = VK_SUBPASS_EXTERNAL,
            .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
        };
        VkRenderPassCreateInfo rpci = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 2, .pAttachments = atts, .subpassCount = 1, .pSubpasses = &sp, .dependencyCount = 1, .pDependencies = &dep };
        VK_CHECK(vkCreateRenderPass(c->device, &rpci, NULL, &c->rp_scene));
        VkImageView views[2] = { c->hdr_color.view, c->hdr_depth.view };
        VkFramebufferCreateInfo fbci = { .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = c->rp_scene, .attachmentCount = 2, .pAttachments = views, .width = width, .height = height, .layers = 1 };
        VK_CHECK(vkCreateFramebuffer(c->device, &fbci, NULL, &c->fb_scene));
    }

    // Pass 3 RenderPass: LDR Post-Process
    {
        VkAttachmentDescription catt = {
            .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        };
        VkAttachmentReference cref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkSubpassDescription sp = { .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 1, .pColorAttachments = &cref };
        VkRenderPassCreateInfo rpci = { .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 1, .pAttachments = &catt, .subpassCount = 1, .pSubpasses = &sp };
        VK_CHECK(vkCreateRenderPass(c->device, &rpci, NULL, &c->rp_post));
        VkFramebufferCreateInfo fbci = { .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .renderPass = c->rp_post, .attachmentCount = 1, .pAttachments = &c->ldr_color.view, .width = width, .height = height, .layers = 1 };
        VK_CHECK(vkCreateFramebuffer(c->device, &fbci, NULL, &c->fb_post));
    }

    // Readback + UBO buffers
    VkDeviceSize fbytes = (VkDeviceSize)width * height * 4;
    if (cin_create_buf(c, fbytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                       &c->readback_buf, &c->readback_mem) != 0) return -1;
    VK_CHECK(vkMapMemory(c->device, c->readback_mem, 0, fbytes, 0, (void **)&c->readback_ptr));

    if (cin_create_buf(c, sizeof(CinFrameUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                       &c->ubo_buf, &c->ubo_mem) != 0) return -1;
    VK_CHECK(vkMapMemory(c->device, c->ubo_mem, 0, sizeof(CinFrameUBO), 0, (void **)&c->ubo_ptr));

    // Descriptor Set Layouts
    VkDescriptorSetLayoutBinding b_frame[3] = {
        { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
        { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
    };
    VkDescriptorSetLayoutCreateInfo dsl_f = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 3, .pBindings = b_frame };
    VK_CHECK(vkCreateDescriptorSetLayout(c->device, &dsl_f, NULL, &c->dsl_frame));

    VkDescriptorSetLayoutBinding b_mat[2] = {
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
    };
    VkDescriptorSetLayoutCreateInfo dsl_m = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 2, .pBindings = b_mat };
    VK_CHECK(vkCreateDescriptorSetLayout(c->device, &dsl_m, NULL, &c->dsl_mat));

    VkDescriptorSetLayoutBinding b_post[2] = {
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
    };
    VkDescriptorSetLayoutCreateInfo dsl_p = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 2, .pBindings = b_post };
    VK_CHECK(vkCreateDescriptorSetLayout(c->device, &dsl_p, NULL, &c->dsl_post));

    VkDescriptorPoolSize psizes[2] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, CIN_MAX_BGS + 4 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, CIN_MAX_BGS * 2 + CIN_MAX_MATS * 2 + 8 },
    };
    VkDescriptorPoolCreateInfo dpci = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = CIN_MAX_BGS + CIN_MAX_MATS + 4,
        .poolSizeCount = 2, .pPoolSizes = psizes,
    };
    VK_CHECK(vkCreateDescriptorPool(c->device, &dpci, NULL, &c->desc_pool));

    // Allocate & bind Post-Process Descriptor Set (set 2)
    VkDescriptorSetAllocateInfo dsai_p = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = c->desc_pool, .descriptorSetCount = 1, .pSetLayouts = &c->dsl_post };
    VK_CHECK(vkAllocateDescriptorSets(c->device, &dsai_p, &c->post_set));
    VkDescriptorImageInfo pi_col = { c->samp_clamp, c->hdr_color.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    VkDescriptorImageInfo pi_dep = { c->samp_clamp, c->hdr_depth.view, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL };
    VkWriteDescriptorSet wp[2] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = c->post_set, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &pi_col },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = c->post_set, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &pi_dep },
    };
    vkUpdateDescriptorSets(c->device, 2, wp, 0, NULL);

    // Pipeline layouts
    VkDescriptorSetLayout set_fm[2] = { c->dsl_frame, c->dsl_mat };
    VkPushConstantRange pcr_cin = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(CinPush) };
    VkPipelineLayoutCreateInfo plci_s = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 2, .pSetLayouts = set_fm, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr_cin };
    VK_CHECK(vkCreatePipelineLayout(c->device, &plci_s, NULL, &c->pl_shadow));
    VK_CHECK(vkCreatePipelineLayout(c->device, &plci_s, NULL, &c->pl_scene));

    VkPipelineLayoutCreateInfo plci_bg = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &c->dsl_frame };
    VK_CHECK(vkCreatePipelineLayout(c->device, &plci_bg, NULL, &c->pl_bg));

    VkPushConstantRange pcr_gl = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(GlowPush) };
    VkPipelineLayoutCreateInfo plci_gl = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &c->dsl_frame, .pushConstantRangeCount = 1, .pPushConstantRanges = &pcr_gl };
    VK_CHECK(vkCreatePipelineLayout(c->device, &plci_gl, NULL, &c->pl_glow));

    VkDescriptorSetLayout set_post[3] = { c->dsl_frame, c->dsl_mat, c->dsl_post };
    VkPipelineLayoutCreateInfo plci_po = { .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 3, .pSetLayouts = set_post };
    VK_CHECK(vkCreatePipelineLayout(c->device, &plci_po, NULL, &c->pl_post));

    // Load SPIR-V shaders
    VkShaderModule sh_v = cin_load_shader(c->device, "shaders/cin_shadow.vert.spv");
    VkShaderModule sh_f = cin_load_shader(c->device, "shaders/cin_shadow.frag.spv");
    VkShaderModule bg_v = cin_load_shader(c->device, "shaders/cin_bg.vert.spv");
    VkShaderModule bg_f = cin_load_shader(c->device, "shaders/cin_bg.frag.spv");
    VkShaderModule pb_v = cin_load_shader(c->device, "shaders/cin_pbr.vert.spv");
    VkShaderModule pb_f = cin_load_shader(c->device, "shaders/cin_pbr.frag.spv");
    VkShaderModule gl_v = cin_load_shader(c->device, "shaders/cin_glow.vert.spv");
    VkShaderModule gl_f = cin_load_shader(c->device, "shaders/glow.frag.spv");
    VkShaderModule po_v = cin_load_shader(c->device, "shaders/cin_post.vert.spv");
    VkShaderModule po_f = cin_load_shader(c->device, "shaders/cin_post.frag.spv");
    if (!sh_v || !sh_f || !bg_v || !bg_f || !pb_v || !pb_f || !gl_v || !gl_f || !po_v || !po_f) return -1;

    // Vertex input for CinVertex (40 bytes)
    VkVertexInputBindingDescription vbind = { 0, sizeof(CinVertex), VK_VERTEX_INPUT_RATE_VERTEX };
    VkVertexInputAttributeDescription vattrs[4] = {
        { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
        { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 },
        { 2, 0, VK_FORMAT_R32G32_SFLOAT,    24 },
        { 3, 0, VK_FORMAT_R32G32_SFLOAT,    32 },
    };
    VkPipelineVertexInputStateCreateInfo vi_mesh = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbind, .vertexAttributeDescriptionCount = 4, .pVertexAttributeDescriptions = vattrs };
    VkPipelineVertexInputStateCreateInfo vi_empty = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo ia = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST };
    VkPipelineRasterizationStateCreateInfo rast = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE, .lineWidth = 1.0f };
    VkPipelineMultisampleStateCreateInfo ms = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT };

    // 1) Shadow Map Pipeline
    {
        VkViewport vp_s = { 0, 0, (float)CIN_SHADOW_SIZE, (float)CIN_SHADOW_SIZE, 0.0f, 1.0f };
        VkRect2D sc_s = { {0, 0}, {CIN_SHADOW_SIZE, CIN_SHADOW_SIZE} };
        VkPipelineViewportStateCreateInfo vps_s = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp_s, .scissorCount = 1, .pScissors = &sc_s };
        VkPipelineShaderStageCreateInfo st[2] = {
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = sh_v, .pName = "main" },
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = sh_f, .pName = "main" },
        };
        VkPipelineDepthStencilStateCreateInfo ds = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_TRUE, .depthCompareOp = VK_COMPARE_OP_LESS };
        VkPipelineRasterizationStateCreateInfo rs = rast;
        rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.25f; rs.depthBiasSlopeFactor = 1.75f;
        VkGraphicsPipelineCreateInfo gp = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi_mesh, .pInputAssemblyState = &ia, .pViewportState = &vps_s,
            .pRasterizationState = &rs, .pMultisampleState = &ms, .pDepthStencilState = &ds,
            .layout = c->pl_shadow, .renderPass = c->rp_shadow, .subpass = 0,
        };
        VK_CHECK(vkCreateGraphicsPipelines(c->device, VK_NULL_HANDLE, 1, &gp, NULL, &c->pipe_shadow));
    }

    VkViewport vp_m = { 0, 0, (float)width, (float)height, 0.0f, 1.0f };
    VkRect2D sc_m = { {0, 0}, {width, height} };
    VkPipelineViewportStateCreateInfo vps_m = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .pViewports = &vp_m, .scissorCount = 1, .pScissors = &sc_m };

    VkPipelineColorBlendAttachmentState cb_opq = { .blendEnable = VK_FALSE, .colorWriteMask = 0xF };
    VkPipelineColorBlendStateCreateInfo cbs_opq = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cb_opq };
    VkPipelineColorBlendAttachmentState cb_tr = {
        .blendEnable = VK_TRUE, .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA, .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE, .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, .alphaBlendOp = VK_BLEND_OP_ADD, .colorWriteMask = 0xF,
    };
    VkPipelineColorBlendStateCreateInfo cbs_tr = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cb_tr };
    VkPipelineColorBlendAttachmentState cb_gl = {
        .blendEnable = VK_TRUE, .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA, .dstColorBlendFactor = VK_BLEND_FACTOR_ONE, .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO, .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE, .alphaBlendOp = VK_BLEND_OP_ADD, .colorWriteMask = 0xF,
    };
    VkPipelineColorBlendStateCreateInfo cbs_gl = { .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cb_gl };

    VkPipelineDepthStencilStateCreateInfo ds_none = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, .depthTestEnable = VK_FALSE, .depthWriteEnable = VK_FALSE, .depthCompareOp = VK_COMPARE_OP_ALWAYS };
    VkPipelineDepthStencilStateCreateInfo ds_opq = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_TRUE, .depthCompareOp = VK_COMPARE_OP_LESS };
    VkPipelineDepthStencilStateCreateInfo ds_tr = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_FALSE, .depthCompareOp = VK_COMPARE_OP_LESS };

    // 2) Backdrop Pipeline
    {
        VkPipelineShaderStageCreateInfo st[2] = {
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = bg_v, .pName = "main" },
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = bg_f, .pName = "main" },
        };
        VkGraphicsPipelineCreateInfo gp = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi_empty, .pInputAssemblyState = &ia, .pViewportState = &vps_m,
            .pRasterizationState = &rast, .pMultisampleState = &ms, .pDepthStencilState = &ds_none,
            .pColorBlendState = &cbs_opq, .layout = c->pl_bg, .renderPass = c->rp_scene, .subpass = 0,
        };
        VK_CHECK(vkCreateGraphicsPipelines(c->device, VK_NULL_HANDLE, 1, &gp, NULL, &c->pipe_bg));
    }

    // 3) Opaque & Transparent Cinema PBR Pipelines
    {
        VkPipelineShaderStageCreateInfo st[2] = {
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = pb_v, .pName = "main" },
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = pb_f, .pName = "main" },
        };
        VkGraphicsPipelineCreateInfo gp = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi_mesh, .pInputAssemblyState = &ia, .pViewportState = &vps_m,
            .pRasterizationState = &rast, .pMultisampleState = &ms, .pDepthStencilState = &ds_opq,
            .pColorBlendState = &cbs_opq, .layout = c->pl_scene, .renderPass = c->rp_scene, .subpass = 0,
        };
        VK_CHECK(vkCreateGraphicsPipelines(c->device, VK_NULL_HANDLE, 1, &gp, NULL, &c->pipe_opaque));
        gp.pDepthStencilState = &ds_tr;
        gp.pColorBlendState = &cbs_tr;
        VK_CHECK(vkCreateGraphicsPipelines(c->device, VK_NULL_HANDLE, 1, &gp, NULL, &c->pipe_trans));
    }

    // 4) Additive HDR Glow Pipeline
    {
        VkPipelineShaderStageCreateInfo st[2] = {
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = gl_v, .pName = "main" },
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = gl_f, .pName = "main" },
        };
        VkGraphicsPipelineCreateInfo gp = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi_empty, .pInputAssemblyState = &ia, .pViewportState = &vps_m,
            .pRasterizationState = &rast, .pMultisampleState = &ms, .pDepthStencilState = &ds_tr,
            .pColorBlendState = &cbs_gl, .layout = c->pl_glow, .renderPass = c->rp_scene, .subpass = 0,
        };
        VK_CHECK(vkCreateGraphicsPipelines(c->device, VK_NULL_HANDLE, 1, &gp, NULL, &c->pipe_glow));
    }

    // 5) Post-Process Pipeline (Bokeh DoF + HDR Bloom + ACES Filmic)
    {
        VkPipelineShaderStageCreateInfo st[2] = {
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = po_v, .pName = "main" },
            { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = po_f, .pName = "main" },
        };
        VkGraphicsPipelineCreateInfo gp = {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = st,
            .pVertexInputState = &vi_empty, .pInputAssemblyState = &ia, .pViewportState = &vps_m,
            .pRasterizationState = &rast, .pMultisampleState = &ms, .pDepthStencilState = &ds_none,
            .pColorBlendState = &cbs_opq, .layout = c->pl_post, .renderPass = c->rp_post, .subpass = 0,
        };
        VK_CHECK(vkCreateGraphicsPipelines(c->device, VK_NULL_HANDLE, 1, &gp, NULL, &c->pipe_post));
    }

    vkDestroyShaderModule(c->device, sh_v, NULL); vkDestroyShaderModule(c->device, sh_f, NULL);
    vkDestroyShaderModule(c->device, bg_v, NULL); vkDestroyShaderModule(c->device, bg_f, NULL);
    vkDestroyShaderModule(c->device, pb_v, NULL); vkDestroyShaderModule(c->device, pb_f, NULL);
    vkDestroyShaderModule(c->device, gl_v, NULL); vkDestroyShaderModule(c->device, gl_f, NULL);
    vkDestroyShaderModule(c->device, po_v, NULL); vkDestroyShaderModule(c->device, po_f, NULL);

    // Always create Material 0 ("plain"): 1x1 white albedo + 1x1 flat normal (rough=0.5)
    {
        uint8_t white[4] = { 255, 255, 255, 255 };
        uint8_t flatn[4] = { 128, 128, 255, 160 };
        CinMaterial *m = &c->mats[c->mat_count++];
        strncpy(m->key, "plain", 31);
        cin_upload_rgba_tex(c, white, 1, 1, &m->alb);
        cin_upload_rgba_tex(c, flatn, 1, 1, &m->nrm);
        VkDescriptorSetAllocateInfo dsai = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = c->desc_pool, .descriptorSetCount = 1, .pSetLayouts = &c->dsl_mat };
        VK_CHECK(vkAllocateDescriptorSets(c->device, &dsai, &m->set));
        VkDescriptorImageInfo i0 = { c->samp_repeat, m->alb.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkDescriptorImageInfo i1 = { c->samp_repeat, m->nrm.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkWriteDescriptorSet w[2] = {
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m->set, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &i0 },
            { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m->set, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &i1 },
        };
        vkUpdateDescriptorSets(c->device, 2, w, 0, NULL);
    }

    return 0;
}

int vk_cinema_load_material(VkCinema *c, const char *key, const char *alb_ctex, const char *nrm_ctex) {
    if (c->mat_count >= CIN_MAX_MATS) return -1;
    int id = c->mat_count++;
    CinMaterial *m = &c->mats[id];
    memset(m, 0, sizeof(*m));
    strncpy(m->key, key, 31);
    if (cin_load_ctex_file(c, alb_ctex, &m->alb) != 0) return -1;
    if (cin_load_ctex_file(c, nrm_ctex, &m->nrm) != 0) return -1;

    VkDescriptorSetAllocateInfo dsai = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = c->desc_pool, .descriptorSetCount = 1, .pSetLayouts = &c->dsl_mat };
    VK_CHECK(vkAllocateDescriptorSets(c->device, &dsai, &m->set));
    int is_card = (strcmp(key, "oak_leaf") == 0);
    VkSampler s = is_card ? c->samp_clamp : c->samp_repeat;
    VkDescriptorImageInfo i0 = { s, m->alb.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    VkDescriptorImageInfo i1 = { s, m->nrm.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    VkWriteDescriptorSet w[2] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m->set, .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &i0 },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = m->set, .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &i1 },
    };
    vkUpdateDescriptorSets(c->device, 2, w, 0, NULL);
    return id;
}

int vk_cinema_find_material(const VkCinema *c, const char *key) {
    for (int i = 0; i < c->mat_count; i++) {
        if (strcmp(c->mats[i].key, key) == 0) return i;
    }
    return 0; // fallback to plain
}

int vk_cinema_load_backdrop(VkCinema *c, const char *ctex_path) {
    if (c->bg_count >= CIN_MAX_BGS) return -1;
    int id = c->bg_count++;
    if (cin_load_ctex_file(c, ctex_path, &c->backdrops[id]) != 0) return -1;

    VkDescriptorSetAllocateInfo dsai = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = c->desc_pool, .descriptorSetCount = 1, .pSetLayouts = &c->dsl_frame };
    VK_CHECK(vkAllocateDescriptorSets(c->device, &dsai, &c->frame_sets[id]));
    VkDescriptorBufferInfo bi = { c->ubo_buf, 0, sizeof(CinFrameUBO) };
    VkDescriptorImageInfo ish = { c->samp_shadow, c->shadow_depth.view, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL };
    VkDescriptorImageInfo ibg = { c->samp_clamp, c->backdrops[id].view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    VkWriteDescriptorSet w[3] = {
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = c->frame_sets[id], .dstBinding = 0, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .pBufferInfo = &bi },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = c->frame_sets[id], .dstBinding = 1, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ish },
        { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = c->frame_sets[id], .dstBinding = 2, .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ibg },
    };
    vkUpdateDescriptorSets(c->device, 3, w, 0, NULL);
    return id;
}

static int cin_alloc_slab(VkCinema *c, uint32_t min_v, uint32_t min_i) {
    if (c->slab_count >= CIN_MAX_SLABS) return -1;
    int sid = c->slab_count++;
    CinSlab *sl = &c->slabs[sid];
    memset(sl, 0, sizeof(*sl));
    uint32_t vcap = min_v > 524288u ? min_v : 524288u;
    uint32_t icap = min_i > 1572864u ? min_i : 1572864u;
    VkMemoryPropertyFlags hp = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    if (cin_create_buf(c, (VkDeviceSize)vcap * sizeof(CinVertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, hp, &sl->vbuf, &sl->vmem) != 0) return -1;
    if (cin_create_buf(c, (VkDeviceSize)icap * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, hp, &sl->ibuf, &sl->imem) != 0) return -1;
    void *vp = NULL, *ip = NULL;
    vkMapMemory(c->device, sl->vmem, 0, (VkDeviceSize)vcap * sizeof(CinVertex), 0, &vp);
    vkMapMemory(c->device, sl->imem, 0, (VkDeviceSize)icap * sizeof(uint32_t), 0, &ip);
    sl->vptr = (CinVertex *)vp; sl->iptr = (uint32_t *)ip;
    sl->vcap = vcap; sl->icap = icap;
    return sid;
}

int vk_cinema_upload_mesh(VkCinema *c, const CinVertex *verts, uint32_t vcount, const uint32_t *indices, uint32_t icount) {
    if (c->mesh_count >= CIN_MAX_MESHES) return -1;
    int sid = -1;
    for (int i = 0; i < c->slab_count; i++) {
        if (c->slabs[i].vused + vcount <= c->slabs[i].vcap && c->slabs[i].iused + icount <= c->slabs[i].icap) { sid = i; break; }
    }
    if (sid < 0) sid = cin_alloc_slab(c, vcount, icount);
    if (sid < 0) return -1;
    CinSlab *sl = &c->slabs[sid];
    int id = c->mesh_count++;
    CinGpuMesh *gm = &c->meshes[id];
    gm->slab_id = sid;
    gm->vertex_offset = (int32_t)sl->vused;
    gm->first_index = sl->iused;
    gm->index_count = icount;
    memcpy(sl->vptr + sl->vused, verts, (size_t)vcount * sizeof(CinVertex));
    memcpy(sl->iptr + sl->iused, indices, (size_t)icount * sizeof(uint32_t));
    sl->vused += vcount;
    sl->iused += icount;
    return id;
}

int vk_cinema_load_model(VkCinema *c, CinModel *out, const char *cmesh_path) {
    memset(out, 0, sizeof(*out));
    FILE *f = vk_fopen_exe_rel(cmesh_path, "rb");
    if (!f) { fprintf(stderr, "[CinemaVK] Failed to open %s\n", cmesh_path); return -1; }
    char magic[4];
    uint32_t pcnt = 0;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "CMSH", 4) != 0 || fread(&pcnt, sizeof(uint32_t), 1, f) != 1) {
        fclose(f); return -1;
    }
    if (pcnt > CIN_MAX_PARTS) pcnt = CIN_MAX_PARTS;
    for (uint32_t p = 0; p < pcnt; p++) {
        CinPart *cp = &out->parts[out->count];
        float base[4], emis[4], params[4];
        uint32_t vc = 0, ic = 0;
        if (fread(cp->name, 1, 64, f) != 64 || fread(cp->mat_key, 1, 32, f) != 32 ||
            fread(base, 4, 4, f) != 4 || fread(emis, 4, 4, f) != 4 || fread(params, 4, 4, f) != 4 ||
            fread(&vc, 4, 1, f) != 1 || fread(&ic, 4, 1, f) != 1) {
            fclose(f); return -1;
        }
        cp->name[63] = '\0'; cp->mat_key[31] = '\0';
        cp->base_color = v4(base[0], base[1], base[2], base[3]);
        cp->emissive = v4(emis[0], emis[1], emis[2], emis[3]);
        cp->mat_params = v4(params[0], params[1], params[2], params[3]);
        cp->mat_id = vk_cinema_find_material(c, cp->mat_key);

        CinVertex *vs = (CinVertex *)malloc(sizeof(CinVertex) * vc);
        uint32_t *is = (uint32_t *)malloc(sizeof(uint32_t) * ic);
        if (!vs || !is || fread(vs, sizeof(CinVertex), vc, f) != vc || fread(is, sizeof(uint32_t), ic, f) != ic) {
            free(vs); free(is); fclose(f); return -1;
        }
        cp->mesh_id = vk_cinema_upload_mesh(c, vs, vc, is, ic);
        free(vs); free(is);
        if (cp->mesh_id < 0) { fclose(f); return -1; }
        out->count++;
    }
    fclose(f);
    return 0;
}

void vk_cinema_begin_frame(VkCinema *c, const CinFrameUBO *ubo, int bg_idx) {
    memcpy(c->ubo_ptr, ubo, sizeof(CinFrameUBO));
    c->active_bg = (bg_idx >= 0 && bg_idx < c->bg_count) ? bg_idx : 0;
    c->active_pipe = 0; c->active_slab = -1; c->active_mat = -1;

    vkResetCommandBuffer(c->cmd, 0);
    VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
    vkBeginCommandBuffer(c->cmd, &bi);

    // Begin Pass 1: 2048x2048 Sun Shadow Map!
    VkClearValue clr = { .depthStencil = { 1.0f, 0 } };
    VkRenderPassBeginInfo rpbi = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = c->rp_shadow, .framebuffer = c->fb_shadow,
        .renderArea = { {0, 0}, {CIN_SHADOW_SIZE, CIN_SHADOW_SIZE} },
        .clearValueCount = 1, .pClearValues = &clr,
    };
    vkCmdBeginRenderPass(c->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
}

static void cin_bind_mesh_slab(VkCinema *c, int mesh_id) {
    CinGpuMesh *gm = &c->meshes[mesh_id];
    if (c->active_slab != gm->slab_id) {
        CinSlab *sl = &c->slabs[gm->slab_id];
        VkDeviceSize off = 0;
        vkCmdBindVertexBuffers(c->cmd, 0, 1, &sl->vbuf, &off);
        vkCmdBindIndexBuffer(c->cmd, sl->ibuf, 0, VK_INDEX_TYPE_UINT32);
        c->active_slab = gm->slab_id;
    }
}

void vk_cinema_draw_shadow(VkCinema *c, int mesh_id, int mat_id, const CinPush *push) {
    if (c->active_pipe != 1) {
        vkCmdBindPipeline(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pipe_shadow);
        vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_shadow, 0, 1, &c->frame_sets[c->active_bg], 0, NULL);
        c->active_pipe = 1;
        c->active_mat = -1;
    }
    if (mat_id < 0 || mat_id >= c->mat_count) mat_id = 0;
    if (c->active_mat != mat_id) {
        vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_shadow, 1, 1, &c->mats[mat_id].set, 0, NULL);
        c->active_mat = mat_id;
    }
    cin_bind_mesh_slab(c, mesh_id);
    vkCmdPushConstants(c->cmd, c->pl_shadow, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(CinPush), push);
    CinGpuMesh *gm = &c->meshes[mesh_id];
    vkCmdDrawIndexed(c->cmd, gm->index_count, 1, gm->first_index, gm->vertex_offset, 0);
}

void vk_cinema_begin_scene_pass(VkCinema *c) {
    // End Pass 1 (Shadow Map) -> Begin Pass 2 (HDR Scene Color + Depth) + Draw Photorealistic Backdrop!
    vkCmdEndRenderPass(c->cmd);

    VkClearValue clrs[2];
    clrs[0].color = (VkClearColorValue){ .float32 = { 0.04f, 0.08f, 0.05f, 1.0f } };
    clrs[1].depthStencil = (VkClearDepthStencilValue){ 1.0f, 0 };
    VkRenderPassBeginInfo rpbi = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = c->rp_scene, .framebuffer = c->fb_scene,
        .renderArea = { {0, 0}, {c->width, c->height} },
        .clearValueCount = 2, .pClearValues = clrs,
    };
    vkCmdBeginRenderPass(c->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    // Draw photorealistic documentary backdrop plate
    vkCmdBindPipeline(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pipe_bg);
    vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_bg, 0, 1, &c->frame_sets[c->active_bg], 0, NULL);
    vkCmdDraw(c->cmd, 3, 1, 0, 0);
    c->active_pipe = 2;
    c->active_mat = -1;
}

void vk_cinema_begin_frame_25d(VkCinema *c, const CinFrameUBO *ubo, int bg_idx) {
    memcpy(c->ubo_ptr, ubo, sizeof(*ubo));
    c->active_bg = (bg_idx >= 0 && bg_idx < c->bg_count) ? bg_idx : 0;
    c->active_pipe = 0;
    c->active_slab = -1;
    c->active_mat = -1;

    vkResetCommandBuffer(c->cmd, 0);
    VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT };
    vkBeginCommandBuffer(c->cmd, &bi);

    // Jump straight into Pass 2 (HDR Scene Color + Depth) + Draw 2.5D Studio Plate (skips 2048x2048 shadow pass!)
    VkClearValue clrs[2];
    clrs[0].color = (VkClearColorValue){ .float32 = { 0.02f, 0.04f, 0.03f, 1.0f } };
    clrs[1].depthStencil = (VkClearDepthStencilValue){ 1.0f, 0 };
    VkRenderPassBeginInfo rpbi = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = c->rp_scene, .framebuffer = c->fb_scene,
        .renderArea = { {0, 0}, {c->width, c->height} },
        .clearValueCount = 2, .pClearValues = clrs,
    };
    vkCmdBeginRenderPass(c->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pipe_bg);
    vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_bg, 0, 1, &c->frame_sets[c->active_bg], 0, NULL);
    vkCmdDraw(c->cmd, 3, 1, 0, 0);
    c->active_pipe = 2;
    c->active_mat = -1;
}

void vk_cinema_draw_mesh(VkCinema *c, int mesh_id, int mat_id, const CinPush *push, int transparent) {
    int want = transparent ? 4 : 3;
    if (c->active_pipe != want) {
        vkCmdBindPipeline(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, transparent ? c->pipe_trans : c->pipe_opaque);
        vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_scene, 0, 1, &c->frame_sets[c->active_bg], 0, NULL);
        c->active_pipe = want;
        c->active_mat = -1;
    }
    if (mat_id < 0 || mat_id >= c->mat_count) mat_id = 0;
    if (c->active_mat != mat_id) {
        vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_scene, 1, 1, &c->mats[mat_id].set, 0, NULL);
        c->active_mat = mat_id;
    }
    cin_bind_mesh_slab(c, mesh_id);
    vkCmdPushConstants(c->cmd, c->pl_scene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(CinPush), push);
    CinGpuMesh *gm = &c->meshes[mesh_id];
    vkCmdDrawIndexed(c->cmd, gm->index_count, 1, gm->first_index, gm->vertex_offset, 0);
}

void vk_cinema_draw_glow(VkCinema *c, const GlowPush *push) {
    if (c->active_pipe != 5) {
        vkCmdBindPipeline(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pipe_glow);
        vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_glow, 0, 1, &c->frame_sets[c->active_bg], 0, NULL);
        c->active_pipe = 5;
    }
    vkCmdPushConstants(c->cmd, c->pl_glow, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(GlowPush), push);
    vkCmdDraw(c->cmd, 6, 1, 0, 0);
}

uint8_t *vk_cinema_finish_post_readback(VkCinema *c) {
    // End Pass 2 (HDR Scene) -> Run Pass 3 (Bokeh DoF + HDR Bloom + ACES Filmic!)
    vkCmdEndRenderPass(c->cmd);

    VkRenderPassBeginInfo rpbi = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = c->rp_post, .framebuffer = c->fb_post,
        .renderArea = { {0, 0}, {c->width, c->height} },
    };
    vkCmdBeginRenderPass(c->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pipe_post);
    vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_post, 0, 1, &c->frame_sets[c->active_bg], 0, NULL);
    vkCmdBindDescriptorSets(c->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, c->pl_post, 2, 1, &c->post_set, 0, NULL);
    vkCmdDraw(c->cmd, 3, 1, 0, 0);
    vkCmdEndRenderPass(c->cmd);

    VkBufferImageCopy reg = {
        .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
        .imageExtent = {c->width, c->height, 1},
    };
    vkCmdCopyImageToBuffer(c->cmd, c->ldr_color.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, c->readback_buf, 1, &reg);
    vkEndCommandBuffer(c->cmd);

    vkResetFences(c->device, 1, &c->fence);
    VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &c->cmd };
    vkQueueSubmit(c->queue, 1, &si, c->fence);
    vkWaitForFences(c->device, 1, &c->fence, VK_TRUE, UINT64_MAX);
    return c->readback_ptr;
}

void cin_model_draw_part(VkCinema *c, const CinModel *m, int part_idx, Mat4 model, float alpha_scale, int shadow_only) {
    if (part_idx < 0 || part_idx >= m->count) return;
    const CinPart *cp = &m->parts[part_idx];
    float a = cp->base_color.w * alpha_scale;
    if (a <= 0.01f) return;
    CinPush push = {
        .model = model,
        .baseColor = v4(cp->base_color.x, cp->base_color.y, cp->base_color.z, a),
        .emissive = cp->emissive,
        .matParams = cp->mat_params,
    };
    float mode = cp->mat_params.z;
    int is_trans = (a < 0.99f || (mode >= 1.5f && mode < 2.5f) || (mode >= 3.5f && mode < 4.5f));
    if (shadow_only) {
        if (!is_trans) vk_cinema_draw_shadow(c, cp->mesh_id, cp->mat_id, &push);
    } else {
        vk_cinema_draw_mesh(c, cp->mesh_id, cp->mat_id, &push, is_trans);
    }
}

void cin_model_draw_shadow(VkCinema *c, const CinModel *m, Mat4 model) {
    for (int i = 0; i < m->count; i++) cin_model_draw_part(c, m, i, model, 1.0f, 1);
}

void vk_cinema_destroy(VkCinema *c) {
    if (!c->device) return;
    vkDeviceWaitIdle(c->device);
    for (int i = 0; i < c->slab_count; i++) {
        vkUnmapMemory(c->device, c->slabs[i].vmem);
        vkDestroyBuffer(c->device, c->slabs[i].vbuf, NULL);
        vkFreeMemory(c->device, c->slabs[i].vmem, NULL);
        vkUnmapMemory(c->device, c->slabs[i].imem);
        vkDestroyBuffer(c->device, c->slabs[i].ibuf, NULL);
        vkFreeMemory(c->device, c->slabs[i].imem, NULL);
    }
    for (int i = 0; i < c->mat_count; i++) { cin_destroy_tex(c, &c->mats[i].alb); cin_destroy_tex(c, &c->mats[i].nrm); }
    for (int i = 0; i < c->bg_count; i++) cin_destroy_tex(c, &c->backdrops[i]);
    cin_destroy_tex(c, &c->shadow_depth);
    cin_destroy_tex(c, &c->hdr_color);
    cin_destroy_tex(c, &c->hdr_depth);
    cin_destroy_tex(c, &c->ldr_color);

    vkDestroyPipeline(c->device, c->pipe_shadow, NULL);
    vkDestroyPipeline(c->device, c->pipe_bg, NULL);
    vkDestroyPipeline(c->device, c->pipe_opaque, NULL);
    vkDestroyPipeline(c->device, c->pipe_trans, NULL);
    vkDestroyPipeline(c->device, c->pipe_glow, NULL);
    vkDestroyPipeline(c->device, c->pipe_post, NULL);

    vkDestroyPipelineLayout(c->device, c->pl_shadow, NULL);
    vkDestroyPipelineLayout(c->device, c->pl_scene, NULL);
    vkDestroyPipelineLayout(c->device, c->pl_bg, NULL);
    vkDestroyPipelineLayout(c->device, c->pl_glow, NULL);
    vkDestroyPipelineLayout(c->device, c->pl_post, NULL);

    vkDestroyDescriptorPool(c->device, c->desc_pool, NULL);
    vkDestroyDescriptorSetLayout(c->device, c->dsl_frame, NULL);
    vkDestroyDescriptorSetLayout(c->device, c->dsl_mat, NULL);
    vkDestroyDescriptorSetLayout(c->device, c->dsl_post, NULL);

    vkDestroySampler(c->device, c->samp_repeat, NULL);
    vkDestroySampler(c->device, c->samp_clamp, NULL);
    vkDestroySampler(c->device, c->samp_shadow, NULL);

    vkDestroyFramebuffer(c->device, c->fb_shadow, NULL);
    vkDestroyFramebuffer(c->device, c->fb_scene, NULL);
    vkDestroyFramebuffer(c->device, c->fb_post, NULL);
    vkDestroyRenderPass(c->device, c->rp_shadow, NULL);
    vkDestroyRenderPass(c->device, c->rp_scene, NULL);
    vkDestroyRenderPass(c->device, c->rp_post, NULL);

    vkUnmapMemory(c->device, c->ubo_mem); vkDestroyBuffer(c->device, c->ubo_buf, NULL); vkFreeMemory(c->device, c->ubo_mem, NULL);
    vkUnmapMemory(c->device, c->readback_mem); vkDestroyBuffer(c->device, c->readback_buf, NULL); vkFreeMemory(c->device, c->readback_mem, NULL);
    vkDestroyFence(c->device, c->fence, NULL);
    vkDestroyCommandPool(c->device, c->cmd_pool, NULL);
    vkDestroyDevice(c->device, NULL);
    vkDestroyInstance(c->instance, NULL);
}
