#define _POSIX_C_SOURCE 200809L
#include "vk_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define VK_CHECK(expr) do { \
    VkResult _r = (expr); \
    if (_r != VK_SUCCESS) { \
        fprintf(stderr, "Vulkan error %d at %s:%d (%s)\n", (int)_r, __FILE__, __LINE__, #expr); \
        return -1; \
    } \
} while (0)

static uint32_t find_mem_type(VkPhysicalDevice phys, uint32_t type_bits, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) {
        if ((type_bits & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & props) == props)) {
            return i;
        }
    }
    fprintf(stderr, "Failed to find suitable Vulkan memory type!\n");
    exit(1);
}

static int create_buffer(VkEngine *vk, VkDeviceSize size, VkBufferUsageFlags usage,
                         VkMemoryPropertyFlags props, VkBuffer *buf, VkDeviceMemory *mem) {
    VkBufferCreateInfo bi = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    VK_CHECK(vkCreateBuffer(vk->device, &bi, NULL, buf));

    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(vk->device, *buf, &req);
    VkMemoryAllocateInfo ai = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = find_mem_type(vk->phys_dev, req.memoryTypeBits, props),
    };
    VK_CHECK(vkAllocateMemory(vk->device, &ai, NULL, mem));
    VK_CHECK(vkBindBufferMemory(vk->device, *buf, *mem, 0));
    return 0;
}

static int create_image(VkEngine *vk, uint32_t w, uint32_t h, VkFormat fmt,
                        VkSampleCountFlagBits samples, VkImageUsageFlags usage,
                        VkImageAspectFlags aspect, VkImage *img, VkDeviceMemory *mem, VkImageView *view) {
    VkImageCreateInfo ii = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = fmt,
        .extent = {w, h, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = samples,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VK_CHECK(vkCreateImage(vk->device, &ii, NULL, img));

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(vk->device, *img, &req);
    VkMemoryAllocateInfo ai = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = find_mem_type(vk->phys_dev, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
    };
    VK_CHECK(vkAllocateMemory(vk->device, &ai, NULL, mem));
    VK_CHECK(vkBindImageMemory(vk->device, *img, *mem, 0));

    VkImageViewCreateInfo vi = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = *img,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = fmt,
        .subresourceRange = { .aspectMask = aspect, .levelCount = 1, .layerCount = 1 },
    };
    VK_CHECK(vkCreateImageView(vk->device, &vi, NULL, view));
    return 0;
}

FILE *vk_fopen_exe_rel(const char *rel_path, const char *mode) {
    FILE *f = fopen(rel_path, mode);
    if (f) return f;
    char exe[1024];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (n > 0) {
        exe[n] = '\0';
        char *slash = strrchr(exe, '/');
        if (slash) {
            *slash = '\0';
            char full[1280];
            snprintf(full, sizeof(full), "%s/%s", exe, rel_path);
            return fopen(full, mode);
        }
    }
    return NULL;
}

static VkShaderModule load_shader(VkDevice device, const char *path) {
    FILE *f = vk_fopen_exe_rel(path, "rb");
    if (!f) {
        fprintf(stderr, "Failed to open SPIR-V shader: %s\n", path);
        return VK_NULL_HANDLE;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t *code = (uint32_t *)malloc((size_t)sz);
    if (fread(code, 1, (size_t)sz, f) != (size_t)sz) {
        fclose(f);
        free(code);
        return VK_NULL_HANDLE;
    }
    fclose(f);

    VkShaderModuleCreateInfo ci = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = (size_t)sz,
        .pCode = code,
    };
    VkShaderModule mod = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &ci, NULL, &mod);
    free(code);
    return mod;
}

int vk_engine_init(VkEngine *vk, uint32_t width, uint32_t height, VkSampleCountFlagBits msaa) {
    memset(vk, 0, sizeof(*vk));
    vk->width = width;
    vk->height = height;
    vk->msaa = msaa;

    VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "ElectricityVulkanRenderer",
        .apiVersion = VK_API_VERSION_1_2,
    };
    VkInstanceCreateInfo ici = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app,
    };
    VK_CHECK(vkCreateInstance(&ici, NULL, &vk->instance));

    uint32_t dev_count = 0;
    VK_CHECK(vkEnumeratePhysicalDevices(vk->instance, &dev_count, NULL));
    if (dev_count == 0) {
        fprintf(stderr, "No Vulkan physical devices found!\n");
        return -1;
    }
    VkPhysicalDevice *devs = (VkPhysicalDevice *)malloc(dev_count * sizeof(VkPhysicalDevice));
    VK_CHECK(vkEnumeratePhysicalDevices(vk->instance, &dev_count, devs));
    vk->phys_dev = devs[0];
    for (uint32_t i = 0; i < dev_count; i++) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(devs[i], &p);
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            vk->phys_dev = devs[i];
            break;
        }
    }
    free(devs);

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(vk->phys_dev, &props);
    fprintf(stderr, "[Vulkan] Using device: %s (API %u.%u.%u)\n",
            props.deviceName,
            VK_VERSION_MAJOR(props.apiVersion),
            VK_VERSION_MINOR(props.apiVersion),
            VK_VERSION_PATCH(props.apiVersion));

    // Clamp MSAA if unsupported (e.g., Lavapipe supports 1x and 4x, not 2x)
    VkSampleCountFlags supported = props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts;
    if (!(supported & vk->msaa)) {
        VkSampleCountFlagBits req = vk->msaa;
        vk->msaa = VK_SAMPLE_COUNT_1_BIT;
        fprintf(stderr, "[Vulkan] Requested MSAA %dx unsupported on this device, falling back to 1x (supported mask: 0x%x)\n",
                (int)req, (unsigned)supported);
    }

    // Find graphics queue family
    uint32_t qf_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vk->phys_dev, &qf_count, NULL);
    VkQueueFamilyProperties *qfs = (VkQueueFamilyProperties *)malloc(qf_count * sizeof(VkQueueFamilyProperties));
    vkGetPhysicalDeviceQueueFamilyProperties(vk->phys_dev, &qf_count, qfs);
    vk->queue_family = UINT32_MAX;
    for (uint32_t i = 0; i < qf_count; i++) {
        if (qfs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            vk->queue_family = i;
            break;
        }
    }
    free(qfs);
    if (vk->queue_family == UINT32_MAX) return -1;

    float qprio = 1.0f;
    VkDeviceQueueCreateInfo qci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = vk->queue_family,
        .queueCount = 1,
        .pQueuePriorities = &qprio,
    };
    VkDeviceCreateInfo dci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &qci,
    };
    VK_CHECK(vkCreateDevice(vk->phys_dev, &dci, NULL, &vk->device));
    vkGetDeviceQueue(vk->device, vk->queue_family, 0, &vk->queue);

    // Command pool, command buffer, fence
    VkCommandPoolCreateInfo cpci = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = vk->queue_family,
    };
    VK_CHECK(vkCreateCommandPool(vk->device, &cpci, NULL, &vk->cmd_pool));

    VkCommandBufferAllocateInfo cbai = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = vk->cmd_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };
    VK_CHECK(vkAllocateCommandBuffers(vk->device, &cbai, &vk->cmd));

    VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VK_CHECK(vkCreateFence(vk->device, &fci, NULL, &vk->fence));

    // Offscreen images: color (resolved), optional MSAA color, depth
    int use_msaa = (vk->msaa != VK_SAMPLE_COUNT_1_BIT);
    if (create_image(vk, width, height, VK_FORMAT_R8G8B8A8_UNORM, VK_SAMPLE_COUNT_1_BIT,
                     VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &vk->color_img, &vk->color_mem, &vk->color_view) != 0) return -1;

    if (use_msaa) {
        if (create_image(vk, width, height, VK_FORMAT_R8G8B8A8_UNORM, vk->msaa,
                         VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
                         VK_IMAGE_ASPECT_COLOR_BIT, &vk->msaa_img, &vk->msaa_mem, &vk->msaa_view) != 0) return -1;
    }

    if (create_image(vk, width, height, VK_FORMAT_D32_SFLOAT, vk->msaa,
                     VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                     VK_IMAGE_ASPECT_DEPTH_BIT, &vk->depth_img, &vk->depth_mem, &vk->depth_view) != 0) return -1;

    // Render pass (with or without MSAA resolve)
    VkAttachmentDescription atts[3];
    uint32_t att_count = 0;
    VkAttachmentReference color_ref = { .attachment = 0, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkAttachmentReference depth_ref = { .attachment = 1, .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    VkAttachmentReference resolve_ref = { .attachment = 2, .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };

    if (use_msaa) {
        att_count = 3;
        atts[0] = (VkAttachmentDescription){
            .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = vk->msaa,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        };
        atts[1] = (VkAttachmentDescription){
            .format = VK_FORMAT_D32_SFLOAT, .samples = vk->msaa,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        };
        atts[2] = (VkAttachmentDescription){
            .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        };
    } else {
        att_count = 2;
        atts[0] = (VkAttachmentDescription){
            .format = VK_FORMAT_R8G8B8A8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        };
        atts[1] = (VkAttachmentDescription){
            .format = VK_FORMAT_D32_SFLOAT, .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED, .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        };
    }

    VkSubpassDescription subpass = {
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,
        .pColorAttachments = &color_ref,
        .pDepthStencilAttachment = &depth_ref,
        .pResolveAttachments = use_msaa ? &resolve_ref : NULL,
    };
    VkSubpassDependency dep = {
        .srcSubpass = 0,
        .dstSubpass = VK_SUBPASS_EXTERNAL,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
    };
    VkRenderPassCreateInfo rpci = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = att_count,
        .pAttachments = atts,
        .subpassCount = 1,
        .pSubpasses = &subpass,
        .dependencyCount = 1,
        .pDependencies = &dep,
    };
    VK_CHECK(vkCreateRenderPass(vk->device, &rpci, NULL, &vk->render_pass));

    VkImageView fb_views[3];
    if (use_msaa) {
        fb_views[0] = vk->msaa_view;
        fb_views[1] = vk->depth_view;
        fb_views[2] = vk->color_view;
    } else {
        fb_views[0] = vk->color_view;
        fb_views[1] = vk->depth_view;
    }
    VkFramebufferCreateInfo fbci = {
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .renderPass = vk->render_pass,
        .attachmentCount = att_count,
        .pAttachments = fb_views,
        .width = width,
        .height = height,
        .layers = 1,
    };
    VK_CHECK(vkCreateFramebuffer(vk->device, &fbci, NULL, &vk->framebuffer));

    // Readback staging buffer (persistently mapped)
    VkDeviceSize frame_bytes = (VkDeviceSize)width * height * 4;
    if (create_buffer(vk, frame_bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                      &vk->readback_buf, &vk->readback_mem) != 0) return -1;
    VK_CHECK(vkMapMemory(vk->device, vk->readback_mem, 0, frame_bytes, 0, (void **)&vk->readback_ptr));

    // Frame UBO buffer (persistently mapped)
    if (create_buffer(vk, sizeof(FrameUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                      &vk->ubo_buf, &vk->ubo_mem) != 0) return -1;
    VK_CHECK(vkMapMemory(vk->device, vk->ubo_mem, 0, sizeof(FrameUBO), 0, (void **)&vk->ubo_ptr));

    // Descriptor set layout & pool (1 UBO binding shared across all pipelines)
    VkDescriptorSetLayoutBinding ubo_binding = {
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
    };
    VkDescriptorSetLayoutCreateInfo dslci = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings = &ubo_binding,
    };
    VK_CHECK(vkCreateDescriptorSetLayout(vk->device, &dslci, NULL, &vk->desc_layout));

    VkDescriptorPoolSize dps = { .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = 1 };
    VkDescriptorPoolCreateInfo dpci = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1,
        .poolSizeCount = 1,
        .pPoolSizes = &dps,
    };
    VK_CHECK(vkCreateDescriptorPool(vk->device, &dpci, NULL, &vk->desc_pool));

    VkDescriptorSetAllocateInfo dsai = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = vk->desc_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &vk->desc_layout,
    };
    VK_CHECK(vkAllocateDescriptorSets(vk->device, &dsai, &vk->desc_set));

    VkDescriptorBufferInfo dbi = { .buffer = vk->ubo_buf, .offset = 0, .range = sizeof(FrameUBO) };
    VkWriteDescriptorSet wds = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = vk->desc_set,
        .dstBinding = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .pBufferInfo = &dbi,
    };
    vkUpdateDescriptorSets(vk->device, 1, &wds, 0, NULL);

    // Pipeline layouts
    VkPushConstantRange pbr_pcr = {
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset = 0,
        .size = sizeof(PbrPush),
    };
    VkPipelineLayoutCreateInfo plci_pbr = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = &vk->desc_layout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &pbr_pcr,
    };
    VK_CHECK(vkCreatePipelineLayout(vk->device, &plci_pbr, NULL, &vk->pbr_layout));

    VkPushConstantRange glow_pcr = {
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset = 0,
        .size = sizeof(GlowPush),
    };
    VkPipelineLayoutCreateInfo plci_glow = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = &vk->desc_layout,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &glow_pcr,
    };
    VK_CHECK(vkCreatePipelineLayout(vk->device, &plci_glow, NULL, &vk->glow_layout));

    // Load SPIR-V shaders
    VkShaderModule pbr_v = load_shader(vk->device, "shaders/pbr.vert.spv");
    VkShaderModule pbr_f = load_shader(vk->device, "shaders/pbr.frag.spv");
    VkShaderModule glow_v = load_shader(vk->device, "shaders/glow.vert.spv");
    VkShaderModule glow_f = load_shader(vk->device, "shaders/glow.frag.spv");
    if (!pbr_v || !pbr_f || !glow_v || !glow_f) return -1;

    VkVertexInputBindingDescription vbind = {
        .binding = 0, .stride = sizeof(Vertex), .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };
    VkVertexInputAttributeDescription vattrs[2] = {
        { .location = 0, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = 0 },
        { .location = 1, .binding = 0, .format = VK_FORMAT_R32G32B32_SFLOAT, .offset = 12 },
    };
    VkPipelineVertexInputStateCreateInfo vi_mesh = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &vbind,
        .vertexAttributeDescriptionCount = 2, .pVertexAttributeDescriptions = vattrs,
    };
    VkPipelineVertexInputStateCreateInfo vi_empty = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
    };

    VkPipelineInputAssemblyStateCreateInfo ia = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    };
    VkViewport vp = { .x = 0, .y = 0, .width = (float)width, .height = (float)height, .minDepth = 0.0f, .maxDepth = 1.0f };
    VkRect2D sc = { .offset = {0, 0}, .extent = {width, height} };
    VkPipelineViewportStateCreateInfo vps = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1, .pViewports = &vp,
        .scissorCount = 1, .pScissors = &sc,
    };
    VkPipelineRasterizationStateCreateInfo rast = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_NONE, // Double-sided for cutaway copper tubes & glass!
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .lineWidth = 1.0f,
    };
    VkPipelineMultisampleStateCreateInfo ms = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = vk->msaa,
    };

    // 1) Opaque PBR Pipeline
    VkPipelineShaderStageCreateInfo pbr_stages[2] = {
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = pbr_v, .pName = "main" },
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = pbr_f, .pName = "main" },
    };
    VkPipelineDepthStencilStateCreateInfo ds_opaque = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_TRUE, .depthCompareOp = VK_COMPARE_OP_LESS,
    };
    VkPipelineColorBlendAttachmentState cb_opaque = {
        .blendEnable = VK_FALSE,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };
    VkPipelineColorBlendStateCreateInfo cbs_opaque = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1, .pAttachments = &cb_opaque,
    };
    VkGraphicsPipelineCreateInfo gpci = {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2, .pStages = pbr_stages,
        .pVertexInputState = &vi_mesh, .pInputAssemblyState = &ia,
        .pViewportState = &vps, .pRasterizationState = &rast,
        .pMultisampleState = &ms, .pDepthStencilState = &ds_opaque,
        .pColorBlendState = &cbs_opaque,
        .layout = vk->pbr_layout, .renderPass = vk->render_pass, .subpass = 0,
    };
    VK_CHECK(vkCreateGraphicsPipelines(vk->device, VK_NULL_HANDLE, 1, &gpci, NULL, &vk->pipe_opaque));

    // 2) Transparent PBR Pipeline (glass bulb, cutaway wires, orbital rings)
    VkPipelineDepthStencilStateCreateInfo ds_trans = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_FALSE, .depthCompareOp = VK_COMPARE_OP_LESS,
    };
    VkPipelineColorBlendAttachmentState cb_trans = {
        .blendEnable = VK_TRUE,
        .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };
    VkPipelineColorBlendStateCreateInfo cbs_trans = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1, .pAttachments = &cb_trans,
    };
    gpci.pDepthStencilState = &ds_trans;
    gpci.pColorBlendState = &cbs_trans;
    VK_CHECK(vkCreateGraphicsPipelines(vk->device, VK_NULL_HANDLE, 1, &gpci, NULL, &vk->pipe_trans));

    // 3) Additive Glow Billboard Pipeline
    VkPipelineShaderStageCreateInfo glow_stages[2] = {
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = glow_v, .pName = "main" },
        { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = glow_f, .pName = "main" },
    };
    VkPipelineColorBlendAttachmentState cb_glow = {
        .blendEnable = VK_TRUE,
        .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE, // Additive optical bloom!
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };
    VkPipelineColorBlendStateCreateInfo cbs_glow = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1, .pAttachments = &cb_glow,
    };
    gpci.pStages = glow_stages;
    gpci.pVertexInputState = &vi_empty;
    gpci.pColorBlendState = &cbs_glow;
    gpci.layout = vk->glow_layout;
    VK_CHECK(vkCreateGraphicsPipelines(vk->device, VK_NULL_HANDLE, 1, &gpci, NULL, &vk->pipe_glow));

    vkDestroyShaderModule(vk->device, pbr_v, NULL);
    vkDestroyShaderModule(vk->device, pbr_f, NULL);
    vkDestroyShaderModule(vk->device, glow_v, NULL);
    vkDestroyShaderModule(vk->device, glow_f, NULL);
    return 0;
}

static int vk_engine_alloc_slab(VkEngine *vk, uint32_t min_verts, uint32_t min_indices) {
    if (vk->slab_count >= MAX_GPU_SLABS) return -1;
    int sid = vk->slab_count;
    GpuSlab *sl = &vk->slabs[sid];
    memset(sl, 0, sizeof(*sl));

    // Default 512k verts (~12 MB) + 1.5M indices (~6 MB), grown if a single mesh is even larger
    uint32_t vcap = min_verts > 524288u ? min_verts : 524288u;
    uint32_t icap = min_indices > 1572864u ? min_indices : 1572864u;
    VkMemoryPropertyFlags host_props = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    if (create_buffer(vk, (VkDeviceSize)vcap * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                      host_props, &sl->vbuf, &sl->vmem) != 0) return -1;
    if (create_buffer(vk, (VkDeviceSize)icap * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                      host_props, &sl->ibuf, &sl->imem) != 0) return -1;

    void *vp = NULL, *ip = NULL;
    VK_CHECK(vkMapMemory(vk->device, sl->vmem, 0, (VkDeviceSize)vcap * sizeof(Vertex), 0, &vp));
    VK_CHECK(vkMapMemory(vk->device, sl->imem, 0, (VkDeviceSize)icap * sizeof(uint32_t), 0, &ip));
    sl->vptr = (Vertex *)vp;
    sl->iptr = (uint32_t *)ip;
    sl->vcap = vcap;
    sl->icap = icap;
    vk->slab_count++;
    return sid;
}

int vk_engine_upload_mesh(VkEngine *vk, const MeshData *mesh) {
    if (vk->mesh_count >= MAX_GPU_MESHES) return -1;

    int sid = -1;
    for (int i = 0; i < vk->slab_count; i++) {
        GpuSlab *sl = &vk->slabs[i];
        if (sl->vused + mesh->vert_count <= sl->vcap &&
            sl->iused + mesh->index_count <= sl->icap) {
            sid = i;
            break;
        }
    }
    if (sid < 0) {
        sid = vk_engine_alloc_slab(vk, mesh->vert_count, mesh->index_count);
        if (sid < 0) return -1;
    }

    GpuSlab *sl = &vk->slabs[sid];
    int id = vk->mesh_count++;
    GpuMesh *gm = &vk->meshes[id];
    gm->slab_id = sid;
    gm->vertex_offset = (int32_t)sl->vused;
    gm->first_index = sl->iused;
    gm->index_count = mesh->index_count;

    memcpy(sl->vptr + sl->vused, mesh->verts, (size_t)mesh->vert_count * sizeof(Vertex));
    memcpy(sl->iptr + sl->iused, mesh->indices, (size_t)mesh->index_count * sizeof(uint32_t));
    sl->vused += mesh->vert_count;
    sl->iused += mesh->index_count;
    return id;
}

void vk_engine_begin_frame(VkEngine *vk, const FrameUBO *ubo) {
    memcpy(vk->ubo_ptr, ubo, sizeof(FrameUBO));
    vk->active_pipe = 0;
    vk->active_slab = -1;

    vkResetCommandBuffer(vk->cmd, 0);
    VkCommandBufferBeginInfo bi = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    vkBeginCommandBuffer(vk->cmd, &bi);

    VkClearValue clears[2];
    clears[0].color = (VkClearColorValue){ .float32 = {0.028f, 0.045f, 0.095f, 1.0f} };
    clears[1].depthStencil = (VkClearDepthStencilValue){ .depth = 1.0f, .stencil = 0 };

    VkRenderPassBeginInfo rpbi = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = vk->render_pass,
        .framebuffer = vk->framebuffer,
        .renderArea = { .offset = {0, 0}, .extent = {vk->width, vk->height} },
        .clearValueCount = 2,
        .pClearValues = clears,
    };
    vkCmdBeginRenderPass(vk->cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
}

void vk_engine_draw_mesh(VkEngine *vk, int mesh_id, const PbrPush *push, int transparent) {
    int want = transparent ? 2 : 1;
    if (vk->active_pipe != want) {
        vkCmdBindPipeline(vk->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, transparent ? vk->pipe_trans : vk->pipe_opaque);
        vkCmdBindDescriptorSets(vk->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk->pbr_layout, 0, 1, &vk->desc_set, 0, NULL);
        vk->active_pipe = want;
    }
    GpuMesh *gm = &vk->meshes[mesh_id];
    if (vk->active_slab != gm->slab_id) {
        GpuSlab *sl = &vk->slabs[gm->slab_id];
        VkDeviceSize off = 0;
        vkCmdBindVertexBuffers(vk->cmd, 0, 1, &sl->vbuf, &off);
        vkCmdBindIndexBuffer(vk->cmd, sl->ibuf, 0, VK_INDEX_TYPE_UINT32);
        vk->active_slab = gm->slab_id;
    }
    // Pre-linearize per-draw uniform sRGB albedo/emissive & roughness envAtten once on CPU (eliminates 7 pow() calls per pixel!)
    PbrPush p = *push;
    if (p.matParams.w <= 0.5f) {
        p.baseColor.x = p.baseColor.x > 0.0f ? powf(p.baseColor.x, 2.2f) : 0.0f;
        p.baseColor.y = p.baseColor.y > 0.0f ? powf(p.baseColor.y, 2.2f) : 0.0f;
        p.baseColor.z = p.baseColor.z > 0.0f ? powf(p.baseColor.z, 2.2f) : 0.0f;
        if (p.emissive.w > 0.001f) {
            float ea = p.emissive.w;
            p.emissive.x = (p.emissive.x > 0.0f ? powf(p.emissive.x, 2.2f) : 0.0f) * ea;
            p.emissive.y = (p.emissive.y > 0.0f ? powf(p.emissive.y, 2.2f) : 0.0f) * ea;
            p.emissive.z = (p.emissive.z > 0.0f ? powf(p.emissive.z, 2.2f) : 0.0f) * ea;
        } else {
            p.emissive.x = p.emissive.y = p.emissive.z = 0.0f;
        }
        float r = clampf(p.matParams.x, 0.05f, 0.98f);
        float env_atten = powf(clampf(1.0f - r * 0.85f, 0.05f, 1.0f), 1.65f);
        p.matParams.w = -env_atten; // Always < 0 (preserves lit branch w <= 0.5)
    }
    vkCmdPushConstants(vk->cmd, vk->pbr_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PbrPush), &p);
    vkCmdDrawIndexed(vk->cmd, gm->index_count, 1, gm->first_index, gm->vertex_offset, 0);
}

void vk_engine_draw_glow(VkEngine *vk, const GlowPush *push) {
    if (vk->active_pipe != 3) {
        vkCmdBindPipeline(vk->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk->pipe_glow);
        vkCmdBindDescriptorSets(vk->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk->glow_layout, 0, 1, &vk->desc_set, 0, NULL);
        vk->active_pipe = 3;
    }
    vkCmdPushConstants(vk->cmd, vk->glow_layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(GlowPush), push);
    vkCmdDraw(vk->cmd, 6, 1, 0, 0);
}

uint8_t *vk_engine_end_frame_readback(VkEngine *vk) {
    vkCmdEndRenderPass(vk->cmd);

    VkBufferImageCopy region = {
        .bufferOffset = 0,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource = { .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1 },
        .imageOffset = {0, 0, 0},
        .imageExtent = {vk->width, vk->height, 1},
    };
    vkCmdCopyImageToBuffer(vk->cmd, vk->color_img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, vk->readback_buf, 1, &region);
    vkEndCommandBuffer(vk->cmd);

    vkResetFences(vk->device, 1, &vk->fence);
    VkSubmitInfo si = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &vk->cmd,
    };
    vkQueueSubmit(vk->queue, 1, &si, vk->fence);
    vkWaitForFences(vk->device, 1, &vk->fence, VK_TRUE, UINT64_MAX);
    return vk->readback_ptr;
}

void vk_engine_destroy(VkEngine *vk) {
    if (!vk->device) return;
    vkDeviceWaitIdle(vk->device);

    for (int i = 0; i < vk->slab_count; i++) {
        GpuSlab *sl = &vk->slabs[i];
        vkUnmapMemory(vk->device, sl->vmem);
        vkDestroyBuffer(vk->device, sl->vbuf, NULL);
        vkFreeMemory(vk->device, sl->vmem, NULL);
        vkUnmapMemory(vk->device, sl->imem);
        vkDestroyBuffer(vk->device, sl->ibuf, NULL);
        vkFreeMemory(vk->device, sl->imem, NULL);
    }

    vkDestroyPipeline(vk->device, vk->pipe_opaque, NULL);
    vkDestroyPipeline(vk->device, vk->pipe_trans, NULL);
    vkDestroyPipeline(vk->device, vk->pipe_glow, NULL);
    vkDestroyPipelineLayout(vk->device, vk->pbr_layout, NULL);
    vkDestroyPipelineLayout(vk->device, vk->glow_layout, NULL);
    vkDestroyDescriptorPool(vk->device, vk->desc_pool, NULL);
    vkDestroyDescriptorSetLayout(vk->device, vk->desc_layout, NULL);

    vkUnmapMemory(vk->device, vk->ubo_mem);
    vkDestroyBuffer(vk->device, vk->ubo_buf, NULL);
    vkFreeMemory(vk->device, vk->ubo_mem, NULL);

    vkUnmapMemory(vk->device, vk->readback_mem);
    vkDestroyBuffer(vk->device, vk->readback_buf, NULL);
    vkFreeMemory(vk->device, vk->readback_mem, NULL);

    vkDestroyFramebuffer(vk->device, vk->framebuffer, NULL);
    vkDestroyRenderPass(vk->device, vk->render_pass, NULL);

    vkDestroyImageView(vk->device, vk->depth_view, NULL);
    vkDestroyImage(vk->device, vk->depth_img, NULL);
    vkFreeMemory(vk->device, vk->depth_mem, NULL);

    if (vk->msaa_img) {
        vkDestroyImageView(vk->device, vk->msaa_view, NULL);
        vkDestroyImage(vk->device, vk->msaa_img, NULL);
        vkFreeMemory(vk->device, vk->msaa_mem, NULL);
    }

    vkDestroyImageView(vk->device, vk->color_view, NULL);
    vkDestroyImage(vk->device, vk->color_img, NULL);
    vkFreeMemory(vk->device, vk->color_mem, NULL);

    vkDestroyFence(vk->device, vk->fence, NULL);
    vkDestroyCommandPool(vk->device, vk->cmd_pool, NULL);
    vkDestroyDevice(vk->device, NULL);
    vkDestroyInstance(vk->instance, NULL);
}
