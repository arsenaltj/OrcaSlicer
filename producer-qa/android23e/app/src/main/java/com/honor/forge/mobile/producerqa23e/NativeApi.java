package com.honor.forge.mobile.producerqa23e;

/** Seven public C ABI functions are resolved only from the SHA-checked absolute SDK handle. */
public final class NativeApi {
    private NativeApi() {}
    public static native byte[] load(byte[] absoluteSdkPath);
    public static native byte[] info(int which);
    public static native long create(byte[] workspace);
    public static native byte[][] execute(long handle,byte[] request);
    public static native void cancel(long handle);
    public static native void destroy(long handle);
}
