package android.hardware.drm;

interface ICryptoPlugin {
    int decrypt(in android.hardware.drm.DecryptArgs args);
    android.hardware.drm.LogMessage[] getLogMessages();
    void notifyResolution(in int width, in int height);
    boolean requiresSecureDecoderComponent(in @utf8InCpp String mime);
    void setMediaDrmSession(in byte[] sessionId);
    void setSharedBufferBase(in android.hardware.drm.SharedBuffer base);
    android.hardware.drm.KeyHandleResult getKeyHandle(in byte[] keyId, in int mode);
}
