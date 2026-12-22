package android.hardware.radio.data;

interface IRadioDataResponse {
  oneway void acknowledgeRequest(in int serial);
  oneway void allocatePduSessionIdResponse(in android.hardware.radio.RadioResponseInfo info, in int id);
  oneway void cancelHandoverResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void deactivateDataCallResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void getDataCallListResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.data.SetupDataCallResult[] dcResponse);
  oneway void getSlicingConfigResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.data.SlicingConfig slicingConfig);
  oneway void releasePduSessionIdResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setDataAllowedResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setDataProfileResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setDataThrottlingResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setInitialAttachApnResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void setupDataCallResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.data.SetupDataCallResult dcResponse);
  oneway void startHandoverResponse(in android.hardware.radio.RadioResponseInfo info);
  oneway void startKeepaliveResponse(in android.hardware.radio.RadioResponseInfo info, in android.hardware.radio.data.KeepaliveStatus status);
  oneway void stopKeepaliveResponse(in android.hardware.radio.RadioResponseInfo info);
}
