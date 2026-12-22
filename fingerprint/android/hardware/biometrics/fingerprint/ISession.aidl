package android.hardware.biometrics.fingerprint;

import android.hardware.biometrics.common.ICancellationSignal;
import android.hardware.biometrics.fingerprint.PointerContext;
import android.hardware.keymaster.HardwareAuthToken;

interface ISession {
    void generateChallenge();
    void revokeChallenge(in long challenge);
    ICancellationSignal enroll(in HardwareAuthToken hat);
    ICancellationSignal authenticate(in long operationId);
    ICancellationSignal detectInteraction();
    void enumerateEnrollments();
    void removeEnrollments(in int[] enrollmentIds);
    void getAuthenticatorId();
    void invalidateAuthenticatorId();
    void resetLockout(in HardwareAuthToken hat);
    void close();
    void onPointerDown(in int pointerId, in int x, in int y, in float minor, in float major);
    void onPointerUp(in int pointerId);
    void onUiReady();
    void authenticateWithContext();
    void enrollWithContext();
    void detectInteractionWithContext();
    void onPointerDownWithContext(in PointerContext context);
    void onPointerUpWithContext(in PointerContext context);
}
