#include <jni.h>
#include <android/log.h>
#include <unistd.h>

namespace {
constexpr const char* kTag = "GeneralsXEngine";
}

extern "C" JNIEXPORT jint JNICALL
Java_com_generalsx_android_GameRenderer_nativeRunEngine(JNIEnv* env, jclass, jstring gamePath) {
    if (gamePath != nullptr) {
        const char* path = env->GetStringUTFChars(gamePath, nullptr);
        if (path != nullptr) {
            if (chdir(path) != 0) {
                __android_log_print(ANDROID_LOG_WARN, kTag, "chdir(%s) failed", path);
            }
            env->ReleaseStringUTFChars(gamePath, path);
        }
    }

    // GameMain() pulls the device factory and the WW3D2 renderer, neither of
    // which is implemented for Android yet.  Keep the JNI surface stable until
    // the Vulkan device layer replaces this gate.
    __android_log_print(ANDROID_LOG_WARN, kTag,
                        "Android engine device layer is not implemented yet");
    return -1;
}
