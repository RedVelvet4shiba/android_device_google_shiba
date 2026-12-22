package android.hardware.radio.modem;

interface IRadioModemIndication {
  oneway void hardwareConfigChanged(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.modem.HardwareConfig[] configs);
  oneway void modemReset(in android.hardware.radio.RadioIndicationType type, in @utf8InCpp String reason);
  oneway void radioCapabilityIndication(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.modem.RadioCapability rc);
  oneway void radioStateChanged(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.modem.RadioState radioState);
  oneway void rilConnected(in android.hardware.radio.RadioIndicationType type);
  oneway void onImeiMappingChanged(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.modem.ImeiInfo imeiInfo);
}
