#include "usb_mouse_wrapper.hpp"
#include <cstdio>
#include <atomic>
#include "util_log.h"

UsbMouseWrapper::UsbMouseWrapper(/* args */)
{
    ::UsbMouse_Init(&mouse_info);
    mouse_thread = nullptr;
    thread_running = false;
    has_new_data = false;
    accumulated_data = {0, 0, 0, 0};  // 初始化累计数据
}

bool UsbMouseWrapper::find_mouse()
{
    return ::UsbMouse_Find(&mouse_info);
}

bool UsbMouseWrapper::start_mouse(int interface_index)
{
    if (thread_running)
        return true; // 已经在运行

    if (!::UsbMouse_Start(&mouse_info, interface_index))
        return false;

    thread_running = true;
    
    // 【修复】添加内存屏障，确保 mouse_info 的所有修改对新线程可见
    std::atomic_thread_fence(std::memory_order_release);
    
    mouse_thread = new std::jthread([this]() {
        // 【修复】在线程开始时添加内存屏障，确保看到主线程的所有修改
        std::atomic_thread_fence(std::memory_order_acquire);
        mouse_data data;
        while (thread_running)
        {
            if(UsbMouse_GetStatus(&mouse_info, &data)) // 接收到数据就刷新
            {
                std::lock_guard<std::mutex> lock(mouse_buffer_mutex);
                
                // 【累计处理】
                // 按钮：取最新状态
                accumulated_data.buttons = data.buttons;
                // 移动量：累加
                accumulated_data.x_move += data.x_move;
                accumulated_data.y_move += data.y_move;
                // 滚轮：累加
                accumulated_data.wheel_move += data.wheel_move;
                
                has_new_data = true;
                
                LOG_D("鼠标累计 - 按钮: 0x%02x, X累计: %d, Y累计: %d, 滚轮累计: %d\n",
                      accumulated_data.buttons, 
                      accumulated_data.x_move, 
                      accumulated_data.y_move, 
                      accumulated_data.wheel_move);
            }
        }
        ::UsbMouse_Exit(&mouse_info);
    });
    return true;
}

bool UsbMouseWrapper::stop_mouse()
{
    if (!thread_running)
        return true; // 已经停止

    thread_running = false;
    if (mouse_thread && mouse_thread->joinable())
    {
        mouse_thread->join();
        delete mouse_thread;
        mouse_thread = nullptr;
    }
    return true;
}

std::optional<mouse_data> UsbMouseWrapper::get_mouse_status()
{
    std::lock_guard<std::mutex> lock(mouse_buffer_mutex);
    
    if (has_new_data)
    {
        // 获取累计数据
        mouse_data result = accumulated_data;
        
        // 清空累计值（按钮状态保留，移动量清零）
        accumulated_data.x_move = 0;
        accumulated_data.y_move = 0;
        accumulated_data.wheel_move = 0;
        has_new_data = false;
        
        return result;
    }
    return std::nullopt;
}

UsbMouseWrapper::~UsbMouseWrapper()
{
    stop_mouse();
    // 【修复】如果线程从未启动，UsbMouse_Exit 不会被调用
    // 需要确保 libusb 上下文被正确释放
    if (mouse_info.ctx != nullptr)
    {
        // UsbDevice_Free 是安全的，即使 dev_list 未初始化
        UsbDevice_Free(&mouse_info.dev_list);
        libusb_exit(mouse_info.ctx);
        mouse_info.ctx = nullptr;
    }
}