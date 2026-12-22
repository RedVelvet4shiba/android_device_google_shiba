package android.hardware.radio.network;

parcelable RegStateResult {
  android.hardware.radio.network.RegState regState;
  android.hardware.radio.RadioTechnology rat;
  android.hardware.radio.network.RegistrationFailCause reasonForDenial;
  android.hardware.radio.network.CellIdentity cellIdentity;
  @utf8InCpp String registeredPlmn;
  android.hardware.radio.network.AccessTechnologySpecificInfo accessTechnologySpecificInfo;
}
