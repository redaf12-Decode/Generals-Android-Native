package com.generalsx.android;

import java.util.Collections;
import java.util.Map;

/** One physical device's fields from a {@link VulkanProbeReport}. */
public final class VulkanDeviceInfo {
    private final int index;
    private final Map<String, String> values;

    VulkanDeviceInfo(int index, Map<String, String> values) {
        this.index = index;
        this.values = Collections.unmodifiableMap(values);
    }

    public int index() {
        return index;
    }

    public String name() {
        return value("name", "unknown");
    }

    public String type() {
        return value("type", "unknown");
    }

    public String apiVersion() {
        return value("apiVersion", "unknown");
    }

    public String driverVersion() {
        return value("driverVersion", "unknown");
    }

    public int queueFamilyCount() {
        return intValue("queueFamilyCount", 0);
    }

    public boolean graphicsQueue() {
        return boolValue("graphicsQueue");
    }

    public boolean computeQueue() {
        return boolValue("computeQueue");
    }

    public boolean transferQueue() {
        return boolValue("transferQueue");
    }

    public boolean swapchain() {
        return boolValue("swapchain");
    }

    public boolean surfaceSupported() {
        return boolValue("surfaceSupported");
    }

    public String surfaceFormatCount() {
        return value("surfaceFormatCount", "0");
    }

    public String presentModeCount() {
        return value("presentModeCount", "0");
    }

    public String logicalDevice() {
        return value("logicalDevice", "unknown");
    }

    public String value(String key, String fallback) {
        String found = values.get(key);
        return found == null ? fallback : found;
    }

    public Map<String, String> values() {
        return values;
    }

    private boolean boolValue(String key) {
        return "true".equalsIgnoreCase(value(key, "false"));
    }

    private int intValue(String key, int fallback) {
        try {
            return Integer.parseInt(value(key, ""));
        } catch (NumberFormatException ignored) {
            return fallback;
        }
    }

    @Override
    public String toString() {
        return "[" + index + "] " + name() + " (" + type() + ", Vulkan " + apiVersion() + ")";
    }
}
