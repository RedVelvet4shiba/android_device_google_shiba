package android.hardware.power.stats;

parcelable StateResidency {
    int id;
    long totalTimeInStateMs;
    long totalStateEntryCount;
    long lastEntryTimestampMs;
}
