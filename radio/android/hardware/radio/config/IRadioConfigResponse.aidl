package android.hardware.radio.config;

interface IRadioConfigResponse {
  oneway void getHalDeviceCapabilitiesResponse(in android.hardware.radio.RadioResponseInfo info, in boolean modemReducedFeatureSet1);
  oneway void getNumOfLiveModemsResponse(in android.hardware.radio.RadioResponseInfo info, in byte numOfLiveModems);
  oneway void getPhoneCapabilityResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.config.PhoneCapability phoneCapability);
  oneway void getSimSlotsStatusResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.config.SimSlotStatus[] slotStatus);
  oneway void setNumOfLiveModemsResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setPreferredDataModemResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setSimSlotsMappingResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void getSimultaneousCallingSupportResponse(in android.hardware.radio.RadioResponseInfo info, in int[] enabledLogicalSlots);
}
