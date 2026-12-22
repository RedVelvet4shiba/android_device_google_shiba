# android_device_google_shiba

> [!NOTE]
> This could most likely be ported to husky too, but I do not have a device to test on, if you'd like to take the challenge, feel free to fork this DT and the patches and port it!

LineageOS 18.1 (Android 11/R) for the Google Pixel 8 (shiba), running on the stock Android 17/C vendor, kernel and boot images.

This is done by introducing system-side bridges that translate the Android 11/R HIDL framework to the vendor's AIDL HALs.

**This has only been tested with firmware from CP4A.261205.008.B2, it is recommended to flash that version before installing this ROM.**

### Synchronize with LineageOS 18.1

```
# Clone LineageOS 18.1 from their official repositories.
repo init -u https://github.com/LineageOS/android.git -b lineage-18.1

# Add the device tree at device/google/shiba and the shiba-patches repository at shiba-patches.
mkdir -p .repo/local_manifests

cat > .repo/local_manifests/shiba.xml << EOF
<?xml version="1.0" encoding="UTF-8"?>
<manifest>
  <remote name="RedVelvet4shiba" fetch="https://github.com/RedVelvet4shiba" />
  <project path="device/google/shiba" name="android_device_google_shiba" remote="RedVelvet4shiba" revision="lineage-18.1" />
  <project path="shiba-patches" name="shiba-patches" remote="RedVelvet4shiba" revision="lineage-18.1" />
</manifest>
EOF

# Sync the repositories.
repo sync

# Then apply the patches used to make Android 11 run on the Google Pixel 8 (shiba).
shiba-patches/shiba-patches/apply.sh .
```

### Build with LineageOS 18.1

```
# Get your build environment ready.
source build/envsetup.sh

# Pick the build target for this session, in this case, it'd be lineage_shiba-userdebug.
lunch lineage_shiba-userdebug

# Build Android, its required images and Lineage Recovery.
m systemimage systemextimage productimage recoveryimage
```
