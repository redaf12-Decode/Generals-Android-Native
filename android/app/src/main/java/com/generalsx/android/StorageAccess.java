package com.generalsx.android;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;
import android.util.Log;

/**
 * The one place that answers whether the app may read the player's game folder and write the
 * user-data directory, and the one place that asks for it.
 *
 * <p>The engine is a POSIX program: it opens archives and maps with ordinary filesystem calls, so
 * the game folder must be a real path. A Storage Access Framework {@code content://} tree cannot
 * be that path. The launcher therefore browses real folders and the app holds "All files access";
 * nothing is copied into the app's private storage.
 */
public final class StorageAccess {
    public static final int REQUEST_LEGACY_STORAGE = 4101;
    private static final String TAG = "GeneralsX";

    private StorageAccess() {
    }

    public static boolean hasAccess(Context context) {
        if (context == null) {
            return false;
        }
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                return Environment.isExternalStorageManager();
            }
            return context.checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE)
                    == PackageManager.PERMISSION_GRANTED;
        } catch (RuntimeException e) {
            Log.w(TAG, "could not read the storage grant", e);
            return false;
        }
    }

    public static void request(Activity activity) {
        if (activity == null) {
            return;
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
                intent.setData(Uri.parse("package:" + activity.getPackageName()));
                activity.startActivity(intent);
                return;
            } catch (RuntimeException e) {
                Log.w(TAG, "the per-app All files access screen is unavailable", e);
            }
            try {
                activity.startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                return;
            } catch (RuntimeException e) {
                Log.e(TAG, "no All files access screen on this device", e);
            }
        }
        activity.requestPermissions(new String[] {
                Manifest.permission.READ_EXTERNAL_STORAGE,
                Manifest.permission.WRITE_EXTERNAL_STORAGE
        }, REQUEST_LEGACY_STORAGE);
    }

    public static String describe(Context context) {
        return hasAccess(context) ? "granted" : "not granted";
    }
}
