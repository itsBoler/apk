package com.acodesdl3.runner;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

public class LauncherActivity extends Activity {
    private static final int REQ_PICK_FILE = 4041;
    private static final String PREFS_NAME = "acode_sdl3_prefs";
    private static final String KEY_LAST_LIB = "last_lib";
    private static final String KEY_LAST_DIR = "last_dir";
    private static final String KEY_LAST_NAME = "last_name";

    private TextView statusView;
    private TextView logView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        buildUi();
        if (!handleIncomingIntent(getIntent())) {
            refreshLogPreview();
        }
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        handleIncomingIntent(intent);
    }

    private void buildUi() {
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(Color.parseColor("#0F141C"));
        scroll.setFillViewport(true);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(20), dp(28), dp(20), dp(28));
        scroll.addView(root);

        TextView title = new TextView(this);
        title.setText(R.string.app_name);
        title.setTextColor(Color.parseColor("#F1F5F9"));
        title.setTextSize(TypedValue.COMPLEX_UNIT_SP, 24);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        root.addView(title);

        statusView = new TextView(this);
        statusView.setText("C++20 · SDL3 · SDL_GPU · Audio · Multitouch");
        statusView.setTextColor(Color.parseColor("#94A3B8"));
        statusView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        statusView.setPadding(0, dp(4), 0, dp(20));
        root.addView(statusView);

        addPrimaryButton(root, "Jalankan Project Terakhir", v -> runLastProject());
        addSecondaryButton(root, "Pilih File .sdl3pkg / libmain.so", v -> openFilePicker());
        addSecondaryButton(root, "Jalankan Demo Bawaan (SDL_GPU + Audio)", v -> launchBuiltInDemo());
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            addSecondaryButton(root, "Izin Akses /sdcard/AcodeSDL3", v -> requestAllFilesPermission());
        }
        addSecondaryButton(root, "Muat Ulang Log Terakhir", v -> refreshLogPreview());

        TextView logHeader = new TextView(this);
        logHeader.setText("Log Eksekusi Terakhir");
        logHeader.setTextColor(Color.parseColor("#CBD5E1"));
        logHeader.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        logHeader.setTypeface(Typeface.DEFAULT_BOLD);
        logHeader.setPadding(0, dp(24), 0, dp(8));
        root.addView(logHeader);

        logView = new TextView(this);
        logView.setBackgroundColor(Color.parseColor("#161D29"));
        logView.setTextColor(Color.parseColor("#94A3B8"));
        logView.setTypeface(Typeface.MONOSPACE);
        logView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        logView.setPadding(dp(12), dp(12), dp(12), dp(12));
        logView.setText("Belum ada log eksekusi.");
        root.addView(logView);

        setContentView(scroll);
    }

    private void addPrimaryButton(LinearLayout parent, String label, android.view.View.OnClickListener l) {
        Button btn = createButton(label, "#2563EB", "#FFFFFF");
        btn.setOnClickListener(l);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(10);
        parent.addView(btn, lp);
    }

    private void addSecondaryButton(LinearLayout parent, String label, android.view.View.OnClickListener l) {
        Button btn = createButton(label, "#1E293B", "#E2E8F0");
        btn.setOnClickListener(l);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = dp(10);
        parent.addView(btn, lp);
    }

    private Button createButton(String label, String bgHex, String textHex) {
        Button btn = new Button(this);
        btn.setText(label);
        btn.setAllCaps(false);
        btn.setTextColor(Color.parseColor(textHex));
        btn.setBackgroundColor(Color.parseColor(bgHex));
        btn.setGravity(Gravity.CENTER);
        btn.setPadding(dp(16), dp(12), dp(16), dp(12));
        return btn;
    }

    private int dp(int value) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, value, getResources().getDisplayMetrics()));
    }

    private boolean handleIncomingIntent(Intent intent) {
        if (intent == null) return false;

        String action = intent.getAction();
        boolean showOverlay = intent.getBooleanExtra("show_overlay", true);
        String projectName = intent.getStringExtra("project_name");
        if (projectName == null || projectName.isEmpty()) projectName = "AcodeProject";

        try {
            if (Intent.ACTION_VIEW.equals(action) && intent.getData() != null) {
                stageFromUri(intent.getData(), projectName, showOverlay);
                return true;
            }

            if ((getPackageName() + ".RUN").equals(action)) {
                String pkgPath = intent.getStringExtra("pkg_path");
                String libPath = intent.getStringExtra("lib_path");
                String entrySymbol = intent.getStringExtra("entry_symbol");
                if (entrySymbol == null || entrySymbol.isEmpty()) entrySymbol = "SDL_main";

                if (pkgPath != null && new File(pkgPath).isFile()) {
                    stageFromPackageFile(new File(pkgPath), projectName, entrySymbol, showOverlay);
                    return true;
                }
                if (libPath != null && new File(libPath).isFile()) {
                    stageFromSharedLibFile(new File(libPath), projectName, entrySymbol, showOverlay);
                    return true;
                }
                Toast.makeText(this, "File .sdl3pkg atau libmain.so tidak ditemukan.", Toast.LENGTH_LONG).show();
            }
        } catch (Exception e) {
            statusView.setText("Error: " + e.getMessage());
            Toast.makeText(this, "Gagal memuat: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
        return false;
    }

    private void stageFromUri(Uri uri, String name, boolean showOverlay) throws IOException {
        File runDir = prepareRunDir();
        File temp = new File(getCacheDir(), "incoming_bundle");
        try (InputStream in = getContentResolver().openInputStream(uri);
             FileOutputStream out = new FileOutputStream(temp)) {
            if (in == null) throw new IOException("Tidak dapat membuka URI");
            copyStream(in, out);
        }

        String uriStr = uri.toString().toLowerCase();
        if (uriStr.endsWith(".so")) {
            stageFromSharedLibFile(temp, name, "SDL_main", showOverlay);
        } else {
            extractZipSafely(temp, runDir);
            File soFile = new File(runDir, "libmain.so");
            if (!soFile.isFile()) throw new IOException("Arsip tidak berisi libmain.so");
            // Android 14+ DCL requirement: dynamically loaded code must be read-only
            soFile.setReadOnly();
            saveLastRun(soFile.getAbsolutePath(), runDir.getAbsolutePath(), name);
            startRunner(soFile.getAbsolutePath(), runDir.getAbsolutePath(), "SDL_main", name, showOverlay);
        }
    }

    private void stageFromPackageFile(File pkgFile, String name, String entrySymbol, boolean showOverlay)
            throws IOException {
        File runDir = prepareRunDir();
        extractZipSafely(pkgFile, runDir);
        File soFile = new File(runDir, "libmain.so");
        if (!soFile.isFile()) throw new IOException("Paket .sdl3pkg tidak berisi libmain.so");
        soFile.setReadOnly();
        saveLastRun(soFile.getAbsolutePath(), runDir.getAbsolutePath(), name);
        startRunner(soFile.getAbsolutePath(), runDir.getAbsolutePath(), entrySymbol, name, showOverlay);
    }

    private void stageFromSharedLibFile(File srcSo, String name, String entrySymbol, boolean showOverlay)
            throws IOException {
        File runDir = prepareRunDir();
        File dstSo = new File(runDir, "libmain.so");
        try (InputStream in = new FileInputStream(srcSo);
             FileOutputStream out = new FileOutputStream(dstSo)) {
            copyStream(in, out);
        }
        dstSo.setReadOnly();

        // Copy sibling assets/ directory if present next to libmain.so
        File srcAssets = new File(srcSo.getParentFile(), "assets");
        if (srcAssets.isDirectory()) {
            copyDirectory(srcAssets, new File(runDir, "assets"));
        }

        saveLastRun(dstSo.getAbsolutePath(), runDir.getAbsolutePath(), name);
        startRunner(dstSo.getAbsolutePath(), runDir.getAbsolutePath(), entrySymbol, name, showOverlay);
    }

    private void launchBuiltInDemo() {
        File demoSo = new File(getApplicationInfo().nativeLibraryDir, "libdemo_sample.so");
        if (!demoSo.isFile()) {
            Toast.makeText(this, "Demo bawaan tidak di-bundle pada build ini.", Toast.LENGTH_LONG).show();
            return;
        }
        File runDir = prepareRunDir();
        try {
            copyAssetDir("shaders", new File(runDir, "assets/shaders"));
        } catch (IOException ignored) {}
        startRunner(demoSo.getAbsolutePath(), runDir.getAbsolutePath(), "SDL_main", "SDL3 Demo", true);
    }

    private void runLastProject() {
        SharedPreferences prefs = getSharedPreferences(PREFS_NAME, MODE_PRIVATE);
        String lastLib = prefs.getString(KEY_LAST_LIB, "");
        String lastDir = prefs.getString(KEY_LAST_DIR, "");
        String lastName = prefs.getString(KEY_LAST_NAME, "LastProject");
        if (lastLib.isEmpty() || !new File(lastLib).isFile()) {
            Toast.makeText(this, "Belum ada project yang dijalankan.", Toast.LENGTH_SHORT).show();
            return;
        }
        startRunner(lastLib, lastDir, "SDL_main", lastName, true);
    }

    private void startRunner(String libPath, String projectDir, String entrySymbol, String name, boolean showOverlay) {
        killOldRunnerProcess();
        statusView.setText("Menjalankan: " + name);
        Intent runIntent = new Intent(this, RunnerActivity.class);
        runIntent.putExtra("lib_path", libPath);
        runIntent.putExtra("project_dir", projectDir);
        runIntent.putExtra("entry_symbol", entrySymbol);
        runIntent.putExtra("project_name", name);
        runIntent.putExtra("show_overlay", showOverlay);
        runIntent.putExtra("log_file", getLogFile().getAbsolutePath());
        startActivity(runIntent);
    }

    private void killOldRunnerProcess() {
        ActivityManager am = (ActivityManager) getSystemService(Context.ACTIVITY_SERVICE);
        if (am == null) return;
        String runnerProcess = getPackageName() + ":runner";
        List<ActivityManager.RunningAppProcessInfo> procs = am.getRunningAppProcesses();
        if (procs == null) return;
        for (ActivityManager.RunningAppProcessInfo info : procs) {
            if (runnerProcess.equals(info.processName)) {
                android.os.Process.killProcess(info.pid);
            }
        }
    }

    private File prepareRunDir() {
        File runsRoot = new File(getCodeCacheDir(), "runs");
        if (runsRoot.isDirectory()) {
            File[] children = runsRoot.listFiles();
            if (children != null) {
                for (File child : children) {
                    deleteRecursive(child);
                }
            }
        }
        File fresh = new File(runsRoot, "run_" + System.currentTimeMillis());
        //noinspection ResultOfMethodCallIgnored
        fresh.mkdirs();
        return fresh;
    }

    private File getLogFile() {
        File dir = new File(getFilesDir(), "logs");
        //noinspection ResultOfMethodCallIgnored
        dir.mkdirs();
        return new File(dir, "last_run.log");
    }

    private void refreshLogPreview() {
        File logFile = getLogFile();
        if (!logFile.isFile()) {
            logView.setText("Belum ada log eksekusi.");
            return;
        }
        try (FileInputStream in = new FileInputStream(logFile)) {
            byte[] data = new byte[(int) Math.min(logFile.length(), 16384)];
            int read = in.read(data);
            if (read > 0) {
                logView.setText(new String(data, 0, read, StandardCharsets.UTF_8));
            }
        } catch (IOException e) {
            logView.setText("Gagal membaca log: " + e.getMessage());
        }
    }

    private void openFilePicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        startActivityForResult(intent, REQ_PICK_FILE);
    }

    private void requestAllFilesPermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            if (Environment.isExternalStorageManager()) {
                Toast.makeText(this, "Izin penyimpanan sudah aktif.", Toast.LENGTH_SHORT).show();
                return;
            }
            Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            intent.setData(Uri.parse("package:" + getPackageName()));
            startActivity(intent);
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQ_PICK_FILE && resultCode == RESULT_OK && data != null && data.getData() != null) {
            try {
                stageFromUri(data.getData(), "PickedProject", true);
            } catch (IOException e) {
                Toast.makeText(this, "Gagal membuka file: " + e.getMessage(), Toast.LENGTH_LONG).show();
            }
        }
    }

    private void saveLastRun(String libPath, String dirPath, String name) {
        getSharedPreferences(PREFS_NAME, MODE_PRIVATE)
                .edit()
                .putString(KEY_LAST_LIB, libPath)
                .putString(KEY_LAST_DIR, dirPath)
                .putString(KEY_LAST_NAME, name)
                .apply();
    }

    private static void extractZipSafely(File zipFile, File destDir) throws IOException {
        String canonicalDest = destDir.getCanonicalPath() + File.separator;
        try (ZipInputStream zis = new ZipInputStream(new BufferedInputStream(new FileInputStream(zipFile)))) {
            ZipEntry entry;
            while ((entry = zis.getNextEntry()) != null) {
                File outFile = new File(destDir, entry.getName());
                if (!outFile.getCanonicalPath().startsWith(canonicalDest)) {
                    throw new IOException("Unsafe zip entry blocked: " + entry.getName());
                }
                if (entry.isDirectory()) {
                    //noinspection ResultOfMethodCallIgnored
                    outFile.mkdirs();
                } else {
                    File parent = outFile.getParentFile();
                    if (parent != null) parent.mkdirs();
                    try (FileOutputStream fos = new FileOutputStream(outFile)) {
                        copyStream(zis, fos);
                    }
                }
                zis.closeEntry();
            }
        }
    }

    private void copyAssetDir(String assetPath, File dstDir) throws IOException {
        String[] list = getAssets().list(assetPath);
        if (list == null || list.length == 0) return;
        //noinspection ResultOfMethodCallIgnored
        dstDir.mkdirs();
        for (String name : list) {
            String childAsset = assetPath + "/" + name;
            File outFile = new File(dstDir, name);
            try (InputStream in = getAssets().open(childAsset);
                 FileOutputStream out = new FileOutputStream(outFile)) {
                copyStream(in, out);
            }
        }
    }

    private static void copyDirectory(File src, File dst) throws IOException {
        if (!src.isDirectory()) return;
        //noinspection ResultOfMethodCallIgnored
        dst.mkdirs();
        File[] files = src.listFiles();
        if (files == null) return;
        for (File f : files) {
            File target = new File(dst, f.getName());
            if (f.isDirectory()) {
                copyDirectory(f, target);
            } else {
                try (InputStream in = new FileInputStream(f);
                     FileOutputStream out = new FileOutputStream(target)) {
                    copyStream(in, out);
                }
            }
        }
    }

    private static void copyStream(InputStream in, FileOutputStream out) throws IOException {
        byte[] buf = new byte[8192];
        int len;
        while ((len = in.read(buf)) > 0) {
            out.write(buf, 0, len);
        }
    }

    private static void deleteRecursive(File file) {
        if (file.isDirectory()) {
            File[] children = file.listFiles();
            if (children != null) {
                for (File child : children) deleteRecursive(child);
            }
        }
        //noinspection ResultOfMethodCallIgnored
        file.delete();
    }
}
