#include "vulkan_renderer.h"
#include "vulkan_scene_shaders.h"

#include <android/log.h>

#include <algorithm>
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
