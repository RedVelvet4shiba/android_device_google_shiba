package android.hardware.media.c2;

interface IComponentListener {
    oneway void onError(in android.hardware.media.c2.Status status, in int errorCode);
    oneway void onFramesRendered(in android.hardware.media.c2.IComponentListenerRenderedFrame[] renderedFrames);
    oneway void onInputBuffersReleased(in android.hardware.media.c2.IComponentListenerInputBuffer[] inputBuffers);
    oneway void onTripped(in android.hardware.media.c2.SettingResult[] settingResults);
    oneway void onWorkDone(in android.hardware.media.c2.WorkBundle workBundle);
}
