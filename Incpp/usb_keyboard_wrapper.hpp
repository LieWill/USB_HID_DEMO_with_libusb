#pragma once

#include "usb_keyboard_host.h"
#include <thread>
#include <string>
#include <mutex>

class UsbKeyboardWrapper
{
private:
    UsbKeyboard_Info_t kb_info;
    std::jthread *keyboard_thread; // 监听按键线程
    bool thread_running;
    std::mutex key_buffer_mutex;
    std::string key_buffer;
public:
    UsbKeyboardWrapper(/* args */);
    bool find_keyboard();
    bool start_keyboard(int interface_index);
    bool stop_keyboard();
    std::string get_key_buffer();
    ~UsbKeyboardWrapper();
};
