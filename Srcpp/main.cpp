#include <iostream>
#include <thread>
#include <format>
#include "usb_keyboard_wrapper.hpp"
#include "usb_mouse_wrapper.hpp"

extern "C"
{
#include "util_log.h"
}
extern "C"
{
    void run_cpp()
    {
        LOG_I("Running C++20 code!\n");
        UsbMouseWrapper mb;
        UsbKeyboardWrapper kb;
        if (kb.find_keyboard())
        {
            if (!kb.start_keyboard(0))
            {
                LOG_E("无法启动键盘!\n");
            }
        }
        else
            LOG_E("没有找到键盘设备!\n");
        
        if (mb.find_mouse())
        {
            if (!mb.start_mouse(0))
            {
                LOG_E("无法启动鼠标!\n");
            }
        }
        else
            LOG_E("没有找到鼠标设备!\n");

        while (true)
        {
            auto status = mb.get_mouse_status();
            std::string keys = kb.get_key_buffer();
            if (!keys.empty())
            {
                LOG_I("%s\n", keys.c_str());
            }
            if (status.has_value())
            {
                LOG_I(std::format("鼠标状态 - 按钮: 0x{:02x}, X移动: {}, Y移动: {}, 滚轮: {}\n",
                                  status->buttons,
                                  status->x_move,
                                  status->y_move,
                                  status->wheel_move)
                          .c_str());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
}