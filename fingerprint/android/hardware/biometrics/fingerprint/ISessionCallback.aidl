package android.hardware.biometrics.fingerprint;

import android.hardware.biometrics.fingerprint.AcquiredInfo;
import android.hardware.biometrics.fingerprint.Error;
import android.hardware.keymaster.HardwareAuthToken;

@VintfStability
interface ISessionCallback {
    void onChallengeGenerated(in long challenge);
    void onChallengeRevoked(in long challenge);
    void onAcquired(in AcquiredInfo info, in int vendorCode);
    void onError(in Error error, in int vendorCode);
    void onEnrollmentProgress(in int enrollmentId, int remaining);
    void onAuthenticationSucceeded(in int enrollmentId, in HardwareAuthToken hat);
    void onAuthenticationFailed();
    void onLockoutTimed(in long durationMillis);
    void onLockoutPermanent();
    void onLockoutCleared();
    void onInteractionDetected();
    void onEnrollmentsEnumerated(in int[] enrollmentIds);
    void onEnrollmentsRemoved(in int[] enrollmentIds);
    void onAuthenticatorIdRetrieved(in long authenticatorId);
    void onAuthenticatorIdInvalidated(in long newAuthenticatorId);
    void onSessionClosed();
}
