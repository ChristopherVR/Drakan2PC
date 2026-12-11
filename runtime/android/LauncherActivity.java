package org.drakanpc.game;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.ByteArrayOutputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import org.json.JSONException;
import org.json.JSONObject;

public final class LauncherActivity extends Activity {
    private TextView status;

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        var layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        int inset = Math.round(24 * getResources().getDisplayMetrics().density);
        layout.setPadding(inset, inset, inset, inset);
        var preview = new TextView(this);
        preview.setText("Android preview. You may encounter issues while playing.");
        preview.setTextSize(22);
        status = new TextView(this);
        status.setTextSize(18);
        status.setText("Preparing Drakan…");
        layout.addView(preview);
        layout.addView(status);
        setContentView(layout);
        try (var disc = getAssets().openFd("game.iso")) {
            prepareAndPlay();
        } catch (IOException error) {
            status.setText("This APK is missing its bundled disc image. Rebuild it from your Drakan ISO.");
        }
    }

    private void prepareAndPlay() {
        new Thread(() -> {
            try {
                updateDisplayDefaults();
                installBundledCampaign();
                runOnUiThread(() -> {
                    if (isFinishing() || isDestroyed()) {
                        return;
                    }
                    startActivity(new Intent(this, GameActivity.class)
                            .addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP | Intent.FLAG_ACTIVITY_SINGLE_TOP));
                    finish();
                });
            } catch (IOException | JSONException error) {
                runOnUiThread(() -> status.setText(error.getMessage()));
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
}
