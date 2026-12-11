package com.generalsx.android;

import android.view.Surface;

/** JNI bridge to the native Vulkan presentation path. */
public final class GameRenderer {
    static {
        System.loadLibrary("generalsx");
    }

    private GameRenderer() {
    }

    public static native boolean nativeStart(Surface surface);

    public static native void nativeStop();

    public static native void nativeResize(int width, int height);

    public static native void nativeTouch(int action, float x, float y, int pointerId, long time);

    public static native void nativeSceneTest();

    public static native void nativeSceneDemo(boolean enabled);

    public static native void nativeSetPaths(String gamePath, String userPath);

    public static native void nativeSetArguments(String[] arguments);

    public static native int nativeRunEngine(String gamePath);

    /** Frames actually handed to the presentation engine; 0 means no frame yet. */
    public static native long nativeFramesPresented();
}
