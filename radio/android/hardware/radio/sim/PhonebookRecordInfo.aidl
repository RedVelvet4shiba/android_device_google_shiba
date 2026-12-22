package android.hardware.radio.sim;

parcelable PhonebookRecordInfo {
  int recordId;
  @utf8InCpp String name;
  @utf8InCpp String number;
  @utf8InCpp String[] emails;
  @utf8InCpp String[] additionalNumbers;
}
