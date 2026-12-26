package org.libsdl.app;

import android.content.Context;

/* TudoBem reads gamepads through Android's own input devices; SDL's direct access to USB and Bluetooth controllers
   (which would ask for extra permissions) is left out. Only the entry points that SDL registers remain. */
public class HIDDeviceManager {
    public static HIDDeviceManager acquire(Context context) { return null; }
    public static void release(HIDDeviceManager manager) { }
    public void setFrozen(boolean frozen) { }

    private native void HIDDeviceRegisterCallback();
    private native void HIDDeviceReleaseCallback();
    native void HIDDeviceConnected(int deviceID, String identifier, int vendorId, int productId, String serial_number, int release_number, String manufacturer_string, String product_string, int interface_number, int interface_class, int interface_subclass, int interface_protocol, boolean bBluetooth);
    native void HIDDeviceOpenPending(int deviceID);
    native void HIDDeviceOpenResult(int deviceID, boolean opened);
    native void HIDDeviceDisconnected(int deviceID);
    native void HIDDeviceInputReport(int deviceID, byte[] report);
    native void HIDDeviceReportResponse(int deviceID, byte[] report);
}
