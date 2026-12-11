package com.generalsx.android;

import android.os.Bundle;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;

import java.io.File;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * The game/probe screen. The launcher passes the selected game and user folders here; the paths
 * are forwarded to the native layer before the Vulkan probe runs.
 */
public final class MainActivity extends AppCompatActivity implements SurfaceHolder.Callback {
    public static final String EXTRA_GAME_PATH = "game_path";
    public static final String EXTRA_USER_PATH = "user_path";
    public static final String EXTRA_ARGUMENTS = "arguments";

    private SurfaceView surfaceView;
    private TextView reportView;
    private TextView pathView;
    private ExecutorService probeExecutor;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
        surfaceView = findViewById(R.id.vulkan_surface);
        reportView = findViewById(R.id.vulkan_report);
        pathView = findViewById(R.id.path_status);
        probeExecutor = Executors.newSingleThreadExecutor();
        surfaceView.getHolder().addCallback(this);

        String gamePath = getIntent().getStringExtra(EXTRA_GAME_PATH);
        String userPath = getIntent().getStringExtra(EXTRA_USER_PATH);
        String[] arguments = getIntent().getStringArrayExtra(EXTRA_ARGUMENTS);
        if (gamePath == null) {
            File folder = GameFolderStore.gamePath(this);
            gamePath = folder != null ? folder.getAbsolutePath() : null;
        }
        if (userPath == null) {
            File folder = GameFolderStore.userPath(this);
            userPath = folder != null ? folder.getAbsolutePath() : null;
        }
        NativePaths.setPaths(gamePath, userPath, arguments);
        pathView.setText(getString(R.string.path_status,
                gamePath != null ? gamePath : "?",
                userPath != null ? userPath : "?"));

        findViewById(R.id.vulkan_reprobe).setOnClickListener(
                view -> runProbe(surfaceView.getHolder().getSurface()));
        findViewById(R.id.start_vulkan).setOnClickListener(
                view -> startActivity(new android.content.Intent(this, GameActivity.class)));
        findViewById(R.id.start_engine).setOnClickListener(view -> {
            android.content.Intent intent = new android.content.Intent(this, GameActivity.class);
            intent.putExtra(GameActivity.EXTRA_GAME_PATH, getIntent().getStringExtra(EXTRA_GAME_PATH));
            intent.putExtra(GameActivity.EXTRA_USER_PATH, getIntent().getStringExtra(EXTRA_USER_PATH));
            intent.putExtra(GameActivity.EXTRA_ARGUMENTS,
                    getIntent().getStringArrayExtra(EXTRA_ARGUMENTS));
            intent.putExtra(GameActivity.EXTRA_RUN_ENGINE, true);
            startActivity(intent);
        });
        findViewById(R.id.back_to_launcher).setOnClickListener(view -> finish());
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
