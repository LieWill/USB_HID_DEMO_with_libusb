#pragma once

#include "usb_mouse_host.h"
#include <thread>
#include <string>
#include <mutex>
#include <atomic>
#include <optional>

class UsbMouseWrapper
{
private:
    UsbMouse_Info_t mouse_info;
    std::jthread *mouse_thread; // 监听鼠标线程
    std::atomic<bool> thread_running;
    std::mutex mouse_buffer_mutex;
    
    // 累计鼠标数据
    mouse_data accumulated_data{};  // 累计移动量
    bool has_new_data = false;      // 是否有新数据
    
public:
    UsbMouseWrapper(/* args */);
    bool find_mouse();
    bool start_mouse(int interface_index);
    bool stop_mouse();
    std::optional<mouse_data> get_mouse_status();  // 获取并清空累计数据
    ~UsbMouseWrapper();
};