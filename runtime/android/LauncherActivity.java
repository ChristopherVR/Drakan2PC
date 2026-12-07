package org.drakanpc.game;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.ByteArrayOutputStream;
import java.io.FileNotFoundException;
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
import org.json.JSONException;
import org.json.JSONObject;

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
        play.setOnClickListener(view -> prepareAndPlay());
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

    private void prepareAndPlay() {
        choose.setEnabled(false);
        play.setEnabled(false);
        status.setText("Preparing Drakan…");
        new Thread(() -> {
            try {
                updateDisplayDefaults();
                installBundledCampaign();
                runOnUiThread(() -> {
                    updateActions();
                    startActivity(new Intent(this, GameActivity.class));
                });
            } catch (IOException | JSONException error) {
                runOnUiThread(() -> {
                    updateActions();
                    status.setText(error.getMessage());
                });
            }
        }, "campaign-install").start();
    }

    private void updateDisplayDefaults() throws IOException {
        var prefs = getPreferences(MODE_PRIVATE);
        if (prefs.getBoolean("widescreenDefaults", false)) {
            return;
        }
        var settings = getFilesDir().toPath().resolve("drakan.ini");
        if (Files.isRegularFile(settings)) {
            String previous = new String(Files.readAllBytes(settings), StandardCharsets.UTF_8);
            String updated = previous.replaceFirst("(?m)^aspect[ \t]*=[ \t]*4:3(?=[ \t]*\r?$)", "aspect = auto")
                    .replaceFirst("(?m)^sharp_present[ \t]*=[ \t]*1(?=[ \t]*\r?$)", "sharp_present = 0")
                    .replaceFirst("(?m)^shadow_distance[ \t]*=[ \t]*3(?=[ \t]*\r?$)", "shadow_distance = 1");
            if (!updated.equals(previous)) {
                var temporary = settings.resolveSibling("drakan-android.tmp");
                try {
                    Files.write(temporary, updated.getBytes(StandardCharsets.UTF_8));
                    Files.move(temporary, settings, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE);
                } finally {
                    Files.deleteIfExists(temporary);
                }
            }
        }
        prefs.edit().putBoolean("widescreenDefaults", true).apply();
    }

    private void installBundledCampaign() throws IOException, JSONException {
        JSONObject pack;
        try (var source = getAssets().open("ootf-levels.json");
             var bytes = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[1024];
            for (int count; (count = source.read(buffer)) != -1;) {
                bytes.write(buffer, 0, count);
            }
            pack = new JSONObject(new String(bytes.toByteArray(), StandardCharsets.UTF_8));
        } catch (FileNotFoundException noBundle) {
            return;
        }
        var prefs = getPreferences(MODE_PRIVATE);
        var path = getFilesDir().toPath().resolve("mods");
        var file = path.resolve("ootf-levels.zip");
        var activation = path.resolve("mods.ini");
        String hash = pack.getString("sha256");
        String build = pack.getString("build");
        int revision = pack.getInt("revision");
        boolean installed = Files.isRegularFile(file);
        if (installed && (!build.equals(prefs.getString("ootfBuild", build)) ||
                          revision < prefs.getInt("ootfRevision", 0))) {
            return; // Keep the revision already used by this installation's saves.
        }
        if (!installed || !hash.equals(prefs.getString("ootfHash", ""))) {
            Files.createDirectories(path);
            var temporary = path.resolve("ootf-levels.tmp");
            try (var source = getAssets().open("ootf-levels.zip")) {
                Files.copy(source, temporary, StandardCopyOption.REPLACE_EXISTING);
                Files.move(temporary, file, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE);
            } finally {
                Files.deleteIfExists(temporary);
            }
            if (!prefs.edit().putString("ootfHash", hash).putString("ootfBuild", build)
                    .putInt("ootfRevision", revision).commit()) {
                throw new IOException("Android could not record the installed campaign version.");
            }
        }
        String settings = Files.exists(activation)
                ? new String(Files.readAllBytes(activation), StandardCharsets.UTF_8)
                : "[mods]\n";
        for (String line : settings.split("\\R")) {
            int separator = line.indexOf('=');
            if (separator >= 0 && line.substring(0, separator).trim().equalsIgnoreCase("ootf-levels")) {
                return;
            }
        }
        var temporary = path.resolve("mods.ini.tmp");
        try {
            Files.write(temporary, (settings + "\nootf-levels = on\n").getBytes(StandardCharsets.UTF_8));
            Files.move(temporary, activation, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE);
        } finally {
            Files.deleteIfExists(temporary);
        }
    }

    private void updateActions() {
        boolean available = Files.isRegularFile(discFile()) &&
                expectedHash.equals(getPreferences(MODE_PRIVATE).getString("discHash", ""));
        status.setText(available ? "Disc ready. Play with touch controls or a game controller." :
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
