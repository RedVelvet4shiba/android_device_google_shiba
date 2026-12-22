package android.hardware.drm;

interface IDrmFactory {
    android.hardware.drm.IDrmPlugin createDrmPlugin(in android.hardware.drm.Uuid uuid, in @utf8InCpp String appPackageName);
    android.hardware.drm.ICryptoPlugin createCryptoPlugin(in android.hardware.drm.Uuid uuid, in byte[] initData);
    android.hardware.drm.CryptoSchemes getSupportedCryptoSchemes();
}
