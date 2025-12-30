#ifndef __USB_MOUSE_HOST_H__
#define __USB_MOUSE_HOST_H__

#include <libusb-1.0/libusb.h>
#include <stdbool.h>

#include "usb_device_find.h"

#if defined(__cplusplus)
extern "C"
{
#endif
    typedef struct
    {
        libusb_context *ctx;
        libusb_device **devs;
        UsbDeviceID_list_t dev_list;
        libusb_device_handle *handle;
        uint8_t endpoint_addr;
        int max_packet_size;
    } UsbMouse_Info_t;

    typedef struct
    {
        uint8_t buttons;
        int8_t x_move;
        int8_t y_move;
        int8_t wheel_move;
    } mouse_data;

    bool UsbMouse_Init(UsbMouse_Info_t *info);
    int  UsbMouse_Find(UsbMouse_Info_t *info);
    bool UsbMouse_Start(UsbMouse_Info_t *info, int interface_index);
    bool UsbMouse_GetStatus(UsbMouse_Info_t *info, mouse_data *data);
    void UsbMouse_Exit(UsbMouse_Info_t *info);

#if defined(__cplusplus)
}
#endif

#endif // !__USB_MOUSE_HOST_H__