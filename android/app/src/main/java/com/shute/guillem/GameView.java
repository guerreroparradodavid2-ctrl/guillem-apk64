package com.shute.guillem;
import android.content.Context;
import android.graphics.*;
import android.media.*;
import android.view.*;
public class GameView extends SurfaceView implements SurfaceHolder.Callback, Runnable {
    static final int W = 160, H = 120;
    volatile boolean running = true, stop = false, title = true;
    final MainActivity act; Thread th; SurfaceHolder sh;
    final int[] px = new int[W * H]; final Bitmap bmp = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
    Bitmap titleBmp; final Paint paint = new Paint(), txt = new Paint();
    // controles
    int joyId = -1, lookId = -1; float joyX0, joyY0, joyX, joyY, lkX, lkY;
    volatile float mx, mz, dyaw, dpitch; volatile boolean jumpHeld, runH, jumpPress;
    int jumpId = -1, runId = -1; RectF jumpR = new RectF(), runR = new RectF();
    // sonidos
    SoundPool dummy; AudioTrack jumpSnd, gemSnd, deadSnd, winSnd;
    int lastGems = 0, lastDeaths = 0, lastWon = 0; boolean wasGround = true; float lastVy = 0;

    public GameView(Context c) {
        super(c); act = (MainActivity) c; getHolder().addCallback(this);
        paint.setFilterBitmap(false); txt.setColor(Color.WHITE); txt.setTypeface(Typeface.DEFAULT_BOLD); txt.setShadowLayer(3, 2, 2, Color.BLACK);
        titleBmp = BitmapFactory.decodeResource(getResources(), R.drawable.title);
        jumpSnd = tone(300, 600, 0.18f); gemSnd = tone(900, 1500, 0.2f); deadSnd = tone(300, 60, 0.5f); winSnd = tone(500, 1300, 0.8f);
    }
    AudioTrack tone(float f0, float f1, float dur) {
        int sr = 22050, n = (int) (sr * dur); short[] d = new short[n]; double ph = 0;
        for (int i = 0; i < n; i++) { float t = (float) i / n; double f = f0 + (f1 - f0) * t; ph += 2 * Math.PI * f / sr; d[i] = (short) (Math.sin(ph) * 9000 * (1 - t)); }
        AudioTrack a = new AudioTrack(AudioManager.STREAM_MUSIC, sr, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT, n * 2, AudioTrack.MODE_STATIC);
        a.write(d, 0, n); return a;
    }
    void play(AudioTrack a) { try { a.stop(); a.reloadStaticData(); a.play(); } catch (Throwable t) {} }
    public void surfaceCreated(SurfaceHolder h) { sh = h; stop = false; th = new Thread(this); th.start(); }
    public void surfaceChanged(SurfaceHolder h, int f, int w, int hh) {}
    public void surfaceDestroyed(SurfaceHolder h) { stop = true; try { th.join(500); } catch (Throwable t) {} }

    public boolean onTouchEvent(MotionEvent e) {
        int a = e.getActionMasked(), idx = e.getActionIndex(); float w = getWidth();
        if (title) { if (a == MotionEvent.ACTION_DOWN) { title = false; act.startMusic(); Native.restart(); } return true; }
        if (a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_POINTER_DOWN) {
            int id = e.getPointerId(idx); float x = e.getX(idx), y = e.getY(idx);
            if (jumpR.contains(x, y)) { jumpId = id; jumpHeld = true; jumpPress = true; }
            else if (runR.contains(x, y)) { runId = id; runH = true; }
            else if (x < w * 0.45f && joyId < 0) { joyId = id; joyX0 = joyX = x; joyY0 = joyY = y; }
            else if (lookId < 0) { lookId = id; lkX = x; lkY = y; }
            if (Native.won() != 0 && jumpId != id) Native.restart();
        } else if (a == MotionEvent.ACTION_MOVE) {
            for (int i = 0; i < e.getPointerCount(); i++) {
                int id = e.getPointerId(i);
                if (id == joyId) { joyX = e.getX(i); joyY = e.getY(i); }
                else if (id == lookId) { dyaw += (e.getX(i) - lkX) * 0.006f; dpitch += (e.getY(i) - lkY) * 0.004f; lkX = e.getX(i); lkY = e.getY(i); }
            }
        } else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_POINTER_UP || a == MotionEvent.ACTION_CANCEL) {
            int id = e.getPointerId(idx);
            if (a == MotionEvent.ACTION_CANCEL || a == MotionEvent.ACTION_UP) { joyId = lookId = jumpId = runId = -1; jumpHeld = runH = false; }
            if (id == joyId) joyId = -1; if (id == lookId) lookId = -1;
            if (id == jumpId) { jumpId = -1; jumpHeld = false; } if (id == runId) { runId = -1; runH = false; }
        }
        return true;
    }

    public void run() {
        long last = System.nanoTime(); int[] out = new int[W * H];
        while (!stop) {
            if (!running || sh == null) { try { Thread.sleep(50); } catch (Throwable t) {} last = System.nanoTime(); continue; }
            long now = System.nanoTime(); float dt = (now - last) / 1e9f; last = now;
            float jx = 0, jy = 0;
            if (joyId >= 0) { float dx = joyX - joyX0, dy = joyY - joyY0, r = 120f, l = (float) Math.hypot(dx, dy); if (l > r) { dx *= r / l; dy *= r / l; joyX0 = joyX - dx; joyY0 = joyY - dy; l = r; } jx = dx / r; jy = dy / r; }
            boolean jp = jumpPress; jumpPress = false;
            float dy2 = dyaw, dp = dpitch; dyaw = 0; dpitch = 0;
            Native.frame(dt, jx, -jy, jp, jumpHeld, runH || (Math.hypot(jx, jy) > 0.95), dy2, dp, title, out);
            // sonidos
            if (!title) {
                int g = Native.gems(), d = Native.deaths(), w = Native.won(); float vy = Native.vy();
                if (g > lastGems) play(gemSnd); if (d > lastDeaths) play(deadSnd); if (w != 0 && lastWon == 0) play(winSnd);
                if (vy > 5f && lastVy < 2f) play(jumpSnd);
                lastGems = g; lastDeaths = d; lastWon = w; lastVy = vy;
            }
            bmp.setPixels(out, 0, W, 0, 0, W, H);
            Canvas c = null;
            try {
                c = sh.lockCanvas(); if (c == null) continue;
                int cw = c.getWidth(), ch = c.getHeight(); float sc = Math.min(cw / 4f, ch / 3f); float vw = sc * 4, vh = sc * 3, ox = (cw - vw) / 2, oy = (ch - vh) / 2;
                c.drawColor(Color.BLACK);
                c.drawBitmap(bmp, null, new RectF(ox, oy, ox + vw, oy + vh), paint);
                txt.setTextSize(ch * 0.05f);
                if (title) {
                    float tw = Math.min(vw * 0.8f, titleBmp.getWidth() * 3f), th2 = tw * titleBmp.getHeight() / titleBmp.getWidth();
                    c.drawBitmap(titleBmp, null, new RectF(cw / 2f - tw / 2, oy + vh * 0.05f, cw / 2f + tw / 2, oy + vh * 0.05f + th2), null);
                    if ((now / 500000000L) % 2 == 0) { txt.setTextAlign(Paint.Align.CENTER); c.drawText("TOCA PARA JUGAR", cw / 2f, oy + vh * 0.92f, txt); }
                } else {
                    txt.setTextAlign(Paint.Align.LEFT);
                    c.drawText("Gemas " + Native.gems() + "/" + Native.total() + "   Altura " + Native.height() + "m", ox + 16, oy + ch * 0.07f, txt);
                    float R = ch * 0.11f; jumpR.set(cw - R * 2.6f, ch - R * 2.7f, cw - R * 0.6f, ch - R * 0.7f); runR.set(cw - R * 4.8f, ch - R * 1.9f, cw - R * 2.8f, ch - R * 0.3f);
                    Paint p = new Paint(); p.setAntiAlias(true); p.setColor(0x55FFFFFF); c.drawOval(jumpR, p); c.drawOval(runR, p);
                    p.setColor(0xFFFFFFFF); p.setTextSize(ch * 0.04f); p.setTextAlign(Paint.Align.CENTER);
                    c.drawText("SALTO", jumpR.centerX(), jumpR.centerY() + 10, p); c.drawText("CORRER", runR.centerX(), runR.centerY() + 10, p);
                    if (joyId >= 0) { p.setColor(0x44FFFFFF); c.drawCircle(joyX0, joyY0, 120, p); p.setColor(0x88FFFFFF); c.drawCircle(joyX, joyY, 45, p); }
                    if (Native.won() != 0) { txt.setTextAlign(Paint.Align.CENTER); txt.setTextSize(ch * 0.09f); c.drawText("¡LO CONSEGUISTE!  (toca para reiniciar)", cw / 2f, ch / 2f, txt); }
                }
            } catch (Throwable t) {} finally { if (c != null) try { sh.unlockCanvasAndPost(c); } catch (Throwable t) {} }
            try { Thread.sleep(8); } catch (Throwable t) {}
        }
    }
}
