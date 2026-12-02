package com.noomi.mod;

import android.app.Activity;
import android.os.Bundle;
import android.widget.TextView;

/**
 * Minimal buildable shell. Reconnect the previously authored overlay/service
 * sources here when those source files are available in the project workspace.
 */
public final class MainActivity extends Activity {
    static {
        System.loadLibrary("noomi_bridge");
    }

    private native String nativeVersion();

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        TextView view = new TextView(this);
        view.setText("Developer Console scaffold\n" + nativeVersion()
                + "\nAdd the overlay sources and authorized Unity integration.");
        view.setPadding(32, 48, 32, 32);
        setContentView(view);
    }
}
