package android.hardware.biometrics.fingerprint;

@VintfStability
@Backing(type="byte")
enum AcquiredInfo {
    UNKNOWN,
    GOOD,
    PARTIAL,
    INSUFFICIENT,
    SENSOR_DIRTY,
    TOO_SLOW,
    TOO_FAST,
    VENDOR,
    START,
    TOO_DARK,
    TOO_BRIGHT,
    IMMOBILE,
    RETRYING_CAPTURE,
    LIFT_TOO_SOON,
    POWER_PRESS,
}
