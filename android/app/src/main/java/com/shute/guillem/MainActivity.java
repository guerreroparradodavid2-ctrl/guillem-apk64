package com.shute.guillem;
import android.app.Activity;
import android.media.*;
import android.os.Bundle;
import android.view.*;
public class MainActivity extends Activity {
    GameView gv; MediaPlayer mp;
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        Native.init();
        gv = new GameView(this);
        setContentView(gv);
    }
    void startMusic() {
        try { if (mp == null) { mp = MediaPlayer.create(this, R.raw.bgm); mp.setLooping(true); mp.setVolume(0.7f, 0.7f); } if (!mp.isPlaying()) mp.start(); } catch (Throwable t) {}
    }
    @Override protected void onPause() { super.onPause(); gv.running = false; try { if (mp != null && mp.isPlaying()) mp.pause(); } catch (Throwable t) {} }
    @Override protected void onResume() { super.onResume(); gv.running = true; if (!gv.title) startMusic(); }
    @Override protected void onDestroy() { super.onDestroy(); gv.running = false; gv.stop = true; if (mp != null) mp.release(); }
}
