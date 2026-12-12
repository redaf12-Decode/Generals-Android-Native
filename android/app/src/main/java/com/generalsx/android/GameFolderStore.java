package com.generalsx.android;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Environment;

import java.io.File;

/** Remembers the game and user folders plus the launcher's preset settings. */
@SuppressWarnings("deprecation")
public final class GameFolderStore {
    private static final String PREFERENCES = "launcher";
    private static final String KEY_GAME_PATH = "game_path";
    private static final String KEY_USER_PATH = "user_path";
    private static final String KEY_RESOLUTION = "resolution";
    private static final String KEY_AUDIO = "audio";
    private static final String KEY_SKIP_INTRO = "skip_intro";
    private static final String KEY_LANGUAGE = "language";

    private GameFolderStore() {
    }

    private static SharedPreferences preferences(Context context) {
        return context.getSharedPreferences(PREFERENCES, Context.MODE_PRIVATE);
    }

    public static void rememberGame(Context context, File selected) {
        if (selected == null) {
            return;
        }
        GameFolderValidator.Verdict verdict = GameFolderValidator.validate(selected);
        File root = verdict.root != null ? verdict.root : GameFolderPath.canonical(selected);
        if (root != null) {
            preferences(context).edit().putString(KEY_GAME_PATH, root.getAbsolutePath()).commit();
        }
    }

    public static File gamePath(Context context) {
        String raw = preferences(context).getString(KEY_GAME_PATH, null);
        return GameFolderPath.resolve(raw, Environment.getExternalStorageDirectory());
    }

    public static void rememberUser(Context context, File selected) {
        File folder = GameFolderPath.canonical(selected);
        if (folder != null) {
            preferences(context).edit().putString(KEY_USER_PATH, folder.getAbsolutePath()).commit();
        }
    }

    public static File userPath(Context context) {
        String raw = preferences(context).getString(KEY_USER_PATH, null);
        File root = Environment.getExternalStorageDirectory();
        File selected = GameFolderPath.resolve(raw, root);
        return selected != null ? selected : AppStorage.defaultUserDataRoot(context);
    }

    public static String resolution(Context context) {
        return preferences(context).getString(KEY_RESOLUTION, "auto");
    }

    public static boolean audio(Context context) {
        return preferences(context).getBoolean(KEY_AUDIO, true);
    }

    public static boolean skipIntro(Context context) {
        return preferences(context).getBoolean(KEY_SKIP_INTRO, true);
    }

    public static String language(Context context) {
        return preferences(context).getString(KEY_LANGUAGE, "English");
    }

    public static void savePresets(Context context, String resolution, boolean audio,
                                   boolean skipIntro, String language) {
        preferences(context).edit()
                .putString(KEY_RESOLUTION, resolution)
                .putBoolean(KEY_AUDIO, audio)
                .putBoolean(KEY_SKIP_INTRO, skipIntro)
                .putString(KEY_LANGUAGE, language)
                .commit();
    }

    public static boolean isReady(Context context) {
        return StorageAccess.hasAccess(context)
                && GameFolderValidator.validate(gamePath(context)).ok;
    }
}
