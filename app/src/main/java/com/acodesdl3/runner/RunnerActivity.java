package com.acodesdl3.runner;

import android.content.Intent;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;

public class RunnerActivity extends SDLActivity {
    private static native void nativeSetTarget(
            String libPath,
            String projectDir,
            String entrySymbol,
            String logFilePath
    );

    @Override
    protected String[] getLibraries() {
        return new String[] {
            "SDL3",
            "runner_loader"
        };
    }

    @Override
    protected String getMainSharedObject() {
        return getContext().getApplicationInfo().nativeLibraryDir + "/librunner_loader.so";
    }

    @Override
    protected String getMainFunction() {
        return "SDL_main";
    }

    @Override
    public void loadLibraries() {
        super.loadLibraries();
        Intent intent = getIntent();
        String libPath = intent != null ? intent.getStringExtra("lib_path") : "";
        String projectDir = intent != null ? intent.getStringExtra("project_dir") : "";
        String entrySymbol = intent != null ? intent.getStringExtra("entry_symbol") : "SDL_main";
        String logFile = intent != null ? intent.getStringExtra("log_file") : "";
        nativeSetTarget(
                libPath != null ? libPath : "",
                projectDir != null ? projectDir : "",
                entrySymbol != null ? entrySymbol : "SDL_main",
                logFile != null ? logFile : ""
        );
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        super.onCreate(savedInstanceState);
        applyImmersiveMode();

        boolean showOverlay = getIntent() != null &&
                getIntent().getBooleanExtra("show_overlay", true);
        if (showOverlay && mLayout instanceof FrameLayout) {
            addExitChip((FrameLayout) mLayout);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            applyImmersiveMode();
        }
    }

    private void applyImmersiveMode() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            WindowInsetsController controller = getWindow().getInsetsController();
            if (controller != null) {
                controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                controller.setSystemBarsBehavior(
                        WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }

    private void addExitChip(FrameLayout root) {
        TextView closeBtn = new TextView(this);
        closeBtn.setText("Keluar");
        closeBtn.setTextColor(Color.parseColor("#E2E8F0"));
        closeBtn.setBackgroundColor(Color.parseColor("#990F172A"));
        closeBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        int padH = Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 12, getResources().getDisplayMetrics()));
        int padV = Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 6, getResources().getDisplayMetrics()));
        closeBtn.setPadding(padH, padV, padH, padV);
        closeBtn.setOnClickListener(v -> finishAndExitRunner());

        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT,
                FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.END
        );
        lp.topMargin = padH;
        lp.rightMargin = padH;
        root.addView(closeBtn, lp);
    }

    private void finishAndExitRunner() {
        finish();
        android.os.Process.killProcess(android.os.Process.myPid());
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        // Force clean unload of libmain.so so the next Acode build starts fresh
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}
