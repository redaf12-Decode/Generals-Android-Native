package com.generalsx.android;

import android.os.Bundle;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Bootstrap screen for the Android port.
 *
 * <p>It creates a real {@link SurfaceView}, hands its {@link Surface} to native code, and shows
 * what the Vulkan loader and driver report. This proves the whole chain the engine will need:
 * Java window -&gt; JNI -&gt; libvulkan.so -&gt; VkInstance -&gt; VkAndroidSurfaceKHR -&gt; VkDevice.
 */
public final class MainActivity extends AppCompatActivity implements SurfaceHolder.Callback {
    private SurfaceView surfaceView;
    private TextView reportView;
    private ExecutorService probeExecutor;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        surfaceView = findViewById(R.id.vulkan_surface);
        reportView = findViewById(R.id.vulkan_report);
        probeExecutor = Executors.newSingleThreadExecutor();
        surfaceView.getHolder().addCallback(this);
        findViewById(R.id.vulkan_reprobe).setOnClickListener(
                view -> runProbe(surfaceView.getHolder().getSurface()));
    }

    @Override
    public void surfaceCreated(@NonNull SurfaceHolder holder) {
        runProbe(holder.getSurface());
    }

    @Override
    public void surfaceChanged(@NonNull SurfaceHolder holder, int format, int width, int height) {
    }

    @Override
    public void surfaceDestroyed(@NonNull SurfaceHolder holder) {
    }

    private void runProbe(Surface surface) {
        reportView.setText(R.string.vulkan_probing);
        probeExecutor.execute(() -> {
            VulkanProbeReport report = VulkanProbe.probe(surface);
            runOnUiThread(() -> reportView.setText(report.toDisplayString()));
        });
    }

    @Override
    protected void onDestroy() {
        probeExecutor.shutdownNow();
        super.onDestroy();
    }
}
