package com.generalsx.android;

/** Passes the selected folders to the native layer before the engine starts. */
public final class NativePaths {
    static {
        System.loadLibrary("generalsx_vulkan");
    }

    private NativePaths() {
    }

    public static native void setPaths(String gamePath, String userPath, String[] arguments);
}
