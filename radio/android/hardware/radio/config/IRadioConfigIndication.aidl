package android.hardware.radio.config;

interface IRadioConfigIndication {
  oneway void simSlotsStatusChanged(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.config.SimSlotStatus[] slotStatus);
  oneway void onSimultaneousCallingSupportChanged(in int[] enabledLogicalSlots);
}
