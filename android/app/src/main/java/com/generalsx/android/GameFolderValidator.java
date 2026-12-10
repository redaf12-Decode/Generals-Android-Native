package com.generalsx.android;

import java.io.File;

/** Checks that a selected folder is a Zero Hour installation and finds its real root. */
public final class GameFolderValidator {
    public static final String ZERO_HOUR_ARCHIVE = "INIZH.big";
    public static final String BASE_GAME_ARCHIVE = "Textures.big";
    public static final String BASE_GAME_TERRAIN = "Terrain.big";

    public static final class Verdict {
        public final boolean ok;
        public final String message;
        public final File root;

        Verdict(boolean ok, String message, File root) {
            this.ok = ok;
            this.message = message;
            this.root = root;
        }
    }

    private GameFolderValidator() {
    }

    public static Verdict validate(File selected) {
        if (selected == null || !selected.isDirectory()) {
            return new Verdict(false,
                    "The selected path is not a readable folder.", null);
        }
        File root = findZeroHourRoot(selected);
        if (root == null) {
            return new Verdict(false,
                    "INIZH.big was not found in this folder or its immediate subfolders.", null);
        }
        boolean base = containsIgnoreCase(root, BASE_GAME_ARCHIVE)
                && containsIgnoreCase(root, BASE_GAME_TERRAIN);
        String warning = base ? null
                : "Textures.big and Terrain.big were not found beside Zero Hour; some base-game assets may be missing.";
        return new Verdict(true, warning, root);
    }

    public static File findZeroHourRoot(File folder) {
        if (folder == null || !folder.isDirectory()) {
            return null;
        }
        if (containsIgnoreCase(folder, ZERO_HOUR_ARCHIVE)) {
            return folder;
        }
        File[] children = folder.listFiles();
        if (children != null) {
            for (File child : children) {
                if (child.isDirectory() && containsIgnoreCase(child, ZERO_HOUR_ARCHIVE)) {
                    return child;
                }
            }
        }
        return null;
    }

    private static boolean containsIgnoreCase(File directory, String name) {
        File[] files = directory.listFiles();
        if (files == null) {
            return false;
        }
        for (File file : files) {
            if (file.getName().equalsIgnoreCase(name)) {
                return true;
            }
        }
        return false;
    }
}
