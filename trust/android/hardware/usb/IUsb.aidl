package android.hardware.usb;

interface IUsb {
    oneway void enableContaminantPresenceDetection(in String portName, boolean enable, long transactionId);
    oneway void enableUsbData(in String portName, boolean enable, long transactionId);
}
