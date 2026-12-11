package io.github.juggymcnutty.dx;

import android.content.Intent;
import org.libsdl.app.SDLActivity;

/**
 * SDL3's activity, the native program's words taken from the intent that
 * started it: an extra "args", a string array, as `adb shell am start
 * --esa args a,b` gives it; none from the home screen. libSDL3.so and
 * libmain.so are loaded as SDL loads them, libc++_shared.so beside them by
 * the dynamic linker.
 */
public class DXActivity extends SDLActivity {
    @Override
    protected String[] getArguments() {
        Intent intent = getIntent();
        String[] args = intent == null ? null : intent.getStringArrayExtra("args");
        return args == null ? new String[0] : args;
    }
}
