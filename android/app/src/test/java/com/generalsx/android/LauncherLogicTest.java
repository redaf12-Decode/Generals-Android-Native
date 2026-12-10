package com.generalsx.android;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

import java.io.File;
import java.nio.file.Files;

public final class LauncherLogicTest {
    @Test
    public void resolutionParsing() {
        assertArrayEquals(new int[] {1280, 720}, LaunchArguments.parseResolution("1280x720"));
        assertArrayEquals(new int[] {1920, 1080}, LaunchArguments.parseResolution("1920x1080"));
        assertNull(LaunchArguments.parseResolution("auto"));
        assertNull(LaunchArguments.parseResolution("bad"));
        assertNull(LaunchArguments.parseResolution(null));
    }

    @Test
    public void argumentsCarryPathsAndPresets() {
        String[] arguments = LaunchArguments.forEngine("/game", "/user", "1280x720", true);
        assertArrayEquals(new String[] {
                "-root", "/game",
                "-user", "/user",
                "-xres", "1280",
                "-yres", "720",
                "-quickstart"
        }, arguments);
    }

    @Test
    public void safUriIsNotAPath() {
        assertNull(GameFolderPath.resolve("content://tree/primary%3AGames",
                new File("/storage/emulated/0")));
    }

    @Test
    public void validatorFindsNestedZeroHour() throws Exception {
        File root = Files.createTempDirectory("gx-launcher").toFile();
        File game = new File(root, "Zero Hour");
        assertTrue(game.mkdirs());
        assertTrue(new File(game, "INIZH.big").createNewFile());

        GameFolderValidator.Verdict verdict = GameFolderValidator.validate(root);
        assertTrue(verdict.ok);
        assertEquals(game.getCanonicalFile(), verdict.root.getCanonicalFile());
        assertNotNull(verdict.message);

        assertTrue(new File(game, "Textures.big").createNewFile());
        assertTrue(new File(game, "Terrain.big").createNewFile());
        assertNull(GameFolderValidator.validate(root).message);
    }

    @Test
    public void validatorRejectsFolderWithoutZeroHour() throws Exception {
        File root = Files.createTempDirectory("gx-empty").toFile();
        assertFalse(GameFolderValidator.validate(root).ok);
    }
}
