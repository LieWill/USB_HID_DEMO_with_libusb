#include "usb_device_find.h"
#include "util_log.h"

static bool isDevice(struct libusb_interface_descriptor *inter_des, UsbDevice_Type_t type)
{
    if (inter_des->bInterfaceClass == type.bInterfaceClass &&
        inter_des->bInterfaceSubClass == type.bInterfaceSubClass &&
        inter_des->bInterfaceProtocol == type.bInterfaceProtocol)
        return true;
    else
        return false;
}

void UsbDevice_Init(UsbDeviceID_list_t *id_list, UsbDevice_Type_t type)
{
    if (id_list == NULL)
    {
        LOG_E("初始化UsbDeviceID_list_t失败，参数无效\n");
        return;
    }
    id_list->types = type;
    id_list->count = 0;
    id_list->capcity = 4;
    id_list->device_ids = malloc(sizeof(UsbDeviceID_t) * id_list->capcity);
    if (id_list->device_ids == NULL)
    {
        LOG_E("初始化UsbDeviceID_list_t失败，内存分配错误\n");
        id_list->capcity = 0;  // 【修复】内存分配失败时设置 capacity=0，避免后续越界访问
        return;
    }
}

ssize_t UsbDevice_Find(libusb_device **devs, UsbDeviceID_list_t *id_list)
{
    // 初始化id_list
    if (id_list == NULL)
    {
        LOG_E("初始化UsbDeviceID_list_t失败，参数无效\n");
        return 0;
    }
    // 【修复】检查设备数组是否已正确初始化
    if (id_list->device_ids == NULL || id_list->capcity == 0)
    {
        LOG_E("设备列表未正确初始化\n");
        return 0;
    }
    id_list->count = 0;
    // 遍历设备列表
    for (ssize_t i = 0; devs[i] != NULL; i++)
    {
        struct libusb_device_descriptor desc;
        struct libusb_config_descriptor *config = NULL;
        if (libusb_get_device_descriptor(devs[i], &desc) < 0) // 获取设备描述符
            continue;
        if (libusb_get_active_config_descriptor(devs[i], &config) < 0) // 简单检查设备是否可用
        {
            libusb_get_config_descriptor(devs[i], 0, &config);
        }
        if (config == NULL)
            continue;
        for (int j = 0; j < config->bNumInterfaces; j++)
        {
            struct libusb_interface_descriptor *inter_des = &config->interface[j].altsetting[0];
            if (isDevice(inter_des, id_list->types))
            {
                LOG_D("找到设备: VID=0x%04x, PID=0x%04x\n", desc.idVendor, desc.idProduct);
                // 【修复】在写入任何数据之前先检查并扩展容量，避免越界写入
                if (id_list->count >= id_list->capcity)
                {
                    ssize_t new_capacity = id_list->capcity * 2;
                    UsbDeviceID_t *new_ids = realloc(id_list->device_ids, sizeof(UsbDeviceID_t) * new_capacity);
                    if (new_ids == NULL)
                    {
                        LOG_E("扩展UsbDeviceID_list_t失败，内存分配错误\n");
                        libusb_free_config_descriptor(config);
                        return id_list->count;  // 【修复】返回已找到的设备数量，而非 break
                    }
                    id_list->device_ids = new_ids;
                    id_list->capcity = new_capacity;
                }
                // 添加设备ID到列表
                id_list->device_ids[id_list->count].interface_num = inter_des->bInterfaceNumber;
                id_list->device_ids[id_list->count].vendor_id = desc.idVendor;
                id_list->device_ids[id_list->count].product_id = desc.idProduct;
                id_list->device_ids[id_list->count].endpoint_list = malloc(sizeof(struct libusb_endpoint_descriptor) * inter_des->bNumEndpoints);
                if (id_list->device_ids[id_list->count].endpoint_list == NULL)
                {
                    LOG_E("分配端点列表内存失败\n");
                    // 【修复】跳过当前设备继续处理下一个，而非直接 break 导致资源泄漏
                    continue;
                }
                memcpy(id_list->device_ids[id_list->count].endpoint_list, inter_des->endpoint, sizeof(struct libusb_endpoint_descriptor) * inter_des->bNumEndpoints);
                id_list->device_ids[id_list->count].endpoint_count = inter_des->bNumEndpoints;
                id_list->count++;
            }
        }
        libusb_free_config_descriptor(config);
    }
    return id_list->count;
}

bool UsbDevice_Free(UsbDeviceID_list_t *id_list)
{
    if (id_list == NULL)
        return false;
    // 【修复】检查 device_ids 是否已分配，避免访问空指针
    if (id_list->device_ids != NULL)
    {
        for(ssize_t i = 0; i < id_list->count; i++)
        {
            if (id_list->device_ids[i].endpoint_list != NULL)
            {
                free(id_list->device_ids[i].endpoint_list);
                id_list->device_ids[i].endpoint_list = NULL;
            }
        }
        free(id_list->device_ids);
        id_list->device_ids = NULL;
    }
    id_list->count = 0;
    id_list->capcity = 0;
    return true;
}