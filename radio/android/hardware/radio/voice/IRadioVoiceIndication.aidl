package android.hardware.radio.voice;

interface IRadioVoiceIndication {
  oneway void callRing(in android.hardware.radio.RadioIndicationType type, in boolean isGsm, in android.hardware.radio.voice.CdmaSignalInfoRecord record);
  oneway void callStateChanged(in android.hardware.radio.RadioIndicationType type);
  oneway void cdmaCallWaiting(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.CdmaCallWaiting callWaitingRecord);
  oneway void cdmaInfoRec(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.CdmaInformationRecord[] records);
  oneway void cdmaOtaProvisionStatus(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.CdmaOtaProvisionStatus status);
  oneway void currentEmergencyNumberList(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.EmergencyNumber[] emergencyNumberList);
  oneway void enterEmergencyCallbackMode(in android.hardware.radio.RadioIndicationType type);
  oneway void exitEmergencyCallbackMode(in android.hardware.radio.RadioIndicationType type);
  oneway void indicateRingbackTone(in android.hardware.radio.RadioIndicationType type, in boolean start);
  oneway void onSupplementaryServiceIndication(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.StkCcUnsolSsResult ss);
  oneway void onUssd(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.UssdModeType modeType, in @utf8InCpp String msg);
  oneway void resendIncallMute(in android.hardware.radio.RadioIndicationType type);
  oneway void srvccStateNotify(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.voice.SrvccState state);
  oneway void stkCallControlAlphaNotify(in android.hardware.radio.RadioIndicationType type, in @utf8InCpp String alpha);
  oneway void stkCallSetup(in android.hardware.radio.RadioIndicationType type, in long timeout);
}
