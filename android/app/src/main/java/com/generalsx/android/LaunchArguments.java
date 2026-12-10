package com.generalsx.android;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** The engine arguments built from the launcher's selections. */
public final class LaunchArguments {
    public static final String ROOT_OPTION = "-root";
    public static final String USER_OPTION = "-user";
    public static final String XRES_OPTION = "-xres";
    public static final String YRES_OPTION = "-yres";
    public static final String QUICKSTART_OPTION = "-quickstart";

    private LaunchArguments() {
    }

    public static String[] forEngine(String gamePath, String userPath, String resolution,
                                     boolean skipIntro) {
        List<String> arguments = new ArrayList<>();
        if (gamePath != null && !gamePath.isEmpty()) {
            arguments.add(ROOT_OPTION);
            arguments.add(gamePath);
        }
        if (userPath != null && !userPath.isEmpty()) {
            arguments.add(USER_OPTION);
            arguments.add(userPath);
        }
        int[] size = parseResolution(resolution);
        arguments.add(XRES_OPTION);
        arguments.add(size == null ? "auto" : Integer.toString(size[0]));
        arguments.add(YRES_OPTION);
        arguments.add(size == null ? "auto" : Integer.toString(size[1]));
        if (skipIntro) {
            arguments.add(QUICKSTART_OPTION);
        }
        return arguments.toArray(new String[0]);
    }

    public static int[] parseResolution(String value) {
        if (value == null || value.isEmpty() || "auto".equalsIgnoreCase(value)) {
            return null;
        }
        String[] parts = value.toLowerCase(Locale.ROOT).split("x");
        if (parts.length != 2) {
            return null;
        }
        try {
            int width = Integer.parseInt(parts[0].trim());
            int height = Integer.parseInt(parts[1].trim());
            return width > 0 && height > 0 ? new int[] {width, height} : null;
        } catch (NumberFormatException e) {
            return null;
        }
    }
}
