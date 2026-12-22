package android.hardware.biometrics.fingerprint;

@VintfStability
@Backing(type="byte")
enum Error {
    UNKNOWN,
    HW_UNAVAILABLE,
    UNABLE_TO_PROCESS,
    TIMEOUT,
    NO_SPACE,
    CANCELED,
    UNABLE_TO_REMOVE,
    VENDOR,
    BAD_CALIBRATION,
    POWER_PRESS,
}
