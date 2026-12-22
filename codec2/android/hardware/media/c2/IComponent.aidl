package android.hardware.media.c2;


interface IComponent {
    android.hardware.common.NativeHandle configureVideoTunnel(in int avSyncHwId);
    android.hardware.media.c2.IComponentBlockPool createBlockPool(in android.hardware.media.c2.IComponentBlockPoolAllocator allocator);
    void destroyBlockPool(in long blockPoolId);
    void drain(in boolean withEos);
    android.hardware.media.c2.WorkBundle flush();
    android.hardware.media.c2.IComponentInterface getInterface();
    void queue(in android.hardware.media.c2.WorkBundle workBundle);
    void release();
    void reset();
    void start();
    void stop();
    android.hardware.media.c2.IInputSurfaceConnection connectToInputSurface(in android.hardware.media.c2.IInputSurface inputSurface);
    android.hardware.media.c2.IInputSink asInputSink();
}
