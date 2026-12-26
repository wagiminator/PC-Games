// TUDO BEM?: the Android activity. SDL does the work; the game itself is the native library libmain.so.
package io.github.wagiminator.tudobem;

import org.libsdl.app.SDLActivity;

public class TudoBemActivity extends SDLActivity {
    // SDL and Blend2D are linked into the game's own library
    @Override
    protected String[] getLibraries() { return new String[] { "main" }; }

    // QUIT ends the whole program, so that the next start begins with a fresh native library
    @Override
    protected void onDestroy() {
        boolean over = isFinishing();
        super.onDestroy();
        if (over) android.os.Process.killProcess(android.os.Process.myPid());
    }
}
