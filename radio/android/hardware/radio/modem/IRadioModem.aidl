package android.hardware.radio.modem;

interface IRadioModem {
  oneway void enableModem(in int serial, in boolean on);
  oneway void getBasebandVersion(in int serial);
  oneway void getDeviceIdentity(in int serial);
  oneway void getHardwareConfig(in int serial);
  oneway void getModemActivityInfo(in int serial);
  oneway void getModemStackStatus(in int serial);
  oneway void getRadioCapability(in int serial);
  oneway void nvReadItem(in int serial, in android.hardware.radio.modem.NvItem itemId);
  oneway void nvResetConfig(in int serial, in android.hardware.radio.modem.ResetNvType resetType);
  oneway void nvWriteCdmaPrl(in int serial, in byte[] prl);
  oneway void nvWriteItem(in int serial, in android.hardware.radio.modem.NvWriteItem item);
  oneway void requestShutdown(in int serial);
  oneway void responseAcknowledgement();
  oneway void sendDeviceState(in int serial, in android.hardware.radio.modem.DeviceStateType deviceStateType, in boolean state);
  oneway void setRadioCapability(in int serial, in android.hardware.radio.modem.RadioCapability rc);
  oneway void setRadioPower(in int serial, in boolean powerOn, in boolean forEmergencyCall, in boolean preferredForEmergencyCall);
  oneway void setResponseFunctions(in android.hardware.radio.modem.IRadioModemResponse radioModemResponse, in android.hardware.radio.modem.IRadioModemIndication radioModemIndication);
  oneway void getImei(in int serial);
}
