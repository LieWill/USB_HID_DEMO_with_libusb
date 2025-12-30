#include "usb_keyboard_host.h"
#include <stdio.h>
#include <ctype.h>
#include "usb_keyboard_map.h"
#include "util_log.h"

// 定义我们要寻找的特征
#define HID_CLASS 0x03         // 大类
#define HID_SUBCLASS_BOOT 0x01 // 子类
#define HID_PROTOCOL_KEYBOARD 0x01

// 解析并打印
static char process_keypress(unsigned char *current, unsigned char *last, int len)
{
    // 1. 获取 Shift 状态 (左 Shift 或 右 Shift)
    // Modifier Byte: Bit 1 (0x02) is Left Shift, Bit 5 (0x20) is Right Shift
    int is_shift = (current[0] & 0x02) || (current[0] & 0x20);

    // 2. 遍历 6 个按键槽位
    for (int i = 2; i < 8 && i < len; i++)
    {
        unsigned char key = current[i];

        // 跳过空键和越界键
        if (key == 0 || key >= HID_MAP_SIZE)
            continue;

        // 3. 去重：检查是否是新按下的
        bool is_new_press = true;
        for (int j = 2; j < 8 && j < len; j++)
        {
            if (last[j] == key)
            {
                is_new_press = false;
                break;
            }
        }

        // 4. 查表输出
        if (is_new_press)
        {
            char ascii_char;

            if (is_shift)
            {
                ascii_char = hid_map_shift[key];
            }
            else
            {
                ascii_char = hid_map_normal[key];
            }

            if (ascii_char > 0)
            {
                return ascii_char;
            }
            else
            {
                return 0;
            }
        }
    }
    return 0;
}

bool UsbKeyboard_Init(UsbKeyboard_Info_t *info)
{
    if (libusb_init(&info->ctx) < 0)
    {
        LOG_E("键盘初始化错误\n");
        return false;
    }
    info->handle = NULL;
    info->endpoint_addr = 0;
    info->max_packet_size = 8;
    return true;
}

int UsbKeyboard_Find(UsbKeyboard_Info_t *info)
{
    // 【修复】检查 libusb_get_device_list 返回值
    ssize_t cnt = libusb_get_device_list(info->ctx, &info->devs);
    if (cnt < 0)
    {
        LOG_E("获取USB设备列表失败: %s\n", libusb_error_name((int)cnt));
        return 0;
    }
    UsbDevice_Init(&info->dev_list, (UsbDevice_Type_t){0x03, 0x01, 0x01}); // HID类，Boot子类，键盘协议
    UsbDevice_Find(info->devs, &info->dev_list);
    LOG_I("总共找到 %d 个键盘设备\n", info->dev_list.count);
    libusb_free_device_list(info->devs, 1);
    info->devs = NULL;  // 【修复】释放后置空，避免悬挂指针
    return info->dev_list.count;
}

bool UsbKeyboard_Start(UsbKeyboard_Info_t *info, int interface_index)
{
    info->handle = libusb_open_device_with_vid_pid(info->ctx,\
        info->dev_list.device_ids[interface_index].vendor_id,\
        info->dev_list.device_ids[interface_index].product_id);
    if (info->handle == NULL)
    {
        LOG_E("目标打开失败, 目标设备id0x%04x:0x%04x\n", 
              info->dev_list.device_ids[interface_index].vendor_id,
              info->dev_list.device_ids[interface_index].product_id);
        return false;
    }

    for (int k = 0; k < info->dev_list.device_ids[interface_index].endpoint_count; k++)
    {
        const struct libusb_endpoint_descriptor *ep = &info->dev_list.device_ids[interface_index].endpoint_list[k];
        LOG_D("  端点 %d: 地址=0x%02x, 属性=0x%02x, 方向=%s, 类型=%s\n",
              k, ep->bEndpointAddress, ep->bmAttributes,
              (ep->bEndpointAddress & LIBUSB_ENDPOINT_DIR_MASK) == LIBUSB_ENDPOINT_IN ? "IN" : "OUT",
              (ep->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK) == LIBUSB_TRANSFER_TYPE_INTERRUPT ? "中断" : "其他");

        if ((ep->bEndpointAddress & LIBUSB_ENDPOINT_DIR_MASK) == LIBUSB_ENDPOINT_IN &&
            (ep->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK) == LIBUSB_TRANSFER_TYPE_INTERRUPT)
        {
            info->endpoint_addr = ep->bEndpointAddress;
            info->max_packet_size = ep->wMaxPacketSize;
            LOG_I("找到输入端点 0x%02x 最大包长: %d 字节\n", info->endpoint_addr, info->max_packet_size);
            break;
        }
    }

    // 分离内核驱动
    if (libusb_kernel_driver_active(info->handle, info->dev_list.device_ids[interface_index].interface_num) == 1)
    {
        LOG_I("分离内核驱动...\n");
        libusb_detach_kernel_driver(info->handle, info->dev_list.device_ids[interface_index].interface_num);
    }

    // 声明接口
    int r = libusb_claim_interface(info->handle, info->dev_list.device_ids[interface_index].interface_num);
    if (r < 0)
    {
        LOG_E("接口声明失败: %s\n", libusb_error_name(r));
        // 【修复】claim 失败时关闭已打开的设备句柄，避免资源泄漏
        libusb_close(info->handle);
        info->handle = NULL;
        return false;
    }

    libusb_clear_halt(info->handle, info->endpoint_addr);

    LOG_I("开始监听按键数据 (Ctrl+C 退出)...\n");
    LOG_D("UsbKeyboard_Start 完成: info=%p, endpoint_addr=0x%02x\n",
          (void *)info, info->endpoint_addr);
    return true;
}

int UsbKeyboard_GetChar(UsbKeyboard_Info_t *info, char *buff, int buff_length, char *res)
{
    static int entry_count = 0;
    if (entry_count++ == 0) {
        LOG_D("UsbKeyboard_GetChar 入口: info=%p, endpoint_addr=0x%02x\n", 
              (void*)info, info->endpoint_addr);
    }
    
    int length = 0;
    *res = 0;
    
    int length_to_read = info->max_packet_size;
    if (length_to_read > buff_length)
        length_to_read = buff_length;
        
    static unsigned char last_buff[64] = {0};
    int r = libusb_interrupt_transfer(info->handle, info->endpoint_addr, (unsigned char*)buff, length_to_read, &length, 100);

    if (r == 0 && length > 0)
    {
        if (length >= 3 && buff[2] != 0)
        {
            *res = process_keypress((unsigned char*)buff, last_buff, length);
            memcpy(last_buff, buff, length);
        }
    }
    else if (r == LIBUSB_ERROR_TIMEOUT)
    {
        return 0; // 超时正常返回 0
    }
    else if (r == LIBUSB_ERROR_PIPE)
    {
        LOG_W("PIPE Error (Stall), Resetting endpoint...\n");
        libusb_clear_halt(info->handle, info->endpoint_addr);
        return -1;
    }
    else if (r == LIBUSB_ERROR_NO_DEVICE)
    {
        LOG_E("设备已断开\n");
        return -999;
    }
    else if (r == LIBUSB_ERROR_OVERFLOW)
    {
        return length > 0 ? length : 8;
    }
    else
    {
        return -1;
    }
    return length;
}

void UsbKeyboard_Exit(UsbKeyboard_Info_t *info)
{
    if (info->handle)
    {
        libusb_release_interface(info->handle, info->dev_list.device_ids[0].interface_num);
        libusb_attach_kernel_driver(info->handle, info->dev_list.device_ids[0].interface_num);
        libusb_close(info->handle);
        info->handle = NULL;
    }
    UsbDevice_Free(&info->dev_list);
    if (info->ctx)
    {
        libusb_exit(info->ctx);
        info->ctx = NULL;
    }
    LOG_I("\n合并键盘驱动到内核，键盘监听结束\n");
}
