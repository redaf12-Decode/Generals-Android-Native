package com.generalsx.android;

import java.io.File;
import java.io.IOException;
import java.util.Locale;

/** Turns a selected or persisted folder reference into the real path the engine will use. */
public final class GameFolderPath {
    private GameFolderPath() {
    }

    public static boolean isSafUri(String raw) {
        return raw != null && raw.trim().toLowerCase(Locale.ROOT).startsWith("content://");
    }

    public static File canonical(File folder) {
        if (folder == null) {
            return null;
        }
        try {
            return folder.getCanonicalFile();
        } catch (IOException e) {
            return folder.getAbsoluteFile();
        }
    }

    public static File resolve(String raw, File externalRoot) {
        if (raw == null) {
            return null;
        }
        String text = raw.trim();
        if (text.isEmpty() || isSafUri(text)) {
            return null;
        }
        return repairDuplicateStorage(canonical(new File(text)), canonical(externalRoot));
    }

    public static File repairDuplicateStorage(File folder, File externalRoot) {
        if (folder == null || externalRoot == null) {
            return folder;
        }
        String duplicated = externalRoot.getAbsolutePath() + File.separator + "storage" + File.separator;
        String path = folder.getAbsolutePath();
        if (path.startsWith(duplicated)) {
            File candidate = canonical(new File(externalRoot, path.substring(duplicated.length())));
            if (candidate.isDirectory()) {
                return candidate;
            }
        }
        return folder;
    }
}
