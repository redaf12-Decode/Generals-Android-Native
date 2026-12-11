package com.generalsx.android;

import android.os.Bundle;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;

/** Hosts the native Vulkan surface and forwards its lifecycle to JNI. */
public final class GameActivity extends AppCompatActivity implements SurfaceHolder.Callback {
    public static final String EXTRA_RUN_ENGINE = "run_engine";
    public static final String EXTRA_GAME_PATH = "game_path";
    public static final String EXTRA_USER_PATH = "user_path";
    public static final String EXTRA_ARGUMENTS = "arguments";

    private SurfaceView surfaceView;
    private boolean rendererStarted;
    private boolean runEngine;
    private String gamePath;
    private String userPath;
    private String[] arguments;
    private Thread engineThread;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);

        runEngine = getIntent().getBooleanExtra(EXTRA_RUN_ENGINE, false);
        gamePath = getIntent().getStringExtra(EXTRA_GAME_PATH);
        userPath = getIntent().getStringExtra(EXTRA_USER_PATH);
        arguments = getIntent().getStringArrayExtra(EXTRA_ARGUMENTS);

        surfaceView = new SurfaceView(this);
        surfaceView.setFocusable(true);
        surfaceView.setFocusableInTouchMode(true);
        surfaceView.getHolder().addCallback(this);
        surfaceView.setOnTouchListener((view, event) -> {
            final int action;
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    action = 0;
                    break;
                case MotionEvent.ACTION_MOVE:
                    action = 1;
                    break;
                case MotionEvent.ACTION_UP:
                    action = 2;
                    break;
                case MotionEvent.ACTION_CANCEL:
                    action = 3;
                    break;
                default:
                    return true;
            }
            final int index = event.getActionIndex();
            GameRenderer.nativeTouch(action, event.getX(index), event.getY(index),
                    event.getPointerId(index), event.getEventTime());
            return true;
        });

        FrameLayout root = new FrameLayout(this);
        root.addView(surfaceView, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        setContentView(root);
    }

    @Override
    public void surfaceCreated(@NonNull SurfaceHolder holder) {
        rendererStarted = GameRenderer.nativeStart(holder.getSurface());
        if (!rendererStarted) {
            Toast.makeText(this, R.string.vulkan_start_failed, Toast.LENGTH_LONG).show();
            finish();
            return;
        }
        if (runEngine && engineThread == null) {
            GameRenderer.nativeSetPaths(gamePath, userPath);
            GameRenderer.nativeSetArguments(arguments);
            engineThread = new Thread(() -> {
                if (GameRenderer.nativeRunEngine(gamePath) != 0) {
                    runOnUiThread(() -> Toast.makeText(this,
                            R.string.engine_start_failed, Toast.LENGTH_LONG).show());
                }
            }, "GeneralsEngine");
            engineThread.start();
        } else if (!runEngine) {
            GameRenderer.nativeSceneDemo(true);
        }
    }

    @Override
    public void surfaceChanged(@NonNull SurfaceHolder holder, int format, int width, int height) {
        if (rendererStarted) {
            GameRenderer.nativeResize(width, height);
        }
    }

    @Override
    public void surfaceDestroyed(@NonNull SurfaceHolder holder) {
        stopRenderer();
    }

    @Override
    protected void onPause() {
        stopRenderer();
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        stopRenderer();
        super.onDestroy();
    }

    private void stopRenderer() {
        if (rendererStarted) {
            GameRenderer.nativeSceneDemo(false);
            GameRenderer.nativeStop();
            rendererStarted = false;
        }
    }
}
