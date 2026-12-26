package org.fftrainman.player;

import android.os.Bundle;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.widget.Toast;
import java.io.*;
import org.libsdl.app.SDLActivity;

public final class Player extends SDLActivity {
    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (mLayout == null) return;
        File root = getExternalFilesDir(null);
        File game = new File(root, "game");
        String font = "PixelMplus12-Regular.ttf";
        try {
            if (root == null || (!game.isDirectory() && !game.mkdirs())) throw new IOException("App storage unavailable");
            try (InputStream input = getAssets().open(font);
                 OutputStream output = new FileOutputStream(new File(root, font))) {
                byte[] buffer = new byte[16384];
                for (int n; (n = input.read(buffer)) != -1;) output.write(buffer, 0, n);
            }
        } catch (IOException error) {
            Toast.makeText(this, error.getMessage(), Toast.LENGTH_LONG).show();
            finish();
            return;
        }
        // Keep the entire phone display above the controls even with soft labels off.
        LinearLayout keys = new LinearLayout(this);
        keys.setOrientation(LinearLayout.VERTICAL);
        keys.setId(android.view.View.generateViewId());
        RelativeLayout.LayoutParams dock = new RelativeLayout.LayoutParams(-1, -2);
        dock.addRule(RelativeLayout.ALIGN_PARENT_BOTTOM);
        mLayout.addView(keys, dock);
        RelativeLayout.LayoutParams screen = new RelativeLayout.LayoutParams(-1, -1);
        screen.addRule(RelativeLayout.ABOVE, keys.getId());
        mLayout.getChildAt(0).setLayoutParams(screen);
        row(keys, new String[]{"Q", "▲", "E", "Menu"}, new int[]{KeyEvent.KEYCODE_Q, KeyEvent.KEYCODE_DPAD_UP,
            KeyEvent.KEYCODE_E, KeyEvent.KEYCODE_ESCAPE});
        row(keys, new String[]{"◀", "▼", "▶", "Enter"}, new int[]{KeyEvent.KEYCODE_DPAD_LEFT,
            KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_RIGHT, KeyEvent.KEYCODE_ENTER});
        row(keys, new String[]{"C", "X", "End", "Pause"}, new int[]{KeyEvent.KEYCODE_C, KeyEvent.KEYCODE_X,
            KeyEvent.KEYCODE_MOVE_END, KeyEvent.KEYCODE_P});
    }
    private void row(LinearLayout parent, String[] labels, int[] codes) {
        LinearLayout row = new LinearLayout(this);
        parent.addView(row, new LinearLayout.LayoutParams(-1, -2));
        for (int i = 0; i < labels.length; ++i) {
            final int code = codes[i];
            Button button = new Button(this);
            button.setText(labels[i]);
            button.setFocusable(false);
            button.setPadding(0, 0, 0, 0);
            button.setOnTouchListener((v, event) -> {
                switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN: v.setPressed(true); onNativeKeyDown(code); break;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL: v.setPressed(false); onNativeKeyUp(code); break;
                }
                return true;
            });
            row.addView(button, new LinearLayout.LayoutParams(0, -2, 1));
        }
    }
}
