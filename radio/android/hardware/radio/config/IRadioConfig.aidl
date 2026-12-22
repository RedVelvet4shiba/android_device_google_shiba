package android.hardware.radio.config;

interface IRadioConfig {
  oneway void getHalDeviceCapabilities(in int serial);
  oneway void getNumOfLiveModems(in int serial);
  oneway void getPhoneCapability(in int serial);
  oneway void getSimSlotsStatus(in int serial);
  oneway void setNumOfLiveModems(in int serial, in byte numOfLiveModems);
  oneway void setPreferredDataModem(in int serial, in byte modemId);
  oneway void setResponseFunctions(in android.hardware.radio.config.IRadioConfigResponse radioConfigResponse, in android.hardware.radio.config.IRadioConfigIndication radioConfigIndication);
  oneway void setSimSlotsMapping(in int serial, in android.hardware.radio.config.SlotPortMapping[] slotMap);
  oneway void getSimultaneousCallingSupport(in int serial);
}
