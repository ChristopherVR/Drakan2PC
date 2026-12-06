package org.drakanpc.game;

import android.app.Activity;
import android.app.NativeActivity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Locale;

public final class LauncherActivity extends Activity {
    private static final int PICK_ISO = 1;
    private Button choose;
    private Button play;
    private TextView status;
    private String expectedHash;

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        var layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        int inset = Math.round(24 * getResources().getDisplayMetrics().density);
        layout.setPadding(inset, inset, inset, inset);
        status = new TextView(this);
        status.setTextSize(18);
        choose = new Button(this);
        choose.setText("Choose PAL disc image");
        choose.setOnClickListener(view -> {
            var pick = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");
            startActivityForResult(pick, PICK_ISO);
        });
        play = new Button(this);
        play.setText("Play Drakan");
        play.setOnClickListener(view -> startActivity(new Intent(this, NativeActivity.class)));
        layout.addView(status);
        layout.addView(choose);
        layout.addView(play);
        setContentView(layout);
        try (var hash = getAssets().open("iso.sha256")) {
            var bytes = new byte[64];
            new java.io.DataInputStream(hash).readFully(bytes);
            expectedHash = new String(bytes, StandardCharsets.US_ASCII);
            updateActions();
        } catch (IOException error) {
            status.setText("The APK is missing its disc information.");
            choose.setEnabled(false);
            play.setEnabled(false);
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK_ISO || result != RESULT_OK || data == null || data.getData() == null) {
            return;
        }
        choose.setEnabled(false);
        play.setEnabled(false);
        status.setText("Copying the disc image into app storage…");
        Uri source = data.getData();
        new Thread(() -> {
            try {
                importDisc(source);
                runOnUiThread(this::updateActions);
            } catch (IOException | NoSuchAlgorithmException | SecurityException error) {
                runOnUiThread(() -> {
                    updateActions();
                    status.setText(error.getMessage());
                });
            }
        }, "disc-import").start();
    }

    private Path discFile() {
        return getFilesDir().toPath().resolve("game.iso");
    }

    private void updateActions() {
        boolean available = Files.isRegularFile(discFile()) &&
                expectedHash.equals(getPreferences(MODE_PRIVATE).getString("discHash", ""));
        status.setText(available ? "Disc ready. Connect a game controller to play." :
                "Choose the same PAL ISO used to build this APK.");
        choose.setEnabled(true);
        play.setEnabled(available);
    }

    private void importDisc(Uri source) throws IOException, NoSuchAlgorithmException {
        var file = discFile();
        var temporary = file.resolveSibling("disc-import.tmp");
        try {
            var digest = MessageDigest.getInstance("SHA-256");
            try (InputStream input = getContentResolver().openInputStream(source);
                 OutputStream output = Files.newOutputStream(temporary)) {
                if (input == null) {
                    throw new IOException("Android could not open the selected disc image.");
                }
                var buffer = new byte[1024 * 1024];
                for (int count; (count = input.read(buffer)) != -1; ) {
                    digest.update(buffer, 0, count);
                    output.write(buffer, 0, count);
                }
            }
            var hash = new StringBuilder(64);
            for (byte value : digest.digest()) {
                hash.append(String.format(Locale.ROOT, "%02x", Byte.toUnsignedInt(value)));
            }
            if (!expectedHash.contentEquals(hash)) {
                throw new IOException("This ISO differs from the one used to build the APK.");
            }
            Files.move(temporary, file, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE);
            getPreferences(MODE_PRIVATE).edit().putString("discHash", expectedHash).apply();
        } finally {
            Files.deleteIfExists(temporary);
        }
    }
}
