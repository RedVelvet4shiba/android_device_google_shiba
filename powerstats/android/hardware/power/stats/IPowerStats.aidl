package android.hardware.power.stats;

interface IPowerStats {
    android.hardware.power.stats.PowerEntity[] getPowerEntityInfo();
    android.hardware.power.stats.StateResidencyResult[] getStateResidency(in int[] powerEntityIds);
    int[] getEnergyConsumerInfo();
    int[] getEnergyConsumed(in int[] energyConsumerIds);
    android.hardware.power.stats.Channel[] getEnergyMeterInfo();
    android.hardware.power.stats.EnergyMeasurement[] readEnergyMeter(in int[] channelIds);
}
