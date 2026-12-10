#include <jni.h>
#include <android/native_window_jni.h>

#include <memory>
#include <mutex>

#include "vulkan_renderer.h"

namespace {

std::mutex gRendererMutex;
std::unique_ptr<VulkanRenderer> gRenderer;

}  // namespace

extern "C" JNIEXPORT jboolean JNICALL
Java_com_generalsx_android_GameRenderer_nativeStart(JNIEnv* env, jclass, jobject surface) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        return JNI_TRUE;
    }
    if (surface == nullptr) {
        return JNI_FALSE;
    }

    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (window == nullptr) {
        return JNI_FALSE;
    }

    auto renderer = std::make_unique<VulkanRenderer>();
    if (!renderer->Initialize(window)) {
        // Initialize() releases the window on failure.
        return JNI_FALSE;
    }
    gRenderer = std::move(renderer);
    return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeStop(JNIEnv*, jclass) {
    std::unique_ptr<VulkanRenderer> renderer;
    {
        std::lock_guard<std::mutex> lock(gRendererMutex);
        renderer = std::move(gRenderer);
    }
    if (renderer) {
        renderer->Shutdown();
    }
}

extern "C" bool AndroidVulkanDisplayIsReady() {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    return gRenderer != nullptr;
}

extern "C" void AndroidVulkanDisplayGetSize(int* width, int* height) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer && gRenderer->GetWidth() > 0 && gRenderer->GetHeight() > 0) {
        *width = gRenderer->GetWidth();
        *height = gRenderer->GetHeight();
    } else {
        *width = 1280;
        *height = 720;
    }
}

extern "C" void AndroidVulkanDisplayFrame() {
    // The VulkanRenderer presentation thread owns the swapchain; the engine
    // frame hook is the place where scene command buffers will be submitted.
}

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeResize(JNIEnv*, jclass, jint width, jint height) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->Resize(static_cast<int>(width), static_cast<int>(height));
    }
}
