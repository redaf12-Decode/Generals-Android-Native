package com.generalsx.android;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.Environment;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
 * A folder browser over real filesystem paths. It deliberately does not use the SAF picker:
 * the engine needs a real path, not a content:// tree.
 */
public final class GameFolderPickerActivity extends Activity {
    public static final String EXTRA_SELECTED_PATH = "selected_path";
    private static final String TAG = "GeneralsX";

    private File currentDir;
    private File storageRoot;
    private TextView pathLabel;
    private ListView listView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setTitle(R.string.picker_title);

        File start = Environment.getExternalStorageDirectory();
        storageRoot = GameFolderPath.canonical(
                start != null && start.isDirectory() ? start : new File("/storage/emulated/0"));
        currentDir = GameFolderPath.resolve(storageRoot.getAbsolutePath(), storageRoot);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(getColor(R.color.gx_background));

        TextView title = new TextView(this);
        title.setText(R.string.picker_title);
        title.setTextSize(20);
        title.setTextColor(getColor(R.color.gx_accent));
        title.setPadding(24, 16, 24, 0);
        root.addView(title);

        pathLabel = new TextView(this);
        pathLabel.setPadding(24, 16, 24, 8);
        pathLabel.setTextIsSelectable(true);
        pathLabel.setTextSize(16);
        pathLabel.setTextColor(getColor(R.color.gx_text));
        root.addView(pathLabel);

        TextView hint = new TextView(this);
        hint.setPadding(24, 0, 24, 8);
        hint.setTextSize(13);
        hint.setTextColor(getColor(R.color.gx_text));
        hint.setText(R.string.picker_hint);
        root.addView(hint);

        listView = new ListView(this);
        root.addView(listView, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        LinearLayout actions = new LinearLayout(this);
        actions.setOrientation(LinearLayout.HORIZONTAL);
        actions.setGravity(Gravity.END);
        actions.setPadding(24, 8, 24, 16);

        Button cancel = new Button(this);
        cancel.setText(R.string.picker_cancel);
        cancel.setOnClickListener(v -> {
            setResult(RESULT_CANCELED);
            finish();
        });
        actions.addView(cancel);

        Button use = new Button(this);
        use.setText(R.string.picker_use);
        use.setOnClickListener(v -> {
            File selected = GameFolderPath.resolve(currentDir.getAbsolutePath(), storageRoot);
            if (selected == null) {
                selected = GameFolderPath.canonical(currentDir);
            }
            Intent result = new Intent();
            result.putExtra(EXTRA_SELECTED_PATH, selected.getAbsolutePath());
            setResult(RESULT_OK, result);
            Log.i(TAG, "picker chose " + selected.getAbsolutePath());
            finish();
        });
        actions.addView(use);
        root.addView(actions);

        setContentView(root);

        listView.setOnItemClickListener((AdapterView<?> parent, View view, int position, long id) -> {
            String name = (String) parent.getItemAtPosition(position);
            if (getString(R.string.picker_up).equals(name)) {
                File parentDir = currentDir.getParentFile();
                if (parentDir != null && parentDir.canRead()) {
                    currentDir = parentDir;
                    refresh();
                }
                return;
            }
            File next = GameFolderPath.canonical(new File(currentDir, name));
            if (next.isDirectory()) {
                currentDir = next;
                refresh();
            }
        });

        refresh();
    }

    private void refresh() {
        pathLabel.setText(currentDir.getAbsolutePath());

        List<String> entries = new ArrayList<>();
        File parent = currentDir.getParentFile();
        if (parent != null) {
            entries.add(getString(R.string.picker_up));
        }
        File[] children = currentDir.listFiles();
        if (children == null) {
            Toast.makeText(this, R.string.picker_unreadable, Toast.LENGTH_LONG).show();
            Log.e(TAG, "cannot list " + currentDir.getAbsolutePath());
        } else {
            List<File> directories = new ArrayList<>();
            for (File child : children) {
                if (child.isDirectory() && !child.isHidden()) {
                    directories.add(child);
                }
            }
            Collections.sort(directories, (a, b) -> a.getName().compareToIgnoreCase(b.getName()));
            for (File directory : directories) {
                entries.add(directory.getName());
            }
        }

        ArrayAdapter<String> adapter = new ArrayAdapter<>(
                this, android.R.layout.simple_list_item_1, entries);
        listView.setAdapter(adapter);
    }
}
