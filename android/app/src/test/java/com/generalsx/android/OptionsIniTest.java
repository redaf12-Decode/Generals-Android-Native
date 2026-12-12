package com.generalsx.android;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.LinkedHashMap;

public final class OptionsIniTest {
    @Test
    public void userDataLivesInAndroidAppFiles() {
        File root = AndroidPaths.userDataRoot(new File("/storage/emulated/0"),
                "com.generalsx.android");
        assertEquals(new File("/storage/emulated/0/Android/data/com.generalsx.android/files/Generals"),
                root);
    }

    @Test
    public void parsesFlatFileAndIgnoresLegacySections() throws Exception {
        File file = Files.createTempFile("gx-options", ".ini").toFile();
        Files.write(file.toPath(), (
                "; comment\n"
                        + "[Options]\n"
                        + "Resolution = 1280x720\n"
                        + "\n"
                        + "StaticGameLOD = High\n").getBytes(StandardCharsets.ISO_8859_1));

        LinkedHashMap<String, String> values = OptionsIni.read(file);
        assertEquals(2, values.size());
        assertEquals("1280x720", values.get("Resolution"));
        assertEquals("High", values.get("StaticGameLOD"));
    }

    @Test
    public void mergeAddsMissingKeysAndKeepsPlayerValues() throws Exception {
        File file = Files.createTempFile("gx-options", ".ini").toFile();
        Files.write(file.toPath(), (
                "[Options]\n"
                        + "Resolution = 1920x1080\n").getBytes(StandardCharsets.ISO_8859_1));

        LinkedHashMap<String, String> defaults = new LinkedHashMap<>();
        defaults.put("Resolution", "1280x720");
        defaults.put("StaticGameLOD", "High");
        defaults.put("TextureReduction", "0");

        assertTrue(OptionsIni.merge(file, defaults));

        LinkedHashMap<String, String> values = OptionsIni.read(file);
        assertEquals("1920x1080", values.get("Resolution"));
        assertEquals("High", values.get("StaticGameLOD"));
        assertEquals("0", values.get("TextureReduction"));
        assertFalse(new String(Files.readAllBytes(file.toPath()), StandardCharsets.ISO_8859_1)
                .contains("[Options]"));
    }

    @Test
    public void writeRoundTrips() throws Exception {
        File file = Files.createTempFile("gx-options", ".ini").toFile();
        LinkedHashMap<String, String> values = new LinkedHashMap<>();
        values.put("Resolution", "800x600");
        values.put("HeatEffects", "yes");

        assertTrue(OptionsIni.write(file, values));
        assertEquals(values, OptionsIni.read(file));
    }
}
