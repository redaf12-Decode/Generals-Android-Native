#include <jni.h>
#include <android/log.h>
#include <unistd.h>

namespace {
constexpr const char* kTag = "GeneralsXEngine";
}

#ifdef GENERALS_LINK_ENGINE
extern int GameMain();
class GameEngine;
extern GameEngine* CreateGameEngine();
#endif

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

#ifndef GENERALS_LINK_ENGINE
    __android_log_print(ANDROID_LOG_WARN, kTag,
                        "Engine not linked; rebuild with -PgeneralsLinkEngine=ON");
    return -1;
#else
    if (access("Data/INI/Default/GameData.ini", R_OK) != 0) {
        __android_log_print(ANDROID_LOG_WARN, kTag,
                            "Game assets not found at Data/INI/Default/GameData.ini; engine is linked but not started");
        return -1;
    }

    if (CreateGameEngine() == nullptr) {
        __android_log_print(ANDROID_LOG_WARN, kTag,
                            "Android CreateGameEngine is not implemented yet");
        return -1;
    }

    __android_log_print(ANDROID_LOG_INFO, kTag, "GameMain starting");
    return GameMain();
#endif
}
