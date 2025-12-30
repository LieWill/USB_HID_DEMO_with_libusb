#include "usb_keyboard_wrapper.hpp"
#include <cstdio>
#include <atomic>

UsbKeyboardWrapper::UsbKeyboardWrapper(/* args */)
{
    ::UsbKeyboard_Init(&kb_info);
    keyboard_thread = nullptr;
    thread_running = false;
}
bool UsbKeyboardWrapper::find_keyboard()
{
    return ::UsbKeyboard_Find(&kb_info);
}

bool UsbKeyboardWrapper::start_keyboard(int interface_index)
{
    if (thread_running)
        return true; // 已经在运行

    if (!::UsbKeyboard_Start(&kb_info, interface_index))
        return false;

    thread_running = true;
    
    // 【修复】添加内存屏障，确保 kb_info 的所有修改对新线程可见
    std::atomic_thread_fence(std::memory_order_release);
    
    keyboard_thread = new std::jthread([this]() {
        // 【修复】在线程开始时添加内存屏障，确保看到主线程的所有修改
        std::atomic_thread_fence(std::memory_order_acquire);
        
        char buff[64];
        char res;
        while (thread_running)
        {
            int r = UsbKeyboard_GetChar(&kb_info, buff, sizeof(buff), &res);
            if (r > 0 && res != 0)
            {
                key_buffer_mutex.lock();
                key_buffer += res;
                key_buffer_mutex.unlock();
            }
            else if (r == -999)
            {
                // 设备断开
                thread_running = false;
                break;
            }
            // 其他错误忽略
        }
        ::UsbKeyboard_Exit(&kb_info);
    });
    return true;
}

bool UsbKeyboardWrapper::stop_keyboard()
{
    if (!thread_running)
        return true; // 已经停止

    thread_running = false;
    if (keyboard_thread && keyboard_thread->joinable())
    {
        keyboard_thread->join();
        delete keyboard_thread;
        keyboard_thread = nullptr;
    }
    return true;
}

std::string UsbKeyboardWrapper::get_key_buffer()
{
    // 问题1修复：使用std::lock_guard（RAII机制），自动加锁/解锁，异常安全
    std::lock_guard<std::mutex> lock(key_buffer_mutex);

    std::string result = key_buffer;
    key_buffer.clear(); // 手动清空，行为可靠、可移植

    return result;
}

UsbKeyboardWrapper::~UsbKeyboardWrapper()
{
    stop_keyboard();
    // 【修复】如果线程从未启动，UsbKeyboard_Exit 不会被调用
    // 需要确保 libusb 上下文被正确释放
    if (kb_info.ctx != nullptr)
    {
        // UsbDevice_Free 是安全的，即使 dev_list 未初始化
        UsbDevice_Free(&kb_info.dev_list);
        libusb_exit(kb_info.ctx);
        kb_info.ctx = nullptr;
    }
}
