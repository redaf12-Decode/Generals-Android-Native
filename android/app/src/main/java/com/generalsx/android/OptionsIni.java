package com.generalsx.android;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Reads and writes the game's Options.ini. The engine uses a flat {@code key = value} file; the
 * section headers written by the old launcher are ignored and removed on the next merge.
 */
public final class OptionsIni {
    private OptionsIni() {
    }

    public static LinkedHashMap<String, String> read(File file) {
        if (file == null || !file.isFile()) {
            return new LinkedHashMap<>();
        }
        try (InputStream input = new FileInputStream(file)) {
            return read(input);
        } catch (IOException e) {
            return new LinkedHashMap<>();
        }
    }

    public static LinkedHashMap<String, String> read(InputStream input) {
        LinkedHashMap<String, String> values = new LinkedHashMap<>();
        if (input == null) {
            return values;
        }
        try (BufferedReader reader = new BufferedReader(
                new InputStreamReader(input, StandardCharsets.ISO_8859_1))) {
            String line;
            boolean first = true;
            while ((line = reader.readLine()) != null) {
                if (first) {
                    line = stripBom(line);
                    first = false;
                }
                line = line.trim();
                if (line.isEmpty() || line.startsWith(";") || line.startsWith("#")
                        || line.startsWith("[")) {
                    continue;
                }
                int equals = line.indexOf('=');
                if (equals <= 0) {
                    continue;
                }
                String key = line.substring(0, equals).trim();
                String value = line.substring(equals + 1).trim();
                if (!key.isEmpty() && !value.isEmpty()) {
                    values.put(key, value);
                }
            }
        } catch (IOException ignored) {
        }
        return values;
    }

    public static boolean write(File file, Map<String, String> values) {
        if (file == null || values == null) {
            return false;
        }
        File parent = file.getParentFile();
        if (parent != null && !parent.isDirectory() && !parent.mkdirs()) {
            return false;
        }
        try (PrintWriter writer = new PrintWriter(new OutputStreamWriter(
                new FileOutputStream(file), StandardCharsets.ISO_8859_1))) {
            for (Map.Entry<String, String> entry : values.entrySet()) {
                writer.print(entry.getKey());
                writer.print(" = ");
                writer.println(entry.getValue());
            }
            writer.flush();
            return !writer.checkError();
        } catch (IOException e) {
            return false;
        }
    }

    /** Adds missing keys and drops legacy section headers. Existing values are never replaced. */
    public static boolean merge(File file, Map<String, String> defaults) {
        if (file == null || defaults == null) {
            return false;
        }
        LinkedHashMap<String, String> values = read(file);
        boolean changed = !file.isFile() || hasLegacySection(file);
        for (Map.Entry<String, String> entry : defaults.entrySet()) {
            if (!values.containsKey(entry.getKey())) {
                values.put(entry.getKey(), entry.getValue());
                changed = true;
            }
        }
        return !changed || write(file, values);
    }

    private static boolean hasLegacySection(File file) {
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                new FileInputStream(file), StandardCharsets.ISO_8859_1))) {
            String line;
            while ((line = reader.readLine()) != null) {
                if (line.trim().startsWith("[")) {
                    return true;
                }
            }
        } catch (IOException ignored) {
        }
        return false;
    }

    private static String stripBom(String line) {
        return !line.isEmpty() && line.charAt(0) == '\uFEFF' ? line.substring(1) : line;
    }
}
