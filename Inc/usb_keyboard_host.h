#ifndef __USB_KEYBOARD_HOST_H__
#define __USB_KEYBOARD_HOST_H__

#include <libusb-1.0/libusb.h>

#include "usb_device_find.h"

#if defined(__cplusplus)
extern "C"
{
#endif
    typedef struct
    {
        libusb_context *ctx;
        libusb_device **devs;        // 原 devs
        UsbDeviceID_list_t dev_list;
        libusb_device_handle *handle;
        uint8_t endpoint_addr;
        int max_packet_size;
    } UsbKeyboard_Info_t;

    bool UsbKeyboard_Init(UsbKeyboard_Info_t *info);
    int  UsbKeyboard_Find(UsbKeyboard_Info_t *info);
    bool UsbKeyboard_Start(UsbKeyboard_Info_t *info, int interface_index);
    int  UsbKeyboard_GetChar(UsbKeyboard_Info_t *info, char *buff, int buff_length, char *res);
    void UsbKeyboard_Exit(UsbKeyboard_Info_t *info);

#if defined(__cplusplus)
}
#endif

#endif // !__USB_KEYBOARD_HOST_H__
