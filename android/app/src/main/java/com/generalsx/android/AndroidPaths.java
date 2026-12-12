package com.generalsx.android;

import java.io.File;

/**
 * Android-native locations for game data. These are app-scoped external files, not the Windows
 * Documents layout, so the engine never sees a Windows-style path on Android.
 */
public final class AndroidPaths {
    public static final String USER_DATA_DIR = "Generals";

    private AndroidPaths() {
    }

    /** Mirrors Context.getExternalFilesDir(null) for callers that only have the storage root. */
    public static File externalFilesRoot(File externalRoot, String packageName) {
        if (externalRoot == null || packageName == null || packageName.isEmpty()) {
            return null;
        }
        return new File(new File(new File(new File(externalRoot, "Android"), "data"), packageName),
                "files");
    }

    public static File userDataRoot(File externalRoot, String packageName) {
        File files = externalFilesRoot(externalRoot, packageName);
        return files != null ? new File(files, USER_DATA_DIR) : null;
    }
}
