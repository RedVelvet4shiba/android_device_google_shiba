package android.hardware.media.bufferpool2;

interface IClientManager {
    android.hardware.media.bufferpool2.IClientManagerRegistration registerSender(in android.hardware.media.bufferpool2.IAccessor bufferPool);
    android.hardware.media.bufferpool2.IClientManagerRegistration registerPassiveSender(in android.hardware.media.bufferpool2.IAccessor bufferPool);
}
