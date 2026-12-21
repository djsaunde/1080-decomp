/* port/android (plan 31): the app's activity. SDLActivity (SDL2's Java side) does the rest: the surface, input,
 * audio, and calling SDL_main in libmain.so (port/android/android_main.c) on its SDL thread.
 *
 * requestRom(message) is called from SDL_main (JNI) when no ROM is present: a dialog, then the system file picker
 * (ACTION_OPEN_DOCUMENT); the chosen file is copied into the app's internal files directory as baserom.z64 (through
 * baserom.z64.part and a rename, so SDL_main never sees half a file). SDL_main checks it is a 1080 Snowboarding ROM
 * and asks again if not. */
package dev.djsaunde.tenshoe;

import android.app.AlertDialog;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.text.method.ScrollingMovementMethod;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.FileWriter;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

import org.libsdl.app.SDLActivity;

public class TenshoeActivity extends SDLActivity {
    private static final int PICK_ROM = 1080;
    private static final long MAX_ROM = 64L << 20;

    /* Crash reports (no adb needed): a "running" marker exists while the game is in the foreground (onResume ..
     * onPause). If it is still there at the next start, the game died in the foreground: 1080.log (which SDL_main
     * truncates at its start) is first moved to 1080-crash.log and shown with Copy / Share buttons. */
    private boolean mCrashed;

    private File marker() {
        return new File(getFilesDir(), "running");
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        File m = marker();
        if (m.exists()) {
            File log = new File(getFilesDir(), "1080.log");
            File crash = new File(getFilesDir(), "1080-crash.log");
            crash.delete();
            mCrashed = log.renameTo(crash);
            m.delete();
        }
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((t, e) -> {
            try (PrintWriter w = new PrintWriter(new FileWriter(new File(getFilesDir(), "1080.log"), true))) {
                w.println("PORT: Java exception on thread " + t.getName() + ":");
                e.printStackTrace(w);
            } catch (Exception ignored) {
            }
            if (prev != null) {
                prev.uncaughtException(t, e);
            }
        });
        super.onCreate(savedInstanceState);
        if (mCrashed) {
            showCrashDialog();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        try {
            marker().createNewFile();
        } catch (Exception ignored) {
        }
    }

    @Override
    protected void onPause() {
        marker().delete();
        super.onPause();
    }

    private void showCrashDialog() {
        String text;
        try {
            byte[] b = Files.readAllBytes(new File(getFilesDir(), "1080-crash.log").toPath());
            int from = Math.max(0, b.length - 24000); /* the end of the log */
            text = new String(b, from, b.length - from, StandardCharsets.UTF_8);
        } catch (Exception e) {
            text = "(no log: " + e.getMessage() + ")";
        }
        final String log = text;
        TextView v = new TextView(this);
        v.setText(log);
        v.setTextIsSelectable(true);
        v.setTextSize(11);
        v.setPadding(32, 16, 32, 16);
        v.setMaxLines(18);
        v.setVerticalScrollBarEnabled(true);
        v.setMovementMethod(new ScrollingMovementMethod());
        new AlertDialog.Builder(this)
            .setTitle("1080 Snowboarding stopped last time")
            .setView(v)
            .setPositiveButton("Copy log", (d, w) -> {
                ClipboardManager cm = (ClipboardManager)getSystemService(Context.CLIPBOARD_SERVICE);
                cm.setPrimaryClip(ClipData.newPlainText("1080.log", log));
            })
            .setNeutralButton("Share", (d, w) -> {
                Intent i = new Intent(Intent.ACTION_SEND);
                i.setType("text/plain");
                i.putExtra(Intent.EXTRA_SUBJECT, "1080 Snowboarding crash log");
                i.putExtra(Intent.EXTRA_TEXT, log);
                startActivity(Intent.createChooser(i, "Share the log"));
            })
            .setNegativeButton("Close", null)
            .show();
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "main" };
    }

    /* JNI, from the SDL thread */
    public void requestRom(final String message) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                showRomDialog(message);
            }
        });
    }

    private void showRomDialog(String message) {
        if (isFinishing()) {
            return;
        }
        new AlertDialog.Builder(this)
            .setTitle("1080 Snowboarding")
            .setMessage(message + "\n\nOr copy it to Android/data/" + getPackageName()
                        + "/files/baserom.z64 and start the app again.")
            .setCancelable(false)
            .setPositiveButton("Choose ROM", (d, w) -> openPicker())
            .setNegativeButton("Quit", (d, w) -> finish())
            .show();
    }

    private void openPicker() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        try {
            startActivityForResult(i, PICK_ROM);
        } catch (Exception e) {
            showRomDialog("No file picker is available (" + e.getMessage() + ").");
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode != PICK_ROM) {
            super.onActivityResult(requestCode, resultCode, data);
            return;
        }
        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            showRomDialog("No file was chosen. The game needs your 1080 Snowboarding ROM.");
            return;
        }
        final Uri uri = data.getData();
        new Thread(new Runnable() {
            @Override
            public void run() {
                final String err = copyRom(uri);
                if (err != null) {
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            showRomDialog("Could not copy that file: " + err);
                        }
                    });
                }
            }
        }, "RomCopy").start();
    }

    /* null on success */
    private String copyRom(Uri uri) {
        File dir = getFilesDir();
        File part = new File(dir, "baserom.z64.part");
        File rom = new File(dir, "baserom.z64");
        long total = 0;
        try (InputStream in = getContentResolver().openInputStream(uri);
             OutputStream out = new FileOutputStream(part)) {
            if (in == null) {
                return "the picker gave no data";
            }
            byte[] buf = new byte[1 << 16];
            int n;
            while ((n = in.read(buf)) > 0) {
                total += n;
                if (total > MAX_ROM) {
                    part.delete();
                    return "it is larger than an N64 ROM";
                }
                out.write(buf, 0, n);
            }
        } catch (Exception e) {
            part.delete();
            return e.getMessage();
        }
        if (total == 0) {
            part.delete();
            return "it is empty";
        }
        if (!part.renameTo(rom)) {
            part.delete();
            return "cannot write " + rom.getPath();
        }
        return null;
    }
}
