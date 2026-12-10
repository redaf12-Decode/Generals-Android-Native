#include "vulkan_renderer.h"
#include "vulkan_scene_shaders.h"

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
    if (size <= sceneVertexBufferCapacity_ && sceneVertexBufferMapped_ != nullptr) {
        return true;
    }
    size_t capacity = sceneVertexBufferCapacity_ == 0 ? size : sceneVertexBufferCapacity_;
    while (capacity < size) {
        capacity *= 2;
    }

    DestroySceneVertexBuffer();
    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = capacity;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(device_, &bufferInfo, nullptr, &sceneVertexBuffer_) != VK_SUCCESS) {
        return false;
    }

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device_, sceneVertexBuffer_, &requirements);
    VkMemoryAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocateInfo.allocationSize = requirements.size;
    allocateInfo.memoryTypeIndex = FindMemoryType(requirements.memoryTypeBits,
                                                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                       VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (vkAllocateMemory(device_, &allocateInfo, nullptr, &sceneVertexBufferMemory_) != VK_SUCCESS) {
        vkDestroyBuffer(device_, sceneVertexBuffer_, nullptr);
        sceneVertexBuffer_ = VK_NULL_HANDLE;
        return false;
    }
    vkBindBufferMemory(device_, sceneVertexBuffer_, sceneVertexBufferMemory_, 0);
    if (vkMapMemory(device_, sceneVertexBufferMemory_, 0, capacity, 0,
                    &sceneVertexBufferMapped_) != VK_SUCCESS) {
        sceneVertexBufferMapped_ = nullptr;
        return false;
    }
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
}

void VulkanRenderer::AppendSceneDemo(std::vector<SceneDraw>& scenes) {
    SceneCamera camera;
    {
        std::lock_guard<std::mutex> lock(sceneCameraMutex_);
        camera = sceneCamera_;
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

    SceneDraw draw;
    std::memcpy(draw.mvp, mvp, sizeof(draw.mvp));
    constexpr int kCells = 28;
    constexpr float kSpacing = 1.0f;
    const float origin = -0.5f * (kCells - 1) * kSpacing;
    draw.vertices.reserve(kCells * kCells * 6);

    auto height = [&](int xIndex, int zIndex) {
        const float x = origin + xIndex * kSpacing;
        const float z = origin + zIndex * kSpacing;
        return std::sin(x * 0.35f) * std::cos(z * 0.35f) * 2.2f;
    };
    auto color = [](float y) {
        const float t = std::clamp((y + 2.2f) / 4.4f, 0.0f, 1.0f);
        return SceneVertex{0.0f, 0.0f, 0.0f,
                           0.18f + 0.32f * t, 0.55f + 0.25f * (1.0f - t),
                           0.18f, 1.0f};
    };

    for (int zIndex = 0; zIndex < kCells - 1; ++zIndex) {
        for (int xIndex = 0; xIndex < kCells - 1; ++xIndex) {
            const float x0 = origin + xIndex * kSpacing;
            const float x1 = x0 + kSpacing;
            const float z0 = origin + zIndex * kSpacing;
            const float z1 = z0 + kSpacing;
            const float y00 = height(xIndex, zIndex);
            const float y10 = height(xIndex + 1, zIndex);
            const float y01 = height(xIndex, zIndex + 1);
            const float y11 = height(xIndex + 1, zIndex + 1);

            SceneVertex v00 = color(y00);
            v00.x = x0; v00.y = y00; v00.z = z0;
            SceneVertex v10 = color(y10);
            v10.x = x1; v10.y = y10; v10.z = z0;
            SceneVertex v01 = color(y01);
            v01.x = x0; v01.y = y01; v01.z = z1;
            SceneVertex v11 = color(y11);
            v11.x = x1; v11.y = y11; v11.z = z1;

            draw.vertices.push_back(v00);
            draw.vertices.push_back(v10);
            draw.vertices.push_back(v11);
            draw.vertices.push_back(v00);
            draw.vertices.push_back(v11);
            draw.vertices.push_back(v01);
        }
    }
    scenes.push_back(std::move(draw));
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
