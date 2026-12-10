package com.generalsx.android;

import android.view.Surface;

/** JNI bridge to the native Vulkan presentation path. */
public final class GameRenderer {
    static {
        System.loadLibrary("generalsx_game");
    }

    private GameRenderer() {
    }

    public static native boolean nativeStart(Surface surface);

    public static native void nativeStop();

    public static native void nativeResize(int width, int height);

    public static native int nativeRunEngine(String gamePath);
}
