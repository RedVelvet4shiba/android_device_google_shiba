package android.hardware.power.stats;

parcelable PowerEntity {
    int id;
    String name;
    android.hardware.power.stats.State[] states;
}
