package io.github.juggymcnutty.dx;

import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import android.app.ActivityManager;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.os.Process;
import android.provider.Settings;
import android.system.Os;
import android.util.Log;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;

/**
 * DXLauncher's activity, the app's first: SDL3's, its main the launcher's
 * libdxlauncher.so. The launcher's C calls these static methods through
 * SDL3's JNI (its src/platform/android/jni.c): the game's start in the
 * ":game" process (DXActivity), its stop, the app's folders and All-files
 * access, which the finder needs to see the game.
 *
 * The launcher's native thread is not held while it is paused under the
 * game (SDL_ANDROID_BLOCK_ON_PAUSE off): it waits on the game's line then.
 */
public class DXLauncherActivity extends SDLActivity {
    private static final String TAG = "DXLauncher";
    /** The request code DXActivity is started for, which stopGame finishes it by;
     * clear of SDL's file dialogs' codes, counted from 0. */
    private static final int GAME_REQUEST = 0x4458;
    private static DXLauncherActivity self;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        self = this;
        try {
            Os.setenv("SDL_ANDROID_BLOCK_ON_PAUSE", "0", true);
            Os.setenv("HOME", getFilesDir().getAbsolutePath(), true);
            Os.setenv("DXL_APP_LIBS", getApplicationInfo().nativeLibraryDir, true);
            File data = new File(getFilesDir(), "app-data");
            copyData(data);
            Os.setenv("DXL_APP_DATA", data.getAbsolutePath(), true);
            // A start's environment changes, "env" (NAME=value each): a UI
            // script's (DXL_UI_SCRIPT, the port's tools/readme-shots.sh); a
            // debug build's alone, the activity exported for the home screen
            Intent intent = getIntent();
            boolean debuggable = (getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0;
            String[] env = intent == null || !debuggable ? null : intent.getStringArrayExtra("env");
            if (env != null) {
                for (String e : env) {
                    int eq = e.indexOf('=');
                    if (eq > 0)
                        Os.setenv(e.substring(0, eq), e.substring(eq + 1), true);
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "the launcher's environment not set", e);
        }
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    // The launcher's data/ out of the APK's assets, at the first start and at
    // each new install of the app: its fonts, renderers, defaults and
    // DXController's files, plain files the launcher opens by path
    private void copyData(File dest) throws Exception {
        PackageInfo info = getPackageManager().getPackageInfo(getPackageName(), 0);
        String install = String.valueOf(info.lastUpdateTime);
        File stamp = new File(dest, ".install");
        if (stamp.isFile() && install.equals(new String(Files.readAllBytes(stamp.toPath()), StandardCharsets.UTF_8)))
            return;
        copyTree("data", dest);
        try (OutputStream out = new FileOutputStream(stamp)) {
            out.write(install.getBytes(StandardCharsets.UTF_8));
        }
        Log.i(TAG, "data copied to " + dest);
    }

    private void copyTree(String asset, File dest) throws Exception {
        String[] names = getAssets().list(asset);
        if (names != null && names.length > 0) {
            if (!dest.isDirectory() && !dest.mkdirs())
                throw new Exception("no folder " + dest);
            for (String n : names)
                copyTree(asset + "/" + n, new File(dest, n));
            return;
        }
        File part = new File(dest.getPath() + ".part");
        try (InputStream in = getAssets().open(asset);
             OutputStream out = new FileOutputStream(part)) {
            byte[] buffer = new byte[65536];
            int got;
            while ((got = in.read(buffer)) > 0)
                out.write(buffer, 0, got);
        }
        if (!part.renameTo(dest))
            throw new Exception(asset + " not put in place");
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL3", "dxlauncher" };
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (self == this)
            self = null;
    }

    /** The engine started in ":game", on the UI thread; throws where it cannot be.
     * Started for a result, so that a stop can finish it (stopGame). */
    public static void startGame(String[] args, String[] env, String workdir, String log, String end,
                                 String line, String mode) {
        final DXLauncherActivity a = self;
        if (a == null)
            throw new IllegalStateException("no launcher activity");
        final Intent i = new Intent(a, DXActivity.class);
        i.putExtra("args", args);
        i.putExtra("env", env);
        if (workdir != null) i.putExtra("workdir", workdir);
        if (log != null) i.putExtra("log", log);
        if (end != null) i.putExtra("end", end);
        if (line != null) i.putExtra("line", line);
        if (mode != null) i.putExtra("mode", mode);
        a.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    a.startActivityForResult(i, GAME_REQUEST);
                } catch (Exception e) {
                    Log.e(TAG, "the game not started", e);
                }
            }
        });
    }

    /** ":game" stopped at once, whatever it runs: its activity finished, then its
     * process killed. A process killed alone as its activity is still coming is
     * started again by the system for that activity, its run made again outside
     * the launcher's lock (bugs.md LPORT.30). */
    public static void stopGame() {
        final DXLauncherActivity a = self;
        if (a != null) {
            final CountDownLatch finished = new CountDownLatch(1);
            a.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    try {
                        a.finishActivity(GAME_REQUEST);
                    } catch (Exception e) {
                        Log.e(TAG, "the game's activity not finished", e);
                    } finally {
                        finished.countDown();
                    }
                }
            });
            try {
                finished.await(2, TimeUnit.SECONDS);
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
        int pid = gamePid();
        if (pid > 0)
            Process.killProcess(pid);
    }

    /** Whether a ":game" process is there: the launcher starts no run while one is. */
    public static boolean gameRunning() {
        return gamePid() > 0;
    }

    private static int gamePid() {
        DXLauncherActivity a = self;
        if (a == null)
            return 0;
        ActivityManager am = (ActivityManager) a.getSystemService(Context.ACTIVITY_SERVICE);
        if (am == null)
            return 0;
        String game = a.getPackageName() + ":game";
        java.util.List<ActivityManager.RunningAppProcessInfo> all = am.getRunningAppProcesses();
        if (all == null)
            return 0;
        for (ActivityManager.RunningAppProcessInfo p : all) {
            if (game.equals(p.processName))
                return p.pid;
        }
        return 0;
    }

    public static String filesDir() {
        DXLauncherActivity a = self;
        return a == null ? null : a.getFilesDir().getAbsolutePath();
    }

    public static String cacheDir() {
        DXLauncherActivity a = self;
        return a == null ? null : a.getCacheDir().getAbsolutePath();
    }

    /** All-files access granted: the game's files are plain paths then. */
    public static boolean allFiles() {
        return Environment.isExternalStorageManager();
    }

    /** The system's page that grants All-files access, for this app. */
    public static void askAllFiles() {
        final DXLauncherActivity a = self;
        if (a == null)
            return;
        a.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    Intent i = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                                          Uri.parse("package:" + a.getPackageName()));
                    a.startActivity(i);
                } catch (Exception e) {
                    a.startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                }
            }
        });
    }
}
