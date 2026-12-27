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
 * The engine's activity, SDL3's: started from the home screen, by
 * `adb shell am start`, or by DXLauncherActivity in this app's ":game"
 * process (the manifest), where it is exported in a debug build alone, its
 * extras naming the files it writes. Before SDL loads the engine:
 * - its words, the intent's extra "args", a string array; none from the
 *   home screen;
 * - the environment's changes, "env" (NAME=value each), set in this
 *   process, the launcher's line among them (DXL_LAUNCHER_SOCKET), and its
 *   log ("log": the engine's stdout and stderr appended there,
 *   DXL_LOG_FILE) and its end ("end": its exit code written there as it
 *   ends, DXL_LAUNCHER_END), its folder ("workdir", DXL_WORKDIR);
 * - "mode" capture: a short run of words ("--version", "--audit-natives=",
 *   or the launcher's GPU probe, libdxlcli.so's main, by "--probe"), no
 *   window of its own kept;
 * - HOME the app's files folder, XDG_CONFIG_HOME its "config" and
 *   XDG_DATA_HOME its "share", where the engine keeps its own
 *   (config/DXEngine) and looks for DXEngine.pk3 (share/dxengine);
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
            takeEnvironment(getIntent());
        } catch (Exception e) {
            Log.e(TAG, "the engine's files not made ready", e);
        }
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    // The launcher's changes to this process's environment, and the run's
    // files, before the engine's library is loaded
    private void takeEnvironment(Intent intent) throws Exception {
        if (intent == null)
            return;
        String[] env = intent.getStringArrayExtra("env");
        if (env != null) {
            for (String e : env) {
                int eq = e.indexOf('=');
                if (eq > 0)
                    Os.setenv(e.substring(0, eq), e.substring(eq + 1), true);
                else if (eq < 0)
                    Os.unsetenv(e);
            }
        }
        String log = intent.getStringExtra("log");
        if (log != null)
            Os.setenv("DXL_LOG_FILE", log, true);
        String end = intent.getStringExtra("end");
        if (end != null)
            Os.setenv("DXL_LAUNCHER_END", end, true);
        String line = intent.getStringExtra("line");
        if (line != null)
            Os.setenv("DXL_LAUNCHER_SOCKET", line, true);
        String workdir = intent.getStringExtra("workdir");
        if (workdir != null)
            Os.setenv("DXL_WORKDIR", workdir, true);
    }

    // A capture of the launcher's GPU probe runs the launcher's own probe,
    // libdxlcli.so's main, in this process: a driver that crashes takes
    // this process, not the launcher's
    @Override
    protected String getMainSharedObject() {
        if (isProbe())
            return getContext().getApplicationInfo().nativeLibraryDir + "/libdxlcli.so";
        return super.getMainSharedObject();
    }

    private boolean isProbe() {
        Intent intent = getIntent();
        String[] args = intent == null ? null : intent.getStringArrayExtra("args");
        return args != null && args.length > 0 && "--probe".equals(args[0]);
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

    // The game over, this process with it: a finished engine is never
    // started again in it (SDL starts once a process), and the launcher
    // under it comes back
    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing())
            System.exit(0);
    }
}
