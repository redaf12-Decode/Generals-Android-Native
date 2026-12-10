#include <jni.h>

#include <android/log.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr const char* kLogTag = "GeneralsXVulkan";

std::string VersionString(uint32_t version) {
    std::ostringstream out;
    out << VK_VERSION_MAJOR(version) << '.' << VK_VERSION_MINOR(version) << '.'
        << VK_VERSION_PATCH(version);
    return out.str();
}

const char* ResultName(VkResult result) {
    switch (result) {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_NOT_READY: return "VK_NOT_READY";
        case VK_TIMEOUT: return "VK_TIMEOUT";
        case VK_INCOMPLETE: return "VK_INCOMPLETE";
        case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_MEMORY_MAP_FAILED: return "VK_ERROR_MEMORY_MAP_FAILED";
        case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
        case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
        case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
        case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
        case VK_ERROR_TOO_MANY_OBJECTS: return "VK_ERROR_TOO_MANY_OBJECTS";
        case VK_ERROR_FORMAT_NOT_SUPPORTED: return "VK_ERROR_FORMAT_NOT_SUPPORTED";
        case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
        case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
        case VK_SUBOPTIMAL_KHR: return "VK_SUBOPTIMAL_KHR";
        case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
        default: return "VK_ERROR_UNKNOWN";
    }
}

const char* DeviceTypeName(VkPhysicalDeviceType type) {
    switch (type) {
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "integrated-gpu";
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return "discrete-gpu";
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return "virtual-gpu";
        case VK_PHYSICAL_DEVICE_TYPE_CPU: return "cpu";
        case VK_PHYSICAL_DEVICE_TYPE_OTHER: return "other";
        default: return "unknown";
    }
}

std::string HexString(uint32_t value) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "0x%08x", value);
    return buffer;
}

class Report {
public:
    void Add(const std::string& key, const std::string& value) {
        lines_.push_back(key + "=" + value);
    }

    void Add(const std::string& key, uint32_t value) {
        Add(key, std::to_string(value));
    }

    void Add(const std::string& key, bool value) {
        Add(key, std::string(value ? "true" : "false"));
    }

    std::string ToString() const {
        std::string out;
        for (size_t i = 0; i < lines_.size(); ++i) {
            if (i != 0) {
                out.push_back('\n');
            }
            out += lines_[i];
        }
        return out;
    }

private:
    std::vector<std::string> lines_;
};

bool HasExtension(const std::vector<VkExtensionProperties>& properties, const char* name) {
    for (const VkExtensionProperties& property : properties) {
        if (std::string(property.extensionName) == name) {
            return true;
        }
    }
    return false;
}

std::vector<VkExtensionProperties> QueryInstanceExtensions(VkResult* result) {
    uint32_t count = 0;
    *result = vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    if (*result != VK_SUCCESS || count == 0) {
        return {};
    }
    std::vector<VkExtensionProperties> properties(count);
    *result = vkEnumerateInstanceExtensionProperties(nullptr, &count, properties.data());
    if (*result == VK_INCOMPLETE) {
        properties.resize(count);
    }
    return properties;
}

bool HasDeviceExtension(VkPhysicalDevice device, const char* name) {
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr) != VK_SUCCESS) {
        return false;
    }
    std::vector<VkExtensionProperties> properties(count);
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, properties.data())
            != VK_SUCCESS) {
        return false;
    }
    return HasExtension(properties, name);
}

jstring NewJavaString(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

jstring Finish(JNIEnv* env, const Report& report) {
    const std::string text = report.ToString();
    __android_log_print(ANDROID_LOG_INFO, kLogTag, "Vulkan probe:\n%s", text.c_str());
    return NewJavaString(env, text);
}

}  // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_generalsx_android_VulkanProbe_nativeProbe(JNIEnv* env, jclass, jobject javaSurface) {
    Report report;
    report.Add("probe", "1");

    uint32_t loaderVersion = VK_API_VERSION_1_0;
    auto enumerateInstanceVersion = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion"));
    if (enumerateInstanceVersion != nullptr) {
        const VkResult result = enumerateInstanceVersion(&loaderVersion);
        if (result != VK_SUCCESS) {
            report.Add("status", "loader-version-failed");
            report.Add("vkResult", ResultName(result));
            return Finish(env, report);
        }
    }
    report.Add("loaderApiVersion", VersionString(loaderVersion));

    VkResult result = VK_SUCCESS;
    const std::vector<VkExtensionProperties> instanceExtensions = QueryInstanceExtensions(&result);
    const bool hasSurface = HasExtension(instanceExtensions, VK_KHR_SURFACE_EXTENSION_NAME);
    const bool hasAndroidSurface =
            HasExtension(instanceExtensions, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);
    report.Add("instanceExtensionCount", static_cast<uint32_t>(instanceExtensions.size()));
    report.Add("hasSurfaceExtension", hasSurface);
    report.Add("hasAndroidSurfaceExtension", hasAndroidSurface);

    std::vector<const char*> enabledExtensions;
    if (hasSurface) {
        enabledExtensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
    }
    if (hasAndroidSurface) {
        enabledExtensions.push_back(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);
    }

    VkApplicationInfo applicationInfo{};
    applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    applicationInfo.pApplicationName = "GeneralsX";
    applicationInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    applicationInfo.pEngineName = "GeneralsX";
    applicationInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    applicationInfo.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &applicationInfo;
    instanceInfo.enabledExtensionCount = static_cast<uint32_t>(enabledExtensions.size());
    instanceInfo.ppEnabledExtensionNames = enabledExtensions.data();

    VkInstance instance = VK_NULL_HANDLE;
    result = vkCreateInstance(&instanceInfo, nullptr, &instance);
    if (result != VK_SUCCESS) {
        report.Add("status", "create-instance-failed");
        report.Add("vkResult", ResultName(result));
        return Finish(env, report);
    }

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    const bool surfaceRequested = javaSurface != nullptr;
    report.Add("surfaceRequested", surfaceRequested);
    if (surfaceRequested) {
        if (!hasSurface || !hasAndroidSurface) {
            report.Add("surface", "extension-unavailable");
        } else {
            auto createAndroidSurface = reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
                    vkGetInstanceProcAddr(instance, "vkCreateAndroidSurfaceKHR"));
            ANativeWindow* window = ANativeWindow_fromSurface(env, javaSurface);
            if (createAndroidSurface == nullptr) {
                report.Add("surface", "function-unavailable");
            } else if (window == nullptr) {
                report.Add("surface", "no-native-window");
            } else {
                VkAndroidSurfaceCreateInfoKHR surfaceInfo{};
                surfaceInfo.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
                surfaceInfo.window = window;
                result = createAndroidSurface(instance, &surfaceInfo, nullptr, &surface);
                report.Add("surface", result == VK_SUCCESS ? "created" : "create-failed");
                if (result != VK_SUCCESS) {
                    report.Add("surfaceVkResult", ResultName(result));
                }
            }
            if (window != nullptr) {
                ANativeWindow_release(window);
            }
        }
    }

    uint32_t deviceCount = 0;
    result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (result != VK_SUCCESS) {
        report.Add("status", "enumerate-failed");
        report.Add("vkResult", ResultName(result));
        if (surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
        }
        vkDestroyInstance(instance, nullptr);
        return Finish(env, report);
    }
    report.Add("deviceCount", deviceCount);
    if (deviceCount == 0) {
        report.Add("status", "no-device");
        if (surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
        }
        vkDestroyInstance(instance, nullptr);
        return Finish(env, report);
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    result = vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
    if (result != VK_SUCCESS) {
        report.Add("status", "enumerate-failed");
        report.Add("vkResult", ResultName(result));
        if (surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
        }
        vkDestroyInstance(instance, nullptr);
        return Finish(env, report);
    }

    report.Add("status", "ok");

    for (uint32_t i = 0; i < deviceCount; ++i) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(devices[i], &properties);
        const std::string prefix = "device." + std::to_string(i) + ".";
        report.Add(prefix + "name", std::string(properties.deviceName));
        report.Add(prefix + "type", DeviceTypeName(properties.deviceType));
        report.Add(prefix + "apiVersion", VersionString(properties.apiVersion));
        report.Add(prefix + "driverVersion", HexString(properties.driverVersion));
        report.Add(prefix + "vendorId", HexString(properties.vendorID));
        report.Add(prefix + "deviceId", HexString(properties.deviceID));

        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(
                devices[i], &queueFamilyCount, queueFamilies.data());

        bool graphics = false;
        bool compute = false;
        bool transfer = false;
        uint32_t graphicsFamily = UINT32_MAX;
        for (uint32_t q = 0; q < queueFamilyCount; ++q) {
            const VkQueueFlags flags = queueFamilies[q].queueFlags;
            if ((flags & VK_QUEUE_GRAPHICS_BIT) != 0) {
                graphics = true;
                if (graphicsFamily == UINT32_MAX) {
                    graphicsFamily = q;
                }
            }
            if ((flags & VK_QUEUE_COMPUTE_BIT) != 0) {
                compute = true;
            }
            if ((flags & VK_QUEUE_TRANSFER_BIT) != 0) {
                transfer = true;
            }
        }
        report.Add(prefix + "queueFamilyCount", queueFamilyCount);
        report.Add(prefix + "graphicsQueue", graphics);
        report.Add(prefix + "computeQueue", compute);
        report.Add(prefix + "transferQueue", transfer);

        const bool swapchain = HasDeviceExtension(devices[i], VK_KHR_SWAPCHAIN_EXTENSION_NAME);
        report.Add(prefix + "swapchain", swapchain);

        if (surface != VK_NULL_HANDLE && graphicsFamily != UINT32_MAX) {
            VkBool32 supported = VK_FALSE;
            result = vkGetPhysicalDeviceSurfaceSupportKHR(
                    devices[i], graphicsFamily, surface, &supported);
            report.Add(prefix + "surfaceSupported",
                    result == VK_SUCCESS && supported == VK_TRUE);

            VkSurfaceCapabilitiesKHR capabilities{};
            result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
                    devices[i], surface, &capabilities);
            if (result == VK_SUCCESS) {
                report.Add(prefix + "surfaceMinImageCount", capabilities.minImageCount);
                report.Add(prefix + "surfaceMaxImageCount", capabilities.maxImageCount);
                report.Add(prefix + "surfaceExtent",
                        std::to_string(capabilities.currentExtent.width) + "x" +
                        std::to_string(capabilities.currentExtent.height));
            }

            uint32_t formatCount = 0;
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                    devices[i], surface, &formatCount, nullptr);
            report.Add(prefix + "surfaceFormatCount", formatCount);

            uint32_t presentModeCount = 0;
            vkGetPhysicalDeviceSurfacePresentModesKHR(
                    devices[i], surface, &presentModeCount, nullptr);
            report.Add(prefix + "presentModeCount", presentModeCount);
        }

        if (graphicsFamily != UINT32_MAX) {
            float priority = 1.0f;
            VkDeviceQueueCreateInfo queueInfo{};
            queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueInfo.queueFamilyIndex = graphicsFamily;
            queueInfo.queueCount = 1;
            queueInfo.pQueuePriorities = &priority;

            std::vector<const char*> deviceExtensions;
            if (swapchain) {
                deviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
            }

            VkDeviceCreateInfo deviceInfo{};
            deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
            deviceInfo.queueCreateInfoCount = 1;
            deviceInfo.pQueueCreateInfos = &queueInfo;
            deviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
            deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();

            VkDevice device = VK_NULL_HANDLE;
            result = vkCreateDevice(devices[i], &deviceInfo, nullptr, &device);
            report.Add(prefix + "logicalDevice",
                    result == VK_SUCCESS ? "created" : "create-failed");
            if (result != VK_SUCCESS) {
                report.Add(prefix + "logicalDeviceVkResult", ResultName(result));
            }
            if (device != VK_NULL_HANDLE) {
                vkDestroyDevice(device, nullptr);
            }
        } else {
            report.Add(prefix + "logicalDevice", "skipped-no-graphics-queue");
        }
    }

    if (surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance, surface, nullptr);
    }
    vkDestroyInstance(instance, nullptr);
    return Finish(env, report);
}


namespace {

std::string JStringToString(JNIEnv* env, jstring value) {
    if (value == nullptr) {
        return {};
    }
    const char* chars = env->GetStringUTFChars(value, nullptr);
    std::string result = chars != nullptr ? chars : "";
    if (chars != nullptr) {
        env->ReleaseStringUTFChars(value, chars);
    }
    return result;
}

}  // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_generalsx_android_NativePaths_setPaths(JNIEnv* env, jclass, jstring gamePath,
                                                 jstring userPath, jobjectArray arguments) {
    const std::string game = JStringToString(env, gamePath);
    const std::string user = JStringToString(env, userPath);
    if (!game.empty()) {
        setenv("ZH_GAME_DIR", game.c_str(), 1);
    }
    if (!user.empty()) {
        setenv("ZH_USER_DATA_DIR", user.c_str(), 1);
        if (chdir(user.c_str()) == 0) {
            __android_log_print(ANDROID_LOG_INFO, kLogTag, "cwd=%s", user.c_str());
        } else {
            __android_log_print(ANDROID_LOG_ERROR, kLogTag, "chdir failed: %s", user.c_str());
        }
    }
    if (!game.empty()) {
        struct stat info {};
        if (stat(game.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) {
            __android_log_print(ANDROID_LOG_INFO, kLogTag, "game_dir=%s", game.c_str());
            const std::string archive = game + "/INIZH.big";
            struct stat archiveInfo {};
            if (stat(archive.c_str(), &archiveInfo) == 0 && S_ISREG(archiveInfo.st_mode)) {
                __android_log_print(ANDROID_LOG_INFO, kLogTag, "INIZH.big=%lld bytes",
                        static_cast<long long>(archiveInfo.st_size));
            } else {
                __android_log_print(ANDROID_LOG_ERROR, kLogTag, "INIZH.big missing at %s",
                        archive.c_str());
            }
        } else {
            __android_log_print(ANDROID_LOG_ERROR, kLogTag, "game_dir inaccessible: %s", game.c_str());
        }
    }
    __android_log_print(ANDROID_LOG_INFO, kLogTag, "user_data_dir=%s", user.c_str());
    if (arguments != nullptr) {
        const jsize count = env->GetArrayLength(arguments);
        for (jsize i = 0; i < count; ++i) {
            auto argument = static_cast<jstring>(env->GetObjectArrayElement(arguments, i));
            const std::string value = JStringToString(env, argument);
            __android_log_print(ANDROID_LOG_INFO, kLogTag, "arg[%d]=%s",
                    static_cast<int>(i), value.c_str());
            env->DeleteLocalRef(argument);
        }
    }
}
