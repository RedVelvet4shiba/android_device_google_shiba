package android.hardware.drm;

interface IDrmPluginListener {
    oneway void onEvent(in int eventType, in byte[] sessionId, in byte[] data);
    oneway void onExpirationUpdate(in byte[] sessionId, in long expiryTimeInMS);
    oneway void onKeysChange(in byte[] sessionId, in android.hardware.drm.KeyStatus[] keyStatusList, in boolean hasNewUsableKey);
    oneway void onSessionLostState(in byte[] sessionId);
}
