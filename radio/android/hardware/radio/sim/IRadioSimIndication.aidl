package android.hardware.radio.sim;

interface IRadioSimIndication {
  oneway void carrierInfoForImsiEncryption(in android.hardware.radio.RadioIndicationType info);
  oneway void cdmaSubscriptionSourceChanged(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.sim.CdmaSubscriptionSource cdmaSource);
  oneway void simPhonebookChanged(in android.hardware.radio.RadioIndicationType type);
  oneway void simPhonebookRecordsReceived(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.sim.PbReceivedStatus status, in android.hardware.radio.sim.PhonebookRecordInfo[] records);
  oneway void simRefresh(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.sim.SimRefreshResult refreshResult);
  oneway void simStatusChanged(in android.hardware.radio.RadioIndicationType type);
  oneway void stkEventNotify(in android.hardware.radio.RadioIndicationType type, in @utf8InCpp String cmd);
  oneway void stkProactiveCommand(in android.hardware.radio.RadioIndicationType type, in @utf8InCpp String cmd);
  oneway void stkSessionEnd(in android.hardware.radio.RadioIndicationType type);
  oneway void subscriptionStatusChanged(in android.hardware.radio.RadioIndicationType type, in boolean activate);
  oneway void uiccApplicationsEnablementChanged(in android.hardware.radio.RadioIndicationType type, in boolean enabled);
}
