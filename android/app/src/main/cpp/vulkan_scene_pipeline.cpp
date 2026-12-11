#include "vulkan_renderer.h"
#include "vulkan_scene_shaders.h"
#include "vulkan_scene_texture_shaders.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace {

constexpr const char* kTag = "GeneralsXVulkan";

void LogInfo(const char* message) {
    __android_log_print(ANDROID_LOG_INFO, kTag, "%s", message);
}

void LogError(const char* message, VkResult result) {
    __android_log_print(ANDROID_LOG_ERROR, kTag, "%s (VkResult=%d)", message, static_cast<int>(result));
}

struct Vec3 {
    float x;
    float y;
    float z;
};

Vec3 Subtract(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 Cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vec3 Normalize(const Vec3& v) {
    const float length = std::sqrt(Dot(v, v));
    if (length <= 0.00001f) {
        return {0.0f, 0.0f, 0.0f};
    }
    return {v.x / length, v.y / length, v.z / length};
}

void MakeLookAt(const Vec3& eye, const Vec3& target, const Vec3& up, float out[16]) {
    const Vec3 forward = Normalize(Subtract(target, eye));
    const Vec3 side = Normalize(Cross(forward, up));
    const Vec3 correctedUp = Cross(side, forward);
    out[0] = side.x;
    out[1] = correctedUp.x;
    out[2] = -forward.x;
    out[3] = 0.0f;
    out[4] = side.y;
    out[5] = correctedUp.y;
    out[6] = -forward.y;
    out[7] = 0.0f;
    out[8] = side.z;
    out[9] = correctedUp.z;
    out[10] = -forward.z;
    out[11] = 0.0f;
    out[12] = -Dot(side, eye);
    out[13] = -Dot(correctedUp, eye);
    out[14] = Dot(forward, eye);
    out[15] = 1.0f;
}

void MakePerspective(float fovRadians, float aspect, float nearZ, float farZ, float out[16]) {
    const float f = 1.0f / std::tan(fovRadians * 0.5f);
    std::memset(out, 0, 16 * sizeof(float));
    out[0] = f / aspect;
    out[5] = f;
    out[10] = (farZ + nearZ) / (nearZ - farZ);
    out[11] = -1.0f;
    out[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
}

void Multiply(const float a[16], const float b[16], float out[16]) {
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float value = 0.0f;
            for (int k = 0; k < 4; ++k) {
                value += a[k * 4 + row] * b[column * 4 + k];
            }
            out[column * 4 + row] = value;
        }
    }
}

}  // namespace

bool VulkanRenderer::CreateScenePipeline() {
    VkShaderModule vertexModule = VK_NULL_HANDLE;
    VkShaderModule fragmentModule = VK_NULL_HANDLE;

    VkShaderModuleCreateInfo shaderInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    shaderInfo.codeSize = sizeof(kScene3DVertSpv);
    shaderInfo.pCode = kScene3DVertSpv;
    if (vkCreateShaderModule(device_, &shaderInfo, nullptr, &vertexModule) != VK_SUCCESS) {
        LogInfo("Failed to create scene vertex shader module");
        return false;
    }
    shaderInfo.codeSize = sizeof(kScene3DFragSpv);
    shaderInfo.pCode = kScene3DFragSpv;
    if (vkCreateShaderModule(device_, &shaderInfo, nullptr, &fragmentModule) != VK_SUCCESS) {
        vkDestroyShaderModule(device_, vertexModule, nullptr);
        LogInfo("Failed to create scene fragment shader module");
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertexModule;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragmentModule;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(SceneVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attributes[2]{};
    attributes[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT,
                     static_cast<uint32_t>(offsetof(SceneVertex, x))};
    attributes[1] = {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
                     static_cast<uint32_t>(offsetof(SceneVertex, r))};

    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 2;
    vertexInput.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.blendEnable = VK_FALSE;
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    colorBlend.attachmentCount = 1;
    colorBlend.pAttachments = &blendAttachment;

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = dynamicStates;

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset = 0;
    pushRange.size = 16 * sizeof(float);

    VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;
    if (vkCreatePipelineLayout(device_, &layoutInfo, nullptr, &scenePipelineLayout_) != VK_SUCCESS) {
        vkDestroyShaderModule(device_, fragmentModule, nullptr);
        vkDestroyShaderModule(device_, vertexModule, nullptr);
        LogInfo("Failed to create scene pipeline layout");
        return false;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &raster;
    pipelineInfo.pMultisampleState = &multisample;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlend;
    pipelineInfo.pDynamicState = &dynamic;
    pipelineInfo.layout = scenePipelineLayout_;
    pipelineInfo.renderPass = renderPass_;
    pipelineInfo.subpass = 0;

    const VkResult result = vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &pipelineInfo,
                                                     nullptr, &scenePipeline_);
    vkDestroyShaderModule(device_, fragmentModule, nullptr);
    vkDestroyShaderModule(device_, vertexModule, nullptr);
    if (result != VK_SUCCESS) {
        LogError("vkCreateGraphicsPipelines(scene) failed", result);
        return false;
    }
    return true;
}

void VulkanRenderer::DestroyScenePipeline() {
    if (scenePipeline_ != VK_NULL_HANDLE) {
        vkDestroyPipeline(device_, scenePipeline_, nullptr);
        scenePipeline_ = VK_NULL_HANDLE;
    }
    if (scenePipelineLayout_ != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device_, scenePipelineLayout_, nullptr);
        scenePipelineLayout_ = VK_NULL_HANDLE;
    }
}

bool VulkanRenderer::EnsureSceneVertexBuffer(size_t size) {
    if (size <= sceneVertexBufferCapacity_ && sceneVertexBuffer_ != VK_NULL_HANDLE) {
        return true;
    }
    size_t capacity = sceneVertexBufferCapacity_ == 0 ? size : sceneVertexBufferCapacity_;
    while (capacity < size) {
        capacity *= 2;
    }

    DestroySceneVertexBuffer();
    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = capacity;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(device_, &bufferInfo, nullptr, &sceneVertexBuffer_) != VK_SUCCESS) {
        return false;
    }

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device_, sceneVertexBuffer_, &requirements);
    VkMemoryAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocateInfo.allocationSize = requirements.size;
    allocateInfo.memoryTypeIndex = FindMemoryType(requirements.memoryTypeBits,
                                                   VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(device_, &allocateInfo, nullptr, &sceneVertexBufferMemory_) != VK_SUCCESS) {
        vkDestroyBuffer(device_, sceneVertexBuffer_, nullptr);
        sceneVertexBuffer_ = VK_NULL_HANDLE;
        return false;
    }
    vkBindBufferMemory(device_, sceneVertexBuffer_, sceneVertexBufferMemory_, 0);
    sceneVertexBufferMapped_ = nullptr;
    sceneVertexBufferCapacity_ = capacity;
    return true;
}

void VulkanRenderer::DestroySceneVertexBuffer() {
    if (sceneVertexBufferMapped_ != nullptr) {
        vkUnmapMemory(device_, sceneVertexBufferMemory_);
        sceneVertexBufferMapped_ = nullptr;
    }
    if (sceneVertexBuffer_ != VK_NULL_HANDLE) {
        vkDestroyBuffer(device_, sceneVertexBuffer_, nullptr);
        sceneVertexBuffer_ = VK_NULL_HANDLE;
    }
    if (sceneVertexBufferMemory_ != VK_NULL_HANDLE) {
        vkFreeMemory(device_, sceneVertexBufferMemory_, nullptr);
        sceneVertexBufferMemory_ = VK_NULL_HANDLE;
    }
    sceneVertexBufferCapacity_ = 0;
}

void VulkanRenderer::AddSceneMesh(const float mvp[16], const SceneVertex* vertices,
                                  size_t vertexCount) {
    if (mvp == nullptr || vertices == nullptr || vertexCount == 0) {
        return;
    }
    SceneDraw draw;
    std::memcpy(draw.mvp, mvp, sizeof(draw.mvp));
    draw.vertices.assign(vertices, vertices + vertexCount);
    std::lock_guard<std::mutex> lock(sceneMutex_);
    if (sceneDraws_.size() < 4096) {
        sceneDraws_.push_back(std::move(draw));
    }
}

void VulkanRenderer::SetSceneCamera(const float eye[3], const float target[3],
                                    const float up[3], float fovRadians,
                                    float nearZ, float farZ) {
    if (eye == nullptr || target == nullptr || up == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(sceneCameraMutex_);
    std::memcpy(sceneCamera_.eye, eye, sizeof(sceneCamera_.eye));
    std::memcpy(sceneCamera_.target, target, sizeof(sceneCamera_.target));
    std::memcpy(sceneCamera_.up, up, sizeof(sceneCamera_.up));
    sceneCamera_.fovRadians = fovRadians;
    sceneCamera_.nearZ = nearZ;
    sceneCamera_.farZ = farZ;
}

void VulkanRenderer::SetSceneDemo(bool enabled) {
    sceneDemoEnabled_ = enabled;
    if (enabled) {
        const float eye[3] = {0.0f, 16.0f, 28.0f};
        const float target[3] = {0.0f, 0.0f, 0.0f};
        const float up[3] = {0.0f, 1.0f, 0.0f};
        SetSceneCamera(eye, target, up, 0.9f, 0.1f, 200.0f);
    }
}

void VulkanRenderer::AppendSceneDemo(std::vector<SceneDraw>& scenes,
                                     std::vector<SceneTexturedDraw>& texturedScenes) {
    (void)scenes;
    SceneCamera camera;
    {
        std::lock_guard<std::mutex> lock(sceneCameraMutex_);
        camera = sceneCamera_;
    }

    auto texture = textures_.find("terrain_demo");
    if (texture == textures_.end()) {
        const float identity[16] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f,
        };
        SceneDraw fallback;
        std::memcpy(fallback.mvp, identity, sizeof(fallback.mvp));
        fallback.vertices = {
            {-0.7f, -0.6f, 0.5f, 1.0f, 0.2f, 0.2f, 1.0f},
            {0.7f, -0.6f, 0.5f, 0.2f, 1.0f, 0.2f, 1.0f},
            {0.0f, 0.7f, 0.5f, 0.2f, 0.2f, 1.0f, 1.0f},
        };
        scenes.push_back(std::move(fallback));
        return;
    }

    float view[16];
    float projection[16];
    float mvp[16];
    MakeLookAt({camera.eye[0], camera.eye[1], camera.eye[2]},
               {camera.target[0], camera.target[1], camera.target[2]},
               {camera.up[0], camera.up[1], camera.up[2]}, view);
    const float aspect = swapchainExtent_.height == 0
                             ? 1.0f
                             : static_cast<float>(swapchainExtent_.width) /
                                   static_cast<float>(swapchainExtent_.height);
    MakePerspective(camera.fovRadians, aspect, camera.nearZ, camera.farZ, projection);
    Multiply(projection, view, mvp);

    SceneTexturedDraw draw;
    std::memcpy(draw.mvp, mvp, sizeof(draw.mvp));
    draw.descriptorSet = texture->second.descriptorSet;
    constexpr int kCells = 28;
    constexpr float kSpacing = 1.0f;
    const float origin = -0.5f * (kCells - 1) * kSpacing;
    draw.vertices.reserve(kCells * kCells * 6);

    auto height = [&](int xIndex, int zIndex) {
        const float x = origin + xIndex * kSpacing;
        const float z = origin + zIndex * kSpacing;
        return std::sin(x * 0.35f) * std::cos(z * 0.35f) * 2.2f;
    };
    auto vertex = [&](int xIndex, int zIndex) {
        SceneTexturedVertex value{};
        value.x = origin + xIndex * kSpacing;
        value.z = origin + zIndex * kSpacing;
        value.y = height(xIndex, zIndex);
        value.u = static_cast<float>(xIndex) / static_cast<float>(kCells - 1);
        value.v = static_cast<float>(zIndex) / static_cast<float>(kCells - 1);
        value.r = 1.0f;
        value.g = 1.0f;
        value.b = 1.0f;
        value.a = 1.0f;
        return value;
    };

    for (int zIndex = 0; zIndex < kCells - 1; ++zIndex) {
        for (int xIndex = 0; xIndex < kCells - 1; ++xIndex) {
            const SceneTexturedVertex v00 = vertex(xIndex, zIndex);
            const SceneTexturedVertex v10 = vertex(xIndex + 1, zIndex);
            const SceneTexturedVertex v01 = vertex(xIndex, zIndex + 1);
            const SceneTexturedVertex v11 = vertex(xIndex + 1, zIndex + 1);

            draw.vertices.push_back(v00);
            draw.vertices.push_back(v10);
            draw.vertices.push_back(v11);
            draw.vertices.push_back(v00);
            draw.vertices.push_back(v11);
            draw.vertices.push_back(v01);
        }
    }
    texturedScenes.push_back(std::move(draw));
}

void VulkanRenderer::AddSceneTestTriangle() {
    const float mvp[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };
    const SceneVertex vertices[] = {
        {-0.7f, -0.6f, 0.5f, 1.0f, 0.2f, 0.2f, 1.0f},
        {0.7f, -0.6f, 0.5f, 0.2f, 1.0f, 0.2f, 1.0f},
        {0.0f, 0.7f, 0.5f, 0.2f, 0.2f, 1.0f, 1.0f},
    };
    AddSceneMesh(mvp, vertices, sizeof(vertices) / sizeof(vertices[0]));
}

bool VulkanRenderer::CreateSceneTexturedPipeline() {
    VkShaderModule vertexModule = VK_NULL_HANDLE;
    VkShaderModule fragmentModule = VK_NULL_HANDLE;

    VkShaderModuleCreateInfo shaderInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    shaderInfo.codeSize = sizeof(kScene3DTexturedVertSpv);
    shaderInfo.pCode = kScene3DTexturedVertSpv;
    if (vkCreateShaderModule(device_, &shaderInfo, nullptr, &vertexModule) != VK_SUCCESS) {
        LogInfo("Failed to create textured scene vertex shader module");
        return false;
    }
    shaderInfo.codeSize = sizeof(kScene3DTexturedFragSpv);
    shaderInfo.pCode = kScene3DTexturedFragSpv;
    if (vkCreateShaderModule(device_, &shaderInfo, nullptr, &fragmentModule) != VK_SUCCESS) {
        vkDestroyShaderModule(device_, vertexModule, nullptr);
        LogInfo("Failed to create textured scene fragment shader module");
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertexModule;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragmentModule;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(SceneTexturedVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attributes[3]{};
    attributes[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT,
                     static_cast<uint32_t>(offsetof(SceneTexturedVertex, x))};
    attributes[1] = {1, 0, VK_FORMAT_R32G32_SFLOAT,
                     static_cast<uint32_t>(offsetof(SceneTexturedVertex, u))};
    attributes[2] = {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
                     static_cast<uint32_t>(offsetof(SceneTexturedVertex, r))};

    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.blendEnable = VK_TRUE;
    blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    colorBlend.attachmentCount = 1;
    colorBlend.pAttachments = &blendAttachment;

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = dynamicStates;

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset = 0;
    pushRange.size = 16 * sizeof(float);

    VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &descriptorSetLayout_;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;
    if (vkCreatePipelineLayout(device_, &layoutInfo, nullptr, &sceneTexturedPipelineLayout_) != VK_SUCCESS) {
        vkDestroyShaderModule(device_, fragmentModule, nullptr);
        vkDestroyShaderModule(device_, vertexModule, nullptr);
        LogInfo("Failed to create textured scene pipeline layout");
        return false;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &raster;
    pipelineInfo.pMultisampleState = &multisample;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlend;
    pipelineInfo.pDynamicState = &dynamic;
    pipelineInfo.layout = sceneTexturedPipelineLayout_;
    pipelineInfo.renderPass = renderPass_;
    pipelineInfo.subpass = 0;

    const VkResult result = vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &pipelineInfo,
                                                     nullptr, &sceneTexturedPipeline_);
    vkDestroyShaderModule(device_, fragmentModule, nullptr);
    vkDestroyShaderModule(device_, vertexModule, nullptr);
    if (result != VK_SUCCESS) {
        LogError("vkCreateGraphicsPipelines(scene textured) failed", result);
        return false;
    }
    return true;
}

void VulkanRenderer::DestroySceneTexturedPipeline() {
    if (sceneTexturedPipeline_ != VK_NULL_HANDLE) {
        vkDestroyPipeline(device_, sceneTexturedPipeline_, nullptr);
        sceneTexturedPipeline_ = VK_NULL_HANDLE;
    }
    if (sceneTexturedPipelineLayout_ != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device_, sceneTexturedPipelineLayout_, nullptr);
        sceneTexturedPipelineLayout_ = VK_NULL_HANDLE;
    }
}

VkDescriptorSet VulkanRenderer::EnsureTexture(const std::string& key, const uint8_t* rgba,
                                              int width, int height) {
    auto found = textures_.find(key);
    if (found != textures_.end()) {
        return found->second.descriptorSet;
    }
    if (!CreateTexture(key, rgba, width, height)) {
        return VK_NULL_HANDLE;
    }
    found = textures_.find(key);
    return found == textures_.end() ? VK_NULL_HANDLE : found->second.descriptorSet;
}

bool VulkanRenderer::CreateDemoTerrainTexture() {
    constexpr int kSize = 64;
    std::vector<uint8_t> pixels(static_cast<size_t>(kSize) * kSize * 4);
    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            const bool light = (((x / 8) + (y / 8)) & 1) != 0;
            const int noise = ((x * 13 + y * 7) % 11) - 5;
            const int baseR = light ? 78 : 54;
            const int baseG = light ? 126 : 94;
            const int baseB = light ? 58 : 42;
            const size_t index = (static_cast<size_t>(y) * kSize + x) * 4;
            pixels[index + 0] = static_cast<uint8_t>(std::clamp(baseR + noise, 0, 255));
            pixels[index + 1] = static_cast<uint8_t>(std::clamp(baseG + noise, 0, 255));
            pixels[index + 2] = static_cast<uint8_t>(std::clamp(baseB + noise, 0, 255));
            pixels[index + 3] = 255;
        }
    }
    return EnsureTexture("terrain_demo", pixels.data(), kSize, kSize) != VK_NULL_HANDLE;
}

void VulkanRenderer::AddSceneTexturedMesh(const float mvp[16],
                                          const SceneTexturedVertex* vertices,
                                          size_t vertexCount, const char* textureKey,
                                          const uint8_t* rgba, int texWidth, int texHeight) {
    if (mvp == nullptr || vertices == nullptr || vertexCount == 0 || textureKey == nullptr) {
        return;
    }
    const VkDescriptorSet descriptorSet = EnsureTexture(textureKey, rgba, texWidth, texHeight);
    if (descriptorSet == VK_NULL_HANDLE) {
        return;
    }
    SceneTexturedDraw draw;
    std::memcpy(draw.mvp, mvp, sizeof(draw.mvp));
    draw.descriptorSet = descriptorSet;
    draw.vertices.assign(vertices, vertices + vertexCount);
    std::lock_guard<std::mutex> lock(sceneTexturedMutex_);
    if (sceneTexturedDraws_.size() < 4096) {
        sceneTexturedDraws_.push_back(std::move(draw));
    }
}
