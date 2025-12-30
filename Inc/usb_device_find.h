#ifndef USB_DEVICE_FIND_H
#define USB_DEVICE_FIND_H

#include <libusb-1.0/libusb.h>
#include <stdbool.h>

typedef struct {
    uint16_t vendor_id;
    uint16_t product_id;
    uint8_t interface_num; // 接口号
    struct libusb_endpoint_descriptor *endpoint_list; // 端点列表
    uint8_t endpoint_count; // 端点数量
} UsbDeviceID_t;

typedef struct{
    uint8_t bInterfaceClass; // USB接口类
    uint8_t bInterfaceSubClass; // USB接口子类
    uint8_t bInterfaceProtocol; // USB接口协议类型
} UsbDevice_Type_t;

typedef struct {
    UsbDeviceID_t *device_ids;
    UsbDevice_Type_t types;
    ssize_t count;   // 设备ID数量
    ssize_t capcity; // 设备ID容量
} UsbDeviceID_list_t;

void UsbDevice_Init(UsbDeviceID_list_t *id_list, UsbDevice_Type_t type);
ssize_t UsbDevice_Find(libusb_device **devs, UsbDeviceID_list_t *id_list);
bool UsbDevice_Free(UsbDeviceID_list_t *id_list);

#endif // USB_DEVICE_FIND_H