#include <jni.h>
#include <android/log.h>
#include <unistd.h>

#include <cstdlib>
#include <string>
#include <vector>

namespace {
constexpr const char* kTag = "GeneralsXEngine";

std::vector<std::string> g_argumentStorage;
std::vector<char*> g_argumentPointers;
}  // namespace

// Win32Compat.h defines these as inline globals; CommandLine reads them on every platform.
extern int __argc;
extern char** __argv;

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeSetPaths(JNIEnv* env, jclass, jstring gamePath,
                                                       jstring userPath) {
    if (gamePath != nullptr) {
        const char* value = env->GetStringUTFChars(gamePath, nullptr);
        if (value != nullptr) {
            setenv("ZH_GAME_DIR", value, 1);
            __android_log_print(ANDROID_LOG_INFO, kTag, "ZH_GAME_DIR=%s", value);
            env->ReleaseStringUTFChars(gamePath, value);
        }
    }
    if (userPath != nullptr) {
        const char* value = env->GetStringUTFChars(userPath, nullptr);
        if (value != nullptr) {
            setenv("ZH_USER_DATA_DIR", value, 1);
            __android_log_print(ANDROID_LOG_INFO, kTag, "ZH_USER_DATA_DIR=%s", value);
            env->ReleaseStringUTFChars(userPath, value);
        }
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_GameRenderer_nativeSetArguments(JNIEnv* env, jclass, jobjectArray arguments) {
    g_argumentStorage.clear();
    g_argumentPointers.clear();
    g_argumentStorage.emplace_back("generalsx");
    if (arguments != nullptr) {
        const jsize count = env->GetArrayLength(arguments);
        for (jsize i = 0; i < count; ++i) {
            auto value = static_cast<jstring>(env->GetObjectArrayElement(arguments, i));
            const char* chars = value != nullptr ? env->GetStringUTFChars(value, nullptr) : nullptr;
            g_argumentStorage.emplace_back(chars != nullptr ? chars : "");
            if (chars != nullptr) {
                env->ReleaseStringUTFChars(value, chars);
            }
            if (value != nullptr) {
                env->DeleteLocalRef(value);
            }
        }
    }
    g_argumentPointers.reserve(g_argumentStorage.size());
    for (std::string& value : g_argumentStorage) {
        g_argumentPointers.push_back(value.data());
    }
    __argc = static_cast<int>(g_argumentPointers.size());
    __argv = g_argumentPointers.data();
    __android_log_print(ANDROID_LOG_INFO, kTag, "command line: %d argument(s)", __argc - 1);
}

#ifdef GENERALS_LINK_ENGINE
extern int GameMain();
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
    // A retail install keeps GameData.ini inside INIZH.big; loose Data/INI is the dev layout.
    if (access("INIZH.big", R_OK) != 0 && access("Data/INI/Default/GameData.ini", R_OK) != 0) {
        __android_log_print(ANDROID_LOG_WARN, kTag,
                            "No INIZH.big or Data/INI/Default/GameData.ini; engine is linked but not started");
        return -1;
    }

    __android_log_print(ANDROID_LOG_INFO, kTag, "GameMain starting");
    return GameMain();
#endif
}
