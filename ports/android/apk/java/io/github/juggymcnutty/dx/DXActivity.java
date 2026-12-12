package io.github.juggymcnutty.dx;

import android.content.Intent;
import android.content.pm.PackageInfo;
import android.os.Bundle;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import org.libsdl.app.SDLActivity;

/**
 * SDL3's activity, with what the engine finds on the desktop made here
 * before it starts:
 * - its words, the intent's extra "args", a string array (`adb shell am
 *   start --esa args a,b`); none from the home screen;
 * - HOME, XDG_CONFIG_HOME and XDG_DATA_HOME the app's files folder, where
 *   the engine keeps its own (config/DXEngine) and looks for DXEngine.pk3
 *   (share/dxengine);
 * - DXEngine.pk3 copied there from the APK's assets at the first start and
 *   at each new install of the app;
 * - Settings.json, where the engine has none, from the APK's
 *   engine-settings.json.default: the device's defaults, not the engine's own;
 * - the screen kept on while it runs.
 * libSDL3.so and libmain.so are loaded as SDL loads them, libc++_shared.so
 * beside them by the dynamic linker.
 */
public class DXActivity extends SDLActivity {
    private static final String TAG = "DXActivity";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        try {
            prepareFiles();
        } catch (Exception e) {
            Log.e(TAG, "the engine's files not made ready", e);
        }
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    private void prepareFiles() throws Exception {
        File home = getFilesDir();
        File config = new File(home, "config");
        File data = new File(home, "share");
        File pk3Dir = new File(data, "dxengine");
        if (!config.isDirectory() && !config.mkdirs())
            throw new Exception("no folder " + config);
        if (!pk3Dir.isDirectory() && !pk3Dir.mkdirs())
            throw new Exception("no folder " + pk3Dir);
        Os.setenv("HOME", home.getAbsolutePath(), true);
        Os.setenv("XDG_CONFIG_HOME", config.getAbsolutePath(), true);
        Os.setenv("XDG_DATA_HOME", data.getAbsolutePath(), true);

        File engineDir = new File(config, "DXEngine");
        File settings = new File(engineDir, "Settings.json");
        if (!settings.exists()) {
            if (!engineDir.isDirectory() && !engineDir.mkdirs())
                throw new Exception("no folder " + engineDir);
            copyAsset("engine-settings.json.default", settings);
            Log.i(TAG, "Settings.json written from the device's defaults");
        }

        // The install this pk3 came from: copied again when it is another
        PackageInfo info = getPackageManager().getPackageInfo(getPackageName(), 0);
        String install = info.lastUpdateTime + "\n";
        File pk3 = new File(pk3Dir, "DXEngine.pk3");
        File stamp = new File(pk3Dir, "DXEngine.pk3.install");
        if (pk3.isFile() && stamp.isFile() && install.equals(readAll(stamp)))
            return;
        copyAsset("DXEngine.pk3", pk3);
        try (OutputStream out = new FileOutputStream(stamp)) {
            out.write(install.getBytes(StandardCharsets.UTF_8));
        }
        Log.i(TAG, "DXEngine.pk3 copied to " + pk3);
    }

    // An asset to a file, whole or not at all: written beside it, then renamed
    private void copyAsset(String name, File dest) throws Exception {
        File part = new File(dest.getPath() + ".part");
        try (InputStream in = getAssets().open(name);
             OutputStream out = new FileOutputStream(part)) {
            byte[] buffer = new byte[65536];
            int got;
            while ((got = in.read(buffer)) > 0)
                out.write(buffer, 0, got);
        }
        if (!part.renameTo(dest))
            throw new Exception(name + " not put in place");
    }

    private static String readAll(File file) throws Exception {
        byte[] bytes = java.nio.file.Files.readAllBytes(file.toPath());
        return new String(bytes, StandardCharsets.UTF_8);
    }

    @Override
    protected String[] getArguments() {
        Intent intent = getIntent();
        String[] args = intent == null ? null : intent.getStringArrayExtra("args");
        return args == null ? new String[0] : args;
    }
}
