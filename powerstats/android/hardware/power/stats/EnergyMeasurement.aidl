package android.hardware.power.stats;

parcelable EnergyMeasurement {
    int id;
    long timestampMs;
    long durationMs;
    long energyUWs;
}
