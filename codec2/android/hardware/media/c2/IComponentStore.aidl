package android.hardware.media.c2;


interface IComponentStore {
    void copyBuffer(in android.hardware.media.c2.Buffer src, in android.hardware.media.c2.Buffer dst);
    android.hardware.media.c2.IComponent createComponent(in @utf8InCpp String name, in android.hardware.media.c2.IComponentListener listener, in android.hardware.media.bufferpool2.IClientManager pool);
    android.hardware.media.c2.IComponentInterface createInterface(in @utf8InCpp String name);
    android.hardware.media.c2.IConfigurable getConfigurable();
    android.hardware.media.bufferpool2.IClientManager getPoolClientManager();
    android.hardware.media.c2.StructDescriptor[] getStructDescriptors(in int[] indices);
    android.hardware.media.c2.IComponentStoreComponentTraits[] listComponents();
    android.hardware.media.c2.IInputSurface createInputSurface();
}
