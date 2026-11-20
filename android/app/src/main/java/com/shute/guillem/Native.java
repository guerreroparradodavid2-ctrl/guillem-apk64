package com.shute.guillem;
public class Native {
    static { System.loadLibrary("guillem"); }
    public static native void init();
    public static native void restart();
    public static native void frame(float dt, float mx, float mz, boolean jumpPressed, boolean jumpHeld,
                                    boolean run, float dyaw, float dpitch, boolean title, int[] out);
    public static native int gems(); public static native int total(); public static native int height();
    public static native int deaths(); public static native int won(); public static native float vy();
}
