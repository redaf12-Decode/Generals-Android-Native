package com.generalsx.android;

import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

/**
 * Parsed {@code key=value} report produced by the native Vulkan probe.
 *
 * <p>Top-level keys describe the probe itself ({@code status}, {@code loaderApiVersion},
 * {@code surface}, ...). Per-device keys are written as {@code device.<index>.<field>}.
 */
public final class VulkanProbeReport {
    private final Map<String, String> values;
    private final List<VulkanDeviceInfo> devices;

    private VulkanProbeReport(Map<String, String> values, List<VulkanDeviceInfo> devices) {
        this.values = Collections.unmodifiableMap(values);
        this.devices = Collections.unmodifiableList(devices);
    }

    public static VulkanProbeReport parse(String raw) {
        Map<String, String> values = new LinkedHashMap<>();
        TreeMap<Integer, Map<String, String>> deviceValues = new TreeMap<>();
        if (raw != null) {
            for (String line : raw.split("\n")) {
                String trimmed = line.trim();
                int equals = trimmed.indexOf('=');
                if (equals <= 0) {
                    continue;
                }
                String key = trimmed.substring(0, equals).trim();
                String value = trimmed.substring(equals + 1).trim();
                if (key.startsWith("device.")) {
                    int dot = key.indexOf('.', "device.".length());
                    if (dot < 0) {
                        continue;
                    }
                    Integer index = parseInt(key.substring("device.".length(), dot));
                    if (index == null) {
                        continue;
                    }
                    String field = key.substring(dot + 1);
                    deviceValues.computeIfAbsent(index, unused -> new LinkedHashMap<>())
                            .put(field, value);
                } else {
                    values.put(key, value);
                }
            }
        }

        int declared = parseCount(values.get("deviceCount"));
        int highest = deviceValues.isEmpty() ? -1 : deviceValues.lastKey();
        int deviceCount = Math.max(declared, highest + 1);
        List<VulkanDeviceInfo> devices = new ArrayList<>(deviceCount);
        for (int i = 0; i < deviceCount; i++) {
            Map<String, String> fields = deviceValues.get(i);
            devices.add(new VulkanDeviceInfo(i, fields == null ? Collections.emptyMap() : fields));
        }
        return new VulkanProbeReport(values, devices);
    }

    public static VulkanProbeReport error(String status, String detail) {
        StringBuilder raw = new StringBuilder();
        raw.append("status=").append(status == null ? "unknown" : status).append('\n');
        if (detail != null) {
            raw.append("detail=").append(detail.replace('\n', ' ').replace('\r', ' ')).append('\n');
        }
        return parse(raw.toString());
    }

    public String status() {
        return value("status", "unknown");
    }

    public boolean ok() {
        return "ok".equals(status());
    }

    public String detail() {
        return value("detail", "");
    }

    public String loaderApiVersion() {
        return value("loaderApiVersion", "unknown");
    }

    public String surfaceState() {
        return value("surface", "not-requested");
    }

    public int deviceCount() {
        return devices.size();
    }

    public List<VulkanDeviceInfo> devices() {
        return devices;
    }

    public String value(String key, String fallback) {
        String found = values.get(key);
        return found == null ? fallback : found;
    }

    public Map<String, String> values() {
        return values;
    }

    public String toDisplayString() {
        StringBuilder out = new StringBuilder();
        out.append("status: ").append(status()).append('\n');
        out.append("loader: ").append(loaderApiVersion()).append('\n');
        out.append("surface: ").append(surfaceState()).append('\n');
        out.append("devices: ").append(deviceCount()).append('\n');
        String detail = detail();
        if (!detail.isEmpty()) {
            out.append("detail: ").append(detail).append('\n');
        }
        for (VulkanDeviceInfo device : devices) {
            out.append('\n').append('[').append(device.index()).append("] ")
                    .append(device.name()).append('\n');
            out.append("  type: ").append(device.type()).append('\n');
            out.append("  api: ").append(device.apiVersion())
                    .append("  driver: ").append(device.driverVersion()).append('\n');
            out.append("  queues: ").append(device.queueFamilyCount())
                    .append(" (graphics=").append(device.graphicsQueue())
                    .append(" compute=").append(device.computeQueue())
                    .append(" transfer=").append(device.transferQueue()).append(")\n");
            out.append("  swapchain: ").append(device.swapchain())
                    .append("  surface: ").append(device.surfaceSupported())
                    .append("  formats: ").append(device.surfaceFormatCount())
                    .append("  present modes: ").append(device.presentModeCount()).append('\n');
            out.append("  logical device: ").append(device.logicalDevice()).append('\n');
        }
        return out.toString();
    }

    private static Integer parseInt(String value) {
        try {
            return Integer.valueOf(value);
        } catch (NumberFormatException ignored) {
            return null;
        }
    }

    private static int parseCount(String value) {
        Integer parsed = value == null ? null : parseInt(value);
        return parsed == null ? 0 : Math.max(parsed, 0);
    }
}
