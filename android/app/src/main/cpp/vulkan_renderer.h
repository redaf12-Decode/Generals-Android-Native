#pragma once

#include <android/native_window.h>
#include <vulkan/vulkan.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

// Minimal Vulkan presentation path for the Android surface.  It owns the
// instance, device and swapchain and clears the screen every frame; the game
// renderer will later submit its own command buffers through the same device.
class VulkanRenderer {
public:
    VulkanRenderer() = default;
    ~VulkanRenderer();

    VulkanRenderer(const VulkanRenderer&) = delete;
    VulkanRenderer& operator=(const VulkanRenderer&) = delete;

    bool Initialize(ANativeWindow* window);
    void Shutdown();
    void Resize(int width, int height);

    int GetWidth() const { return static_cast<int>(swapchainExtent_.width); }
    int GetHeight() const { return static_cast<int>(swapchainExtent_.height); }

    void AddFillRect(float x, float y, float width, float height, uint32_t argb);
    void AddLine(float x0, float y0, float x1, float y1, float thickness, uint32_t argb);
    void AddOpenRect(float x, float y, float width, float height, float thickness, uint32_t argb);

private:
    bool CreateInstance();
    bool CreateSurface();
    bool PickPhysicalDevice();
    bool CreateDevice();
    bool CreateSwapchain();
    bool CreateImageViews();
    bool CreateRenderPass();
    bool CreateFramebuffers();
    bool CreateCommandPool();
    bool CreateCommandBuffers();
    bool CreateSyncObjects();

    void DestroySwapchain();
    bool RecreateSwapchain();
    void RecordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void RenderLoop();
    int FindQueueFamily(VkPhysicalDevice device) const;
    bool HasSwapchainExtension(VkPhysicalDevice device) const;

    ANativeWindow* window_ = nullptr;

    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    uint32_t queueFamilyIndex_ = 0;

    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkFormat swapchainFormat_ = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent_{};
    std::vector<VkImage> swapchainImages_;
    std::vector<VkImageView> swapchainImageViews_;
    std::vector<VkFramebuffer> framebuffers_;

    VkRenderPass renderPass_ = VK_NULL_HANDLE;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers_;

    VkSemaphore imageAvailable_ = VK_NULL_HANDLE;
    VkSemaphore renderFinished_ = VK_NULL_HANDLE;
    VkFence inFlight_ = VK_NULL_HANDLE;

    std::thread renderThread_;
    struct ClearRect {
        float x;
        float y;
        float width;
        float height;
        float r;
        float g;
        float b;
        float a;
    };

    std::vector<ClearRect> clearRects_;
    std::mutex clearRectsMutex_;

    std::atomic<bool> running_{false};
    std::atomic<bool> framebufferResized_{false};
};
