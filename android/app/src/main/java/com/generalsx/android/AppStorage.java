package com.generalsx.android;

import android.content.Context;
import android.util.Log;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.util.LinkedHashMap;

/** The user-data root the engine writes to: Options.ini, Save/, Replays/, ArchivedReplays/ and Logs/. */
public final class AppStorage {
    private static final String TAG = "GeneralsX";
    private static final String BUNDLED_OPTIONS_ASSET = "DefaultOptions.ini";

    public static final String USER_DATA_DIR = AndroidPaths.USER_DATA_DIR;
    public static final String[] USER_DATA_SUBDIRECTORIES = {
            "Save", "Replays", "ArchivedReplays", "Logs"
    };

    private AppStorage() {
    }

    /** App-scoped external storage: /storage/emulated/0/Android/data/<package>/files/Generals. */
    public static File defaultUserDataRoot(Context context) {
        if (context == null) {
            return null;
        }
        File root = context.getExternalFilesDir(null);
        if (root == null) {
            root = context.getFilesDir();
        }
        return root != null ? new File(root, USER_DATA_DIR) : null;
    }

    public static boolean ensureUserData(File root) {
        if (root == null) {
            return false;
        }
        if (!root.isDirectory() && !root.mkdirs()) {
            return false;
        }
        for (String name : USER_DATA_SUBDIRECTORIES) {
            File directory = new File(root, name);
            if (!directory.isDirectory() && !directory.mkdirs()) {
                return false;
            }
        }
        return true;
    }

    /**
     * Merges the bundled Android defaults, the installation's DefaultOptions.ini and the launcher
     * presets into a first-run Options.ini. Existing player values are left untouched.
     */
    public static boolean seedOptions(Context context, File root, File gameRoot, String resolution,
                                      boolean audio) {
        if (root == null || !ensureUserData(root)) {
            return false;
        }

        LinkedHashMap<String, String> defaults = readBundledOptions(context);
        if (gameRoot != null) {
            defaults.putAll(OptionsIni.read(new File(gameRoot, "DefaultOptions.ini")));
        }

        if (resolution != null && !resolution.isEmpty()) {
            defaults.put("Resolution", resolution);
        }
        defaults.putIfAbsent("ResolutionFontAdjustment", "70");

        if (audio) {
            defaults.putIfAbsent("SFXVolume", "80");
            defaults.putIfAbsent("MusicVolume", "70");
            defaults.putIfAbsent("VoiceVolume", "80");
        } else {
            defaults.put("SFXVolume", "0");
            defaults.put("MusicVolume", "0");
            defaults.put("VoiceVolume", "0");
        }

        boolean written = OptionsIni.merge(new File(root, "Options.ini"), defaults);
        if (!written) {
            Log.w(TAG, "Could not merge Options.ini under " + root);
        }
        return written;
    }

    private static LinkedHashMap<String, String> readBundledOptions(Context context) {
        if (context == null) {
            return new LinkedHashMap<>();
        }
        try (InputStream input = context.getAssets().open(BUNDLED_OPTIONS_ASSET)) {
            return OptionsIni.read(input);
        } catch (IOException e) {
            Log.w(TAG, "Bundled " + BUNDLED_OPTIONS_ASSET + " is missing", e);
            return new LinkedHashMap<>();
        }
    }
}
