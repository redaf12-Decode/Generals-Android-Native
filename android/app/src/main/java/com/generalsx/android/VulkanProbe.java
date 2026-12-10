package com.generalsx.android;

import android.util.Log;
import android.view.Surface;

/** Thin JNI bridge to {@code libgeneralsx_vulkan.so}. */
public final class VulkanProbe {
    private static final String TAG = "GeneralsXVulkan";
    private static final String LIBRARY = "generalsx_vulkan";

    private static Boolean loaded;
    private static String loadFailure;

    private VulkanProbe() {
    }

    /** Runs the native probe. Never throws; every failure becomes a report with a status. */
    public static VulkanProbeReport probe(Surface surface) {
        if (!ensureLoaded()) {
            return VulkanProbeReport.error("library-unavailable", loadFailure);
        }
        try {
            String raw = nativeProbe(surface);
            return VulkanProbeReport.parse(raw == null ? "" : raw);
        } catch (Throwable t) {
            Log.e(TAG, "native Vulkan probe threw", t);
            return VulkanProbeReport.error("probe-exception", describe(t));
        }
    }

    private static synchronized boolean ensureLoaded() {
        if (loaded != null) {
            return loaded;
        }
        try {
            System.loadLibrary(LIBRARY);
            loaded = Boolean.TRUE;
            loadFailure = null;
        } catch (Throwable t) {
            Log.e(TAG, "lib" + LIBRARY + ".so could not be loaded", t);
            loaded = Boolean.FALSE;
            loadFailure = describe(t);
        }
        return loaded;
    }

    private static String describe(Throwable t) {
        String message = t.getMessage();
        return message == null || message.trim().isEmpty()
                ? t.getClass().getSimpleName()
                : t.getClass().getSimpleName() + ": " + message;
    }

    private static native String nativeProbe(Surface surface);
}
