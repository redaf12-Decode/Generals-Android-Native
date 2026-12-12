package com.generalsx.android;

import android.app.AlertDialog;
import android.content.Intent;
import android.os.Bundle;
import android.util.DisplayMetrics;
import android.view.View;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.Spinner;
import android.widget.TextView;
import android.widget.Toast;

import androidx.annotation.Nullable;
import androidx.appcompat.app.AppCompatActivity;

import java.io.File;

/**
 * The launcher: picks the player's real game folder and a separate user-data folder, stores the
 * presets, and starts the game. The installation is never copied into application storage.
 */
public final class LauncherActivity extends AppCompatActivity {
    private static final int REQUEST_GAME_FOLDER = 1001;
    private static final int REQUEST_USER_FOLDER = 1002;

    private TextView storageStatus;
    private Button grantStorage;
    private TextView gamePathView;
    private TextView gameValidationView;
    private TextView userPathView;
    private Spinner resolutionSpinner;
    private CheckBox audioCheck;
    private CheckBox skipIntroCheck;
    private Spinner languageSpinner;
    private Button playButton;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_launcher);

        storageStatus = findViewById(R.id.storage_status);
        grantStorage = findViewById(R.id.grant_storage);
        gamePathView = findViewById(R.id.game_path);
        gameValidationView = findViewById(R.id.game_validation);
        userPathView = findViewById(R.id.user_path);
        resolutionSpinner = findViewById(R.id.resolution_spinner);
        audioCheck = findViewById(R.id.audio_check);
        skipIntroCheck = findViewById(R.id.skip_intro_check);
        languageSpinner = findViewById(R.id.language_spinner);
        playButton = findViewById(R.id.play_button);

        setupResolutionSpinner();
        setupLanguageSpinner();
        audioCheck.setChecked(GameFolderStore.audio(this));
        skipIntroCheck.setChecked(GameFolderStore.skipIntro(this));

        grantStorage.setOnClickListener(v -> StorageAccess.request(this));
        findViewById(R.id.choose_game).setOnClickListener(v -> chooseFolder(REQUEST_GAME_FOLDER));
        findViewById(R.id.choose_user).setOnClickListener(v -> chooseFolder(REQUEST_USER_FOLDER));
        playButton.setOnClickListener(v -> play());
    }

    @Override
    protected void onResume() {
        super.onResume();
        refresh();
    }

    private void setupResolutionSpinner() {
        ArrayAdapter<CharSequence> adapter = ArrayAdapter.createFromResource(
                this, R.array.resolution_labels, android.R.layout.simple_spinner_item);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        resolutionSpinner.setAdapter(adapter);

        String selected = GameFolderStore.resolution(this);
        String[] values = getResources().getStringArray(R.array.resolution_values);
        int index = 0;
        for (int i = 0; i < values.length; ++i) {
            if (values[i].equalsIgnoreCase(selected)) {
                index = i;
                break;
            }
        }
        resolutionSpinner.setSelection(index);
    }

    private void setupLanguageSpinner() {
        ArrayAdapter<CharSequence> adapter = ArrayAdapter.createFromResource(
                this, R.array.language_labels, android.R.layout.simple_spinner_item);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        languageSpinner.setAdapter(adapter);

        String selected = GameFolderStore.language(this);
        int index = 0;
        for (int i = 0; i < adapter.getCount(); ++i) {
            if (selected.equalsIgnoreCase(adapter.getItem(i).toString())) {
                index = i;
                break;
            }
        }
        languageSpinner.setSelection(index);
    }

    private void chooseFolder(int requestCode) {
        if (!StorageAccess.hasAccess(this)) {
            showStorageDialog();
            return;
        }
        startActivityForResult(new Intent(this, GameFolderPickerActivity.class), requestCode);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, @Nullable Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null) {
            return;
        }
        String path = data.getStringExtra(GameFolderPickerActivity.EXTRA_SELECTED_PATH);
        if (path == null || path.isEmpty()) {
            return;
        }
        File selected = GameFolderPath.canonical(new File(path));
        if (requestCode == REQUEST_GAME_FOLDER) {
            GameFolderValidator.Verdict verdict = GameFolderValidator.validate(selected);
            if (!verdict.ok) {
                showError(getString(R.string.game_folder_invalid), verdict.message);
                return;
            }
            GameFolderStore.rememberGame(this, selected);
            if (verdict.message != null) {
                Toast.makeText(this, verdict.message, Toast.LENGTH_LONG).show();
            }
        } else if (requestCode == REQUEST_USER_FOLDER) {
            GameFolderStore.rememberUser(this, selected);
            if (!AppStorage.ensureUserData(selected)) {
                showError(getString(R.string.user_folder_invalid),
                        getString(R.string.user_folder_invalid_message, selected.getAbsolutePath()));
            }
        }
        refresh();
    }

    private void refresh() {
        boolean access = StorageAccess.hasAccess(this);
        storageStatus.setText(getString(R.string.storage_status, StorageAccess.describe(this)));
        grantStorage.setVisibility(access ? View.GONE : View.VISIBLE);

        File game = GameFolderStore.gamePath(this);
        gamePathView.setText(game != null ? game.getAbsolutePath() : getString(R.string.not_selected));
        GameFolderValidator.Verdict verdict = GameFolderValidator.validate(game);
        if (verdict.ok) {
            gameValidationView.setText(verdict.message != null
                    ? verdict.message : getString(R.string.game_folder_ok));
            gameValidationView.setTextColor(getColor(R.color.gx_text));
        } else {
            gameValidationView.setText(verdict.message);
            gameValidationView.setTextColor(getColor(R.color.gx_error));
        }

        File user = GameFolderStore.userPath(this);
        userPathView.setText(user != null ? user.getAbsolutePath() : getString(R.string.not_selected));
        playButton.setEnabled(access && verdict.ok);
    }

    private void play() {
        if (!StorageAccess.hasAccess(this)) {
            showStorageDialog();
            return;
        }
        File game = GameFolderStore.gamePath(this);
        GameFolderValidator.Verdict verdict = GameFolderValidator.validate(game);
        if (!verdict.ok) {
            showError(getString(R.string.game_folder_invalid), verdict.message);
            return;
        }
        File user = GameFolderStore.userPath(this);
        if (!AppStorage.ensureUserData(user)) {
            showError(getString(R.string.user_folder_invalid),
                    getString(R.string.user_folder_invalid_message,
                            user != null ? user.getAbsolutePath() : "?"));
            return;
        }

        String[] resolutionValues = getResources().getStringArray(R.array.resolution_values);
        int resolutionIndex = resolutionSpinner.getSelectedItemPosition();
        String presetResolution = resolutionValues[
                resolutionIndex >= 0 && resolutionIndex < resolutionValues.length ? resolutionIndex : 0];
        String renderResolution = presetResolution;
        if ("auto".equals(presetResolution)) {
            DisplayMetrics metrics = getResources().getDisplayMetrics();
            int width = Math.max(metrics.widthPixels, metrics.heightPixels);
            int height = Math.min(metrics.widthPixels, metrics.heightPixels);
            renderResolution = width + "x" + height;
        }
        String language = languageSpinner.getSelectedItem().toString();
        boolean audio = audioCheck.isChecked();
        boolean skipIntro = skipIntroCheck.isChecked();

        GameFolderStore.savePresets(this, presetResolution, audio, skipIntro, language);
        AppStorage.seedOptions(this, user, verdict.root, renderResolution, audio);

        String[] arguments = LaunchArguments.forEngine(
                verdict.root.getAbsolutePath(), user.getAbsolutePath(), renderResolution, skipIntro);
        Intent intent = new Intent(this, GameActivity.class);
        intent.putExtra(GameActivity.EXTRA_GAME_PATH, verdict.root.getAbsolutePath());
        intent.putExtra(GameActivity.EXTRA_USER_PATH, user.getAbsolutePath());
        intent.putExtra(GameActivity.EXTRA_ARGUMENTS, arguments);
        intent.putExtra(GameActivity.EXTRA_RUN_ENGINE, true);
        startActivity(intent);
    }

    private void showStorageDialog() {
        new AlertDialog.Builder(this)
                .setTitle(R.string.storage_required_title)
                .setMessage(R.string.storage_required_message)
                .setPositiveButton(R.string.storage_grant,
                        (dialog, which) -> StorageAccess.request(this))
                .setNegativeButton(android.R.string.cancel, null)
                .show();
    }

    private void showError(String title, String message) {
        new AlertDialog.Builder(this)
                .setTitle(title)
                .setMessage(message)
                .setPositiveButton(android.R.string.ok, null)
                .show();
    }
}
