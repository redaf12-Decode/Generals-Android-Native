#pragma once

#include <android/native_window.h>
#include <vulkan/vulkan.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

// Minimal Vulkan presentation path for the Android surface.  It owns the
// instance, device and swapchain, presents solid 2D primitives, and will grow
// into the game renderer.
class VulkanRenderer {
public:
    VulkanRenderer() = default;
    ~VulkanRenderer();

    VulkanRenderer(const VulkanRenderer&) = delete;
    VulkanRenderer& operator=(const VulkanRenderer&) = delete;

    bool Initialize(ANativeWindow* window);
    void Shutdown();
    void Resize(int width, int height);
    // Blocks until the render loop has submitted and presented every queued
    // draw (device idle).  Used by the engine Display frame hook so that
    // engine draws land in a presented frame.
    void PresentFrame();

    int GetWidth() const { return static_cast<int>(swapchainExtent_.width); }
    int GetHeight() const { return static_cast<int>(swapchainExtent_.height); }
    uint64_t FramesPresented() const { return framesPresented_.load(std::memory_order_relaxed); }

    void AddFillRect(float x, float y, float width, float height, uint32_t argb);
    void AddLine(float x0, float y0, float x1, float y1, float thickness, uint32_t argb);
    void AddOpenRect(float x, float y, float width, float height, float thickness, uint32_t argb);
    void AddTexturedQuad(const char* key, const uint8_t* rgba, int texWidth, int texHeight,
                         float u0, float v0, float u1, float v1,
                         int x, int y, int width, int height, uint32_t argb);

    struct SceneVertex {
        float x;
        float y;
        float z;
        float r;
        float g;
        float b;
        float a;
    };
    struct SceneTexturedVertex {
        float x;
        float y;
        float z;
        float u;
        float v;
        float r;
        float g;
        float b;
        float a;
    };
    void AddSceneMesh(const float mvp[16], const SceneVertex* vertices, size_t vertexCount);
    void AddSceneTexturedMesh(const float mvp[16], const SceneTexturedVertex* vertices,
                              size_t vertexCount, const char* textureKey,
                              const uint8_t* rgba, int texWidth, int texHeight);
    void AddSceneTestTriangle();
    void SetSceneCamera(const float eye[3], const float target[3], const float up[3],
                        float fovRadians, float nearZ, float farZ);
    void SetSceneDemo(bool enabled);

private:
    struct SceneDraw;
    struct SceneTexturedDraw;
    void AppendSceneDemo(std::vector<SceneDraw>& scenes,
                         std::vector<SceneTexturedDraw>& texturedScenes);
    struct DrawVertex {
        float x;
        float y;
        float u;
        float v;
        float r;
        float g;
        float b;
        float a;
    };

    struct TexturedDraw {
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        std::vector<DrawVertex> vertices;
    };

    struct SceneDraw {
        float mvp[16] = {};
        std::vector<SceneVertex> vertices;
    };

    struct SceneTexturedDraw {
        float mvp[16] = {};
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        std::vector<SceneTexturedVertex> vertices;
    };

    struct TextureEntry {
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    };

    bool CreateInstance();
    bool CreateSurface();
    bool PickPhysicalDevice();
    bool CreateDevice();
    bool CreateSwapchain();
    bool CreateImageViews();
    bool CreateDepthResources();
    void DestroyDepthResources();
    bool CreateRenderPass();
    bool CreateFramebuffers();
    bool CreateCommandPool();
    bool CreateCommandBuffers();
    bool CreateSyncObjects();

    bool CreateDescriptorSetLayout();
    bool CreateDescriptorPool();
    bool CreateGraphicsPipeline();
    void DestroyGraphicsPipeline();
    bool CreateScenePipeline();
    void DestroyScenePipeline();
    bool CreateSceneTexturedPipeline();
    void DestroySceneTexturedPipeline();
    VkDescriptorSet EnsureTexture(const std::string& key, const uint8_t* rgba,
                                  int width, int height);
    bool CreateDemoTerrainTexture();
    bool CreateVertexBuffer(size_t size);
    void DestroyVertexBuffer();
    bool EnsureVertexBuffer(size_t size);
    void UploadBuffer(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset,
                      const void* data, size_t size);
    void DestroySceneVertexBuffer();
    bool EnsureSceneVertexBuffer(size_t size);
    bool CreateTexture(const std::string& key, const uint8_t* rgba, int width, int height);
    uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;
    VkCommandBuffer BeginSingleTimeCommands();
    void EndSingleTimeCommands(VkCommandBuffer commandBuffer);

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
    std::atomic<uint64_t> framesPresented_{0};
    std::vector<VkImage> swapchainImages_;
    std::vector<VkImageView> swapchainImageViews_;
    std::vector<VkFramebuffer> framebuffers_;

    VkRenderPass renderPass_ = VK_NULL_HANDLE;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers_;

    VkDescriptorSetLayout descriptorSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool_ = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline pipeline_ = VK_NULL_HANDLE;

    VkFormat depthFormat_ = VK_FORMAT_UNDEFINED;
    VkImage depthImage_ = VK_NULL_HANDLE;
    VkDeviceMemory depthImageMemory_ = VK_NULL_HANDLE;
    VkImageView depthImageView_ = VK_NULL_HANDLE;

    VkPipelineLayout scenePipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline scenePipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout sceneTexturedPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline sceneTexturedPipeline_ = VK_NULL_HANDLE;

    VkBuffer vertexBuffer_ = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory_ = VK_NULL_HANDLE;
    void* vertexBufferMapped_ = nullptr;
    size_t vertexBufferCapacity_ = 0;

    VkBuffer sceneVertexBuffer_ = VK_NULL_HANDLE;
    VkDeviceMemory sceneVertexBufferMemory_ = VK_NULL_HANDLE;
    void* sceneVertexBufferMapped_ = nullptr;
    size_t sceneVertexBufferCapacity_ = 0;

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
    std::vector<TexturedDraw> texturedDraws_;
    std::mutex texturedMutex_;
    std::vector<SceneDraw> sceneDraws_;
    std::mutex sceneMutex_;
    std::vector<SceneTexturedDraw> sceneTexturedDraws_;
    std::mutex sceneTexturedMutex_;

    struct SceneCamera {
        float eye[3] = {0.0f, 8.0f, 18.0f};
        float target[3] = {0.0f, 0.0f, 0.0f};
        float up[3] = {0.0f, 1.0f, 0.0f};
        float fovRadians = 1.0471976f;
        float nearZ = 0.1f;
        float farZ = 100.0f;
    };
    SceneCamera sceneCamera_;
    std::mutex sceneCameraMutex_;
    std::atomic<bool> sceneDemoEnabled_{false};
    std::unordered_map<std::string, TextureEntry> textures_;
    std::mutex deviceMutex_;

    std::atomic<bool> running_{false};
    std::atomic<bool> framebufferResized_{false};
};
