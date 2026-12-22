package android.hardware.radio.modem;

interface IRadioModemResponse {
  oneway void acknowledgeRequest(in int serial);
  oneway void enableModemResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void getBasebandVersionResponse(in android.hardware.radio.RadioResponseInfo info, in @utf8InCpp String version);
  oneway void getDeviceIdentityResponse(in android.hardware.radio.RadioResponseInfo info, in @utf8InCpp String imei, in @utf8InCpp String imeisv, in @utf8InCpp String esn, in @utf8InCpp String meid);
  oneway void getHardwareConfigResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.modem.HardwareConfig[] config);
  oneway void getModemActivityInfoResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.modem.ActivityStatsInfo activityInfo);
  oneway void getModemStackStatusResponse(in android.hardware.radio.RadioResponseInfo info, in boolean isEnabled);
  oneway void getRadioCapabilityResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.modem.RadioCapability rc);
  oneway void nvReadItemResponse(in android.hardware.radio.RadioResponseInfo info, in @utf8InCpp String result);
  oneway void nvResetConfigResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void nvWriteCdmaPrlResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void nvWriteItemResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void requestShutdownResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void sendDeviceStateResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setRadioCapabilityResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.modem.RadioCapability rc);
  oneway void setRadioPowerResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void getImeiResponse(in android.hardware.radio.RadioResponseInfo responseInfo, in @nullable android.hardware.radio.modem.ImeiInfo imeiInfo);
}
