#include "vulkan_renderer.h"
#include "vulkan_shaders.h"
#include "vulkan_scene_shaders.h"

#include <android/log.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <limits>

namespace {

constexpr const char* kTag = "GeneralsXVulkan";

void LogInfo(const char* message) {
    __android_log_print(ANDROID_LOG_INFO, kTag, "%s", message);
}

void LogError(const char* message, VkResult result) {
    __android_log_print(ANDROID_LOG_ERROR, kTag, "%s (VkResult=%d)", message, static_cast<int>(result));
}

}  // namespace

VulkanRenderer::~VulkanRenderer() {
    Shutdown();
}

bool VulkanRenderer::Initialize(ANativeWindow* window) {
    window_ = window;
    if (window_ == nullptr) {
        LogInfo("Initialize: null ANativeWindow");
        return false;
    }

    if (!CreateInstance() || !CreateSurface() || !PickPhysicalDevice() || !CreateDevice() ||
        !CreateSwapchain() || !CreateImageViews() || !CreateDepthResources() ||
        !CreateRenderPass() || !CreateFramebuffers() || !CreateCommandPool() ||
        !CreateCommandBuffers() || !CreateSyncObjects() || !CreateDescriptorSetLayout() ||
        !CreateDescriptorPool() || !CreateGraphicsPipeline() ||
        !CreateScenePipeline() || !CreateSceneTexturedPipeline() ||
        !CreateVertexBuffer(1024 * 1024) || !EnsureSceneVertexBuffer(1024 * 1024)) {
        Shutdown();
        return false;
    }

    // A device whose host-visible memory cannot map still presents a frame; the demo then
    // falls back to untextured geometry instead of failing initialization.
    CreateDemoTerrainTexture();

    running_ = true;
    renderThread_ = std::thread(&VulkanRenderer::RenderLoop, this);
    LogInfo("Vulkan swapchain initialized");
    return true;
}

void VulkanRenderer::Shutdown() {
    running_ = false;
    if (renderThread_.joinable()) {
        renderThread_.join();
    }

    if (device_ != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device_);
    }

    if (imageAvailable_ != VK_NULL_HANDLE) {
        vkDestroySemaphore(device_, imageAvailable_, nullptr);
        imageAvailable_ = VK_NULL_HANDLE;
    }
    if (renderFinished_ != VK_NULL_HANDLE) {
        vkDestroySemaphore(device_, renderFinished_, nullptr);
        renderFinished_ = VK_NULL_HANDLE;
    }
    if (inFlight_ != VK_NULL_HANDLE) {
        vkDestroyFence(device_, inFlight_, nullptr);
        inFlight_ = VK_NULL_HANDLE;
    }

    DestroyVertexBuffer();
    DestroySceneVertexBuffer();
    for (auto& pair : textures_) {
        TextureEntry& texture = pair.second;
        if (texture.sampler != VK_NULL_HANDLE) {
            vkDestroySampler(device_, texture.sampler, nullptr);
        }
        if (texture.view != VK_NULL_HANDLE) {
            vkDestroyImageView(device_, texture.view, nullptr);
        }
        if (texture.image != VK_NULL_HANDLE) {
            vkDestroyImage(device_, texture.image, nullptr);
        }
        if (texture.memory != VK_NULL_HANDLE) {
            vkFreeMemory(device_, texture.memory, nullptr);
        }
    }
    textures_.clear();
    DestroyGraphicsPipeline();
    DestroyScenePipeline();
    DestroySceneTexturedPipeline();
    if (descriptorPool_ != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(device_, descriptorPool_, nullptr);
        descriptorPool_ = VK_NULL_HANDLE;
    }
    if (descriptorSetLayout_ != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(device_, descriptorSetLayout_, nullptr);
        descriptorSetLayout_ = VK_NULL_HANDLE;
    }

    if (commandPool_ != VK_NULL_HANDLE) {
        vkDestroyCommandPool(device_, commandPool_, nullptr);
        commandPool_ = VK_NULL_HANDLE;
    }
    commandBuffers_.clear();

    DestroySwapchain();
    DestroyDepthResources();

    if (renderPass_ != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device_, renderPass_, nullptr);
        renderPass_ = VK_NULL_HANDLE;
    }
    if (device_ != VK_NULL_HANDLE) {
        vkDestroyDevice(device_, nullptr);
        device_ = VK_NULL_HANDLE;
    }
    if (surface_ != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
    }
    if (instance_ != VK_NULL_HANDLE) {
        vkDestroyInstance(instance_, nullptr);
        instance_ = VK_NULL_HANDLE;
    }
    if (window_ != nullptr) {
        ANativeWindow_release(window_);
        window_ = nullptr;
    }
}

void VulkanRenderer::Resize(int /*width*/, int /*height*/) {
    framebufferResized_ = true;
}

void VulkanRenderer::PresentFrame() {
    // The render loop owns acquisition, recording and presentation.  Waiting
    // for device idle makes every queued draw (fill rects, lines, textured
    // quads, scene meshes) land in a presented frame before the caller
    // continues.
    std::lock_guard<std::mutex> lock(deviceMutex_);
    if (device_ == VK_NULL_HANDLE) {
        return;
    }
    vkDeviceWaitIdle(device_);
}

bool VulkanRenderer::CreateInstance() {
    VkApplicationInfo application{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    application.pApplicationName = "GeneralsX";
    application.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    application.pEngineName = "GeneralsX";
    application.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    application.apiVersion = VK_API_VERSION_1_1;

    const char* extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,
    };

    VkInstanceCreateInfo createInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    createInfo.pApplicationInfo = &application;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(std::size(extensions));
    createInfo.ppEnabledExtensionNames = extensions;

    const VkResult result = vkCreateInstance(&createInfo, nullptr, &instance_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateInstance failed", result);
        return false;
    }
    return true;
}

bool VulkanRenderer::CreateSurface() {
    VkAndroidSurfaceCreateInfoKHR createInfo{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};
    createInfo.window = window_;
    const VkResult result = vkCreateAndroidSurfaceKHR(instance_, &createInfo, nullptr, &surface_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateAndroidSurfaceKHR failed", result);
        return false;
    }
    return true;
}

int VulkanRenderer::FindQueueFamily(VkPhysicalDevice device) const {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    if (count == 0) {
        return -1;
    }

    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());
    for (uint32_t i = 0; i < count; ++i) {
        if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0) {
            continue;
        }
        VkBool32 present = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface_, &present);
        if (present == VK_TRUE) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool VulkanRenderer::HasSwapchainExtension(VkPhysicalDevice device) const {
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& extension : extensions) {
        if (std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
            return true;
        }
    }
    return false;
}

bool VulkanRenderer::PickPhysicalDevice() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance_, &count, nullptr);
    if (count == 0) {
        LogInfo("No Vulkan physical devices");
        return false;
    }

    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance_, &count, devices.data());
    for (VkPhysicalDevice device : devices) {
        const int family = FindQueueFamily(device);
        if (family < 0 || !HasSwapchainExtension(device)) {
            continue;
        }
        physicalDevice_ = device;
        queueFamilyIndex_ = static_cast<uint32_t>(family);
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        __android_log_print(ANDROID_LOG_INFO, kTag, "Using Vulkan device: %s", properties.deviceName);
        return true;
    }

    LogInfo("No Vulkan device with graphics/present queues and VK_KHR_swapchain");
    return false;
}

bool VulkanRenderer::CreateDevice() {
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queueInfo.queueFamilyIndex = queueFamilyIndex_;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;

    const char* extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo createInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    createInfo.queueCreateInfoCount = 1;
    createInfo.pQueueCreateInfos = &queueInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(std::size(extensions));
    createInfo.ppEnabledExtensionNames = extensions;

    const VkResult result = vkCreateDevice(physicalDevice_, &createInfo, nullptr, &device_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateDevice failed", result);
        return false;
    }

    vkGetDeviceQueue(device_, queueFamilyIndex_, 0, &graphicsQueue_);
    presentQueue_ = graphicsQueue_;
    return true;
}

bool VulkanRenderer::CreateSwapchain() {
    VkSurfaceCapabilitiesKHR capabilities{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice_, surface_, &capabilities);

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &formatCount, nullptr);
    if (formatCount == 0) {
        LogInfo("Surface reports no formats");
        return false;
    }
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &formatCount, formats.data());

    VkSurfaceFormatKHR surfaceFormat = formats[0];
    for (const VkSurfaceFormatKHR& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_UNORM &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            surfaceFormat = format;
            break;
        }
    }

    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice_, surface_, &presentModeCount, nullptr);
    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice_, surface_, &presentModeCount, presentModes.data());

    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
    for (VkPresentModeKHR mode : presentModes) {
        if (mode == VK_PRESENT_MODE_FIFO_KHR) {
            presentMode = mode;
            break;
        }
    }

    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == std::numeric_limits<uint32_t>::max()) {
        extent.width = static_cast<uint32_t>(ANativeWindow_getWidth(window_));
        extent.height = static_cast<uint32_t>(ANativeWindow_getHeight(window_));
        extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }

    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR createInfo{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    createInfo.surface = surface_;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform = capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    const VkResult result = vkCreateSwapchainKHR(device_, &createInfo, nullptr, &swapchain_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateSwapchainKHR failed", result);
        return false;
    }

    vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, nullptr);
    swapchainImages_.resize(imageCount);
    vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, swapchainImages_.data());

    swapchainFormat_ = surfaceFormat.format;
    swapchainExtent_ = extent;
    return true;
}

bool VulkanRenderer::CreateImageViews() {
    swapchainImageViews_.resize(swapchainImages_.size());
    for (size_t i = 0; i < swapchainImages_.size(); ++i) {
        VkImageViewCreateInfo createInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        createInfo.image = swapchainImages_[i];
        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = swapchainFormat_;
        createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

        const VkResult result = vkCreateImageView(device_, &createInfo, nullptr, &swapchainImageViews_[i]);
        if (result != VK_SUCCESS) {
            LogError("vkCreateImageView failed", result);
            return false;
        }
    }
    return true;
}

bool VulkanRenderer::CreateDepthResources() {
    depthFormat_ = VK_FORMAT_D32_SFLOAT;

    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent = {swapchainExtent_.width, swapchainExtent_.height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = depthFormat_;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult result = vkCreateImage(device_, &imageInfo, nullptr, &depthImage_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateImage(depth) failed", result);
        return false;
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetImageMemoryRequirements(device_, depthImage_, &memoryRequirements);

    VkMemoryAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocateInfo.allocationSize = memoryRequirements.size;
    allocateInfo.memoryTypeIndex = FindMemoryType(memoryRequirements.memoryTypeBits,
                                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    result = vkAllocateMemory(device_, &allocateInfo, nullptr, &depthImageMemory_);
    if (result != VK_SUCCESS) {
        LogError("vkAllocateMemory(depth) failed", result);
        return false;
    }
    vkBindImageMemory(device_, depthImage_, depthImageMemory_, 0);

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = depthImage_;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = depthFormat_;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    result = vkCreateImageView(device_, &viewInfo, nullptr, &depthImageView_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateImageView(depth) failed", result);
        return false;
    }
    return true;
}

void VulkanRenderer::DestroyDepthResources() {
    if (depthImageView_ != VK_NULL_HANDLE) {
        vkDestroyImageView(device_, depthImageView_, nullptr);
        depthImageView_ = VK_NULL_HANDLE;
    }
    if (depthImage_ != VK_NULL_HANDLE) {
        vkDestroyImage(device_, depthImage_, nullptr);
        depthImage_ = VK_NULL_HANDLE;
    }
    if (depthImageMemory_ != VK_NULL_HANDLE) {
        vkFreeMemory(device_, depthImageMemory_, nullptr);
        depthImageMemory_ = VK_NULL_HANDLE;
    }
}

bool VulkanRenderer::CreateRenderPass() {
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = swapchainFormat_;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depthAttachment{};
    depthAttachment.format = depthFormat_;
    depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorReference{};
    colorReference.attachment = 0;
    colorReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthReference{};
    depthReference.attachment = 1;
    depthReference.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorReference;
    subpass.pDepthStencilAttachment = &depthReference;

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                               VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    const VkAttachmentDescription attachments[] = {colorAttachment, depthAttachment};
    VkRenderPassCreateInfo createInfo{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    createInfo.attachmentCount = 2;
    createInfo.pAttachments = attachments;
    createInfo.subpassCount = 1;
    createInfo.pSubpasses = &subpass;
    createInfo.dependencyCount = 1;
    createInfo.pDependencies = &dependency;

    const VkResult result = vkCreateRenderPass(device_, &createInfo, nullptr, &renderPass_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateRenderPass failed", result);
        return false;
    }
    return true;
}

bool VulkanRenderer::CreateFramebuffers() {
    framebuffers_.resize(swapchainImageViews_.size());
    for (size_t i = 0; i < swapchainImageViews_.size(); ++i) {
        const VkImageView attachments[] = {swapchainImageViews_[i], depthImageView_};
        VkFramebufferCreateInfo createInfo{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        createInfo.renderPass = renderPass_;
        createInfo.attachmentCount = 2;
        createInfo.pAttachments = attachments;
        createInfo.width = swapchainExtent_.width;
        createInfo.height = swapchainExtent_.height;
        createInfo.layers = 1;

        const VkResult result = vkCreateFramebuffer(device_, &createInfo, nullptr, &framebuffers_[i]);
        if (result != VK_SUCCESS) {
            LogError("vkCreateFramebuffer failed", result);
            return false;
        }
    }
    return true;
}

bool VulkanRenderer::CreateCommandPool() {
    VkCommandPoolCreateInfo createInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    createInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    createInfo.queueFamilyIndex = queueFamilyIndex_;

    const VkResult result = vkCreateCommandPool(device_, &createInfo, nullptr, &commandPool_);
    if (result != VK_SUCCESS) {
        LogError("vkCreateCommandPool failed", result);
        return false;
    }
    return true;
}

bool VulkanRenderer::CreateCommandBuffers() {
    if (!commandBuffers_.empty()) {
        vkFreeCommandBuffers(device_, commandPool_, static_cast<uint32_t>(commandBuffers_.size()), commandBuffers_.data());
        commandBuffers_.clear();
    }

    commandBuffers_.resize(swapchainImages_.size());
    VkCommandBufferAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocateInfo.commandPool = commandPool_;
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocateInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers_.size());

    const VkResult result = vkAllocateCommandBuffers(device_, &allocateInfo, commandBuffers_.data());
    if (result != VK_SUCCESS) {
        LogError("vkAllocateCommandBuffers failed", result);
        return false;
    }
    return true;
}

bool VulkanRenderer::CreateSyncObjects() {
    VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    if (vkCreateSemaphore(device_, &semaphoreInfo, nullptr, &imageAvailable_) != VK_SUCCESS ||
        vkCreateSemaphore(device_, &semaphoreInfo, nullptr, &renderFinished_) != VK_SUCCESS ||
        vkCreateFence(device_, &fenceInfo, nullptr, &inFlight_) != VK_SUCCESS) {
        LogInfo("Failed to create Vulkan synchronisation objects");
        return false;
    }
    return true;
}

void VulkanRenderer::DestroySwapchain() {
    DestroyDepthResources();
    for (VkFramebuffer framebuffer : framebuffers_) {
        vkDestroyFramebuffer(device_, framebuffer, nullptr);
    }
    framebuffers_.clear();

    for (VkImageView view : swapchainImageViews_) {
        vkDestroyImageView(device_, view, nullptr);
    }
    swapchainImageViews_.clear();

    if (swapchain_ != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(device_, swapchain_, nullptr);
        swapchain_ = VK_NULL_HANDLE;
    }
    swapchainImages_.clear();
}

bool VulkanRenderer::RecreateSwapchain() {
    vkDeviceWaitIdle(device_);
    DestroyGraphicsPipeline();
    DestroyScenePipeline();
    DestroySceneTexturedPipeline();
    DestroySwapchain();
    if (renderPass_ != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device_, renderPass_, nullptr);
        renderPass_ = VK_NULL_HANDLE;
    }

    if (!CreateSwapchain() || !CreateImageViews() || !CreateDepthResources() ||
        !CreateRenderPass() || !CreateFramebuffers() || !CreateCommandBuffers() ||
        !CreateGraphicsPipeline() || !CreateScenePipeline() ||
        !CreateSceneTexturedPipeline()) {
        return false;
    }
    return true;
}

void VulkanRenderer::AddFillRect(float x, float y, float width, float height, uint32_t argb) {
    if (width <= 0.0f || height <= 0.0f) {
        return;
    }
    ClearRect rect{};
    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;
    rect.a = static_cast<float>((argb >> 24) & 0xFF) / 255.0f;
    rect.r = static_cast<float>((argb >> 16) & 0xFF) / 255.0f;
    rect.g = static_cast<float>((argb >> 8) & 0xFF) / 255.0f;
    rect.b = static_cast<float>(argb & 0xFF) / 255.0f;
    std::lock_guard<std::mutex> lock(clearRectsMutex_);
    if (clearRects_.size() < 32768) {
        clearRects_.push_back(rect);
    }
}

void VulkanRenderer::AddLine(float x0, float y0, float x1, float y1, float thickness, uint32_t argb) {
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const int steps = static_cast<int>(std::max(std::fabs(dx), std::fabs(dy)));
    const float size = std::max(1.0f, thickness);
    if (steps <= 0) {
        AddFillRect(x0, y0, size, size, argb);
        return;
    }
    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        AddFillRect(x0 + dx * t, y0 + dy * t, size, size, argb);
    }
}

void VulkanRenderer::AddOpenRect(float x, float y, float width, float height, float thickness, uint32_t argb) {
    AddLine(x, y, x + width, y, thickness, argb);
    AddLine(x + width, y, x + width, y + height, thickness, argb);
    AddLine(x + width, y + height, x, y + height, thickness, argb);
    AddLine(x, y + height, x, y, thickness, argb);
}

void VulkanRenderer::RecordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        return;
    }

    VkClearValue clearValues[2]{};
    clearValues[0].color = {{0.015f, 0.045f, 0.075f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo renderPassInfo{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    renderPassInfo.renderPass = renderPass_;
    renderPassInfo.framebuffer = framebuffers_[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = swapchainExtent_;
    renderPassInfo.clearValueCount = 2;
    renderPassInfo.pClearValues = clearValues;

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    std::vector<ClearRect> rects;
    {
        std::lock_guard<std::mutex> lock(clearRectsMutex_);
        rects.swap(clearRects_);
    }
    for (const ClearRect& rect : rects) {
        int x0 = static_cast<int>(std::floor(rect.x));
        int y0 = static_cast<int>(std::floor(rect.y));
        int x1 = static_cast<int>(std::ceil(rect.x + rect.width));
        int y1 = static_cast<int>(std::ceil(rect.y + rect.height));
        x0 = std::max(0, std::min(x0, static_cast<int>(swapchainExtent_.width)));
        y0 = std::max(0, std::min(y0, static_cast<int>(swapchainExtent_.height)));
        x1 = std::max(0, std::min(x1, static_cast<int>(swapchainExtent_.width)));
        y1 = std::max(0, std::min(y1, static_cast<int>(swapchainExtent_.height)));
        if (x1 <= x0 || y1 <= y0) {
            continue;
        }

        VkClearAttachment attachment{};
        attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        attachment.colorAttachment = 0;
        attachment.clearValue.color = {{rect.r, rect.g, rect.b, rect.a}};

        VkClearRect clearRect{};
        clearRect.rect.offset = {x0, y0};
        clearRect.rect.extent = {static_cast<uint32_t>(x1 - x0), static_cast<uint32_t>(y1 - y0)};
        clearRect.baseArrayLayer = 0;
        clearRect.layerCount = 1;
        vkCmdClearAttachments(commandBuffer, 1, &attachment, 1, &clearRect);
    }

    std::vector<SceneDraw> scenes;
    {
        std::lock_guard<std::mutex> lock(sceneMutex_);
        scenes.swap(sceneDraws_);
    }
    std::vector<SceneTexturedDraw> texturedScenes;
    {
        std::lock_guard<std::mutex> lock(sceneTexturedMutex_);
        texturedScenes.swap(sceneTexturedDraws_);
    }
    if (sceneDemoEnabled_) {
        AppendSceneDemo(scenes, texturedScenes);
    }
    if (!scenes.empty() && scenePipeline_ != VK_NULL_HANDLE) {
        size_t totalVertices = 0;
        for (const SceneDraw& scene : scenes) {
            totalVertices += scene.vertices.size();
        }
        if (EnsureSceneVertexBuffer(totalVertices * sizeof(SceneVertex))) {
            std::vector<uint32_t> firstVertices;
            firstVertices.reserve(scenes.size());
            uint32_t cursor = 0;
            for (const SceneDraw& scene : scenes) {
                UploadBuffer(commandBuffer, sceneVertexBuffer_,
                             static_cast<VkDeviceSize>(cursor) * sizeof(SceneVertex),
                             scene.vertices.data(), scene.vertices.size() * sizeof(SceneVertex));
                firstVertices.push_back(cursor);
                cursor += static_cast<uint32_t>(scene.vertices.size());
            }

            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, scenePipeline_);
            VkViewport viewport{};
            viewport.width = static_cast<float>(swapchainExtent_.width);
            viewport.height = static_cast<float>(swapchainExtent_.height);
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;
            vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            VkRect2D scissor{{0, 0}, swapchainExtent_};
            vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

            VkDeviceSize offset = 0;
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &sceneVertexBuffer_, &offset);
            for (size_t i = 0; i < scenes.size(); ++i) {
                vkCmdPushConstants(commandBuffer, scenePipelineLayout_, VK_SHADER_STAGE_VERTEX_BIT,
                                   0, sizeof(scenes[i].mvp), scenes[i].mvp);
                vkCmdDraw(commandBuffer, static_cast<uint32_t>(scenes[i].vertices.size()), 1,
                          firstVertices[i], 0);
            }
        }
    }

    if (!texturedScenes.empty() && sceneTexturedPipeline_ != VK_NULL_HANDLE) {
        size_t totalVertices = 0;
        for (const SceneTexturedDraw& scene : texturedScenes) {
            totalVertices += scene.vertices.size();
        }
        if (EnsureSceneVertexBuffer(totalVertices * sizeof(SceneTexturedVertex))) {
            std::vector<uint32_t> firstVertices;
            firstVertices.reserve(texturedScenes.size());
            uint32_t cursor = 0;
            for (const SceneTexturedDraw& scene : texturedScenes) {
                UploadBuffer(commandBuffer, sceneVertexBuffer_,
                             static_cast<VkDeviceSize>(cursor) * sizeof(SceneTexturedVertex),
                             scene.vertices.data(),
                             scene.vertices.size() * sizeof(SceneTexturedVertex));
                firstVertices.push_back(cursor);
                cursor += static_cast<uint32_t>(scene.vertices.size());
            }

            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                              sceneTexturedPipeline_);
            VkViewport viewport{};
            viewport.width = static_cast<float>(swapchainExtent_.width);
            viewport.height = static_cast<float>(swapchainExtent_.height);
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;
            vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            VkRect2D scissor{{0, 0}, swapchainExtent_};
            vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

            VkDeviceSize offset = 0;
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &sceneVertexBuffer_, &offset);
            for (size_t i = 0; i < texturedScenes.size(); ++i) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        sceneTexturedPipelineLayout_, 0, 1,
                                        &texturedScenes[i].descriptorSet, 0, nullptr);
                vkCmdPushConstants(commandBuffer, sceneTexturedPipelineLayout_,
                                   VK_SHADER_STAGE_VERTEX_BIT, 0,
                                   sizeof(texturedScenes[i].mvp), texturedScenes[i].mvp);
                vkCmdDraw(commandBuffer, static_cast<uint32_t>(texturedScenes[i].vertices.size()),
                          1, firstVertices[i], 0);
            }
        }
    }

    std::vector<TexturedDraw> draws;
    {
        std::lock_guard<std::mutex> lock(texturedMutex_);
        draws.swap(texturedDraws_);
    }
    if (!draws.empty() && pipeline_ != VK_NULL_HANDLE) {
        size_t totalVertices = 0;
        for (const TexturedDraw& draw : draws) {
            totalVertices += draw.vertices.size();
        }
        if (EnsureVertexBuffer(totalVertices * sizeof(DrawVertex))) {
            std::vector<uint32_t> firstVertices;
            firstVertices.reserve(draws.size());
            uint32_t cursor = 0;
            for (const TexturedDraw& draw : draws) {
                UploadBuffer(commandBuffer, vertexBuffer_,
                             static_cast<VkDeviceSize>(cursor) * sizeof(DrawVertex),
                             draw.vertices.data(), draw.vertices.size() * sizeof(DrawVertex));
                firstVertices.push_back(cursor);
                cursor += static_cast<uint32_t>(draw.vertices.size());
            }

            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
            VkViewport viewport{};
            viewport.width = static_cast<float>(swapchainExtent_.width);
            viewport.height = static_cast<float>(swapchainExtent_.height);
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;
            vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            VkRect2D scissor{{0, 0}, swapchainExtent_};
            vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

            VkDeviceSize offset = 0;
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer_, &offset);
            for (size_t i = 0; i < draws.size(); ++i) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                        pipelineLayout_, 0, 1, &draws[i].descriptorSet, 0, nullptr);
                vkCmdDraw(commandBuffer, static_cast<uint32_t>(draws[i].vertices.size()), 1,
                          firstVertices[i], 0);
            }
        }
    }

    vkCmdEndRenderPass(commandBuffer);
    vkEndCommandBuffer(commandBuffer);
}

void VulkanRenderer::RenderLoop() {
    while (running_) {
        vkWaitForFences(device_, 1, &inFlight_, VK_TRUE, UINT64_MAX);

        uint32_t imageIndex = 0;
        VkResult result = vkAcquireNextImageKHR(
            device_, swapchain_, UINT64_MAX, imageAvailable_, VK_NULL_HANDLE, &imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            RecreateSwapchain();
            continue;
        }
        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            LogError("vkAcquireNextImageKHR failed", result);
            break;
        }

        std::lock_guard<std::mutex> deviceLock(deviceMutex_);
        vkResetFences(device_, 1, &inFlight_);
        vkResetCommandBuffer(commandBuffers_[imageIndex], 0);
        RecordCommandBuffer(commandBuffers_[imageIndex], imageIndex);

        const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &imageAvailable_;
        submitInfo.pWaitDstStageMask = &waitStage;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffers_[imageIndex];
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &renderFinished_;

        if (vkQueueSubmit(graphicsQueue_, 1, &submitInfo, inFlight_) != VK_SUCCESS) {
            LogInfo("vkQueueSubmit failed");
            break;
        }

        VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &renderFinished_;
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &swapchain_;
        presentInfo.pImageIndices = &imageIndex;

        result = vkQueuePresentKHR(presentQueue_, &presentInfo);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized_) {
            framebufferResized_ = false;
            RecreateSwapchain();
        } else if (result != VK_SUCCESS) {
            LogError("vkQueuePresentKHR failed", result);
            break;
        }
        const uint64_t frame = framesPresented_.fetch_add(1, std::memory_order_relaxed) + 1;
        if (frame == 1) {
            LogInfo("first frame presented");
        }
    }

    if (device_ != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device_);
    }
}
