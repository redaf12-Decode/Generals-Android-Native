#include <jni.h>
#include <android/native_window_jni.h>

#include <memory>
#include <mutex>
#include <vector>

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

extern "C" void AndroidVulkanDrawFillRect(int x, int y, int width, int height, unsigned int argb) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->AddFillRect(static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(width), static_cast<float>(height), argb);
    }
}

extern "C" void AndroidVulkanDrawLine(int x0, int y0, int x1, int y1, float thickness, unsigned int argb) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->AddLine(static_cast<float>(x0), static_cast<float>(y0),
                           static_cast<float>(x1), static_cast<float>(y1), thickness, argb);
    }
}

extern "C" void AndroidVulkanDrawOpenRect(int x, int y, int width, int height, float thickness, unsigned int argb) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->AddOpenRect(static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(width), static_cast<float>(height), thickness, argb);
    }
}

extern "C" void AndroidVulkanDrawImage(const char* key, const unsigned char* rgba, int texWidth, int texHeight,
                                       float u0, float v0, float u1, float v1,
                                       int x, int y, int width, int height, unsigned int argb) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->AddTexturedQuad(key, rgba, texWidth, texHeight, u0, v0, u1, v1,
                                   x, y, width, height, argb);
    }
}

extern "C" uint64_t AndroidVulkanFramesPresented() {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    return gRenderer ? gRenderer->FramesPresented() : 0;
}

extern "C" void AndroidVulkanDisplayFrame() {
    // The engine Display::draw path calls this for every engine frame.
    // The VulkanRenderer presents on its own thread; waiting for device
    // idle makes the draws queued by this engine frame land in a
    // presented frame before the engine continues.
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->PresentFrame();
    }
}

extern "C" void AndroidVulkanAddSceneMesh(const float* mvp, const float* vertices, int vertexCount) {
    if (mvp == nullptr || vertices == nullptr || vertexCount <= 0) {
        return;
    }
    std::vector<VulkanRenderer::SceneVertex> converted(static_cast<size_t>(vertexCount));
    for (int i = 0; i < vertexCount; ++i) {
        const float* source = vertices + i * 7;
        converted[i] = {source[0], source[1], source[2], source[3],
                        source[4], source[5], source[6]};
    }
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->AddSceneMesh(mvp, converted.data(), converted.size());
    }
}

extern "C" void AndroidVulkanSceneTest() {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->AddSceneTestTriangle();
    }
}

extern "C" void AndroidVulkanSetSceneDemo(int enabled) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->SetSceneDemo(enabled != 0);
    }
}

#ifdef GENERALS_LINK_ENGINE
extern "C" void AndroidInputPushTouch(int action, float x, float y, int pointerId, uint32_t time);
#else
extern "C" void AndroidInputPushTouch(int, float, float, int, uint32_t) {}
#endif

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeSceneTest(JNIEnv*, jclass) {
    AndroidVulkanSceneTest();
}

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeSceneDemo(JNIEnv*, jclass, jboolean enabled) {
    AndroidVulkanSetSceneDemo(enabled == JNI_TRUE ? 1 : 0);
}

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y,
                                                    jint pointerId, jlong time) {
    AndroidInputPushTouch(static_cast<int>(action), static_cast<float>(x), static_cast<float>(y),
                          static_cast<int>(pointerId), static_cast<uint32_t>(time));
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_generalsx_android_GameRenderer_nativeFramesPresented(JNIEnv*, jclass) {
    return static_cast<jlong>(AndroidVulkanFramesPresented());
}

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeResize(JNIEnv*, jclass, jint width, jint height) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (gRenderer) {
        gRenderer->Resize(static_cast<int>(width), static_cast<int>(height));
    }
}
