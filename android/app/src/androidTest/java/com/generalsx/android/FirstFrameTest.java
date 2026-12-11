package com.generalsx.android;

import static org.junit.Assert.assertTrue;

import android.os.SystemClock;

import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;

import org.junit.Test;
import org.junit.runner.RunWith;

/**
 * Proves the native presentation path reaches its first presented frame.
 *
 * <p>The activity creates the surface, the renderer starts on its own thread and presents the
 * demo scene.  The test only waits for the counter the renderer bumps after vkQueuePresentKHR,
 * so it fails when initialization, the swapchain or the first submit regresses.
 */
@RunWith(AndroidJUnit4.class)
public final class FirstFrameTest {
    private static final long TIMEOUT_MS = 90_000;

    @Test
    public void rendererPresentsFirstFrame() {
        try (ActivityScenario<GameActivity> scenario = ActivityScenario.launch(GameActivity.class)) {
            final long deadline = SystemClock.elapsedRealtime() + TIMEOUT_MS;
            long frames = 0;
            while (SystemClock.elapsedRealtime() < deadline) {
                frames = GameRenderer.nativeFramesPresented();
                if (frames > 0) {
                    break;
                }
                SystemClock.sleep(100);
            }
            assertTrue("renderer did not present a frame (frames=" + frames + ")", frames > 0);
        }
    }
}
