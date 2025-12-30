#include "usb_mouse_host.h"
#include <stdio.h>
#include <ctype.h>
#include "util_log.h"

// 定义我们要寻找的特征
#define HID_CLASS 0x03         // 大类
#define HID_SUBCLASS_BOOT 0x01 // 子类
#define HID_PROTOCOL_MOUSE 0x02

static bool get_mouse_status(mouse_data *data, const uint8_t *buff, int length)
{
    if (length < 3)
        return false;
    data->buttons = buff[1];
    data->x_move = (int8_t)buff[2];
    data->y_move = (int8_t)buff[4];
    if (length >= 4)
        data->wheel_move = (int8_t)buff[6];
    else
        data->wheel_move = 0;

    return true;
}

bool UsbMouse_Init(UsbMouse_Info_t *info)
{
    if (libusb_init(&info->ctx) < 0)
    {
        LOG_E("鼠标初始化错误\n");
        return false;
    }
    info->handle = NULL;
    info->endpoint_addr = 0;
    info->max_packet_size = 8;
    return true;
}

int UsbMouse_Find(UsbMouse_Info_t *info)
{
    // 【修复】检查 libusb_get_device_list 返回值
    ssize_t cnt = libusb_get_device_list(info->ctx, &info->devs);
    if (cnt < 0)
    {
        LOG_E("获取USB设备列表失败: %s\n", libusb_error_name((int)cnt));
        return 0;
    }
    UsbDevice_Init(&info->dev_list, (UsbDevice_Type_t){0x03, 0x01, 0x02}); // HID类，Boot子类，鼠标协议
    UsbDevice_Find(info->devs, &info->dev_list);
    LOG_I("总共找到 %d 个鼠标设备\n", info->dev_list.count);
    libusb_free_device_list(info->devs, 1);
    info->devs = NULL;  // 【修复】释放后置空，避免悬挂指针
    return info->dev_list.count;
}

bool UsbMouse_Start(UsbMouse_Info_t *info, int interface_index)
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

bool UsbMouse_GetStatus(UsbMouse_Info_t *info, mouse_data *data)
{
    static int entry_count = 0;
    if (entry_count++ == 0)
    {
        LOG_D("UsbMouse_GetStatus 入口: info=%p, endpoint_addr=0x%02x\n",
              (void *)info, info->endpoint_addr);
    }

    int length = 0;
    *data = (mouse_data){0};
    uint8_t buff[64] = {0};

    int length_to_read = info->max_packet_size;

    int r = libusb_interrupt_transfer(info->handle, info->endpoint_addr, (unsigned char *)buff, length_to_read, &length, 100);
    
    // 【修复】必须检查返回值：只有成功读取数据时才处理
    // LIBUSB_SUCCESS = 0 表示成功，其他值（如 LIBUSB_ERROR_TIMEOUT）表示失败或超时
    if (r != LIBUSB_SUCCESS)
    {
        // 超时或错误时不返回数据，避免队列累积无效数据
        return false;
    }
    
    if (get_mouse_status(data, buff, length))
    {
        LOG_D("数据包长度：%d 鼠标状态 - 按钮: 0x%02x, X移动: %d, Y移动: %d, 滚轮: %d\n",
              length, data->buttons, data->x_move, data->y_move, data->wheel_move);
        return true;
    }
    return false;
}

void UsbMouse_Exit(UsbMouse_Info_t *info)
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
