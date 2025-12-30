#include "usb_keyboard_host.h"
#include "usb_mouse_host.h" // 包含鼠标头文件
#include <usb_device_find.h>
#include "util_log.h"


int main(void)
{
    // ========== 日志级别设置 ==========
    // CLOG_LEVEL_DEBUG - 显示所有日志
    // CLOG_LEVEL_INFO  - 只显示 INFO/WARN/ERROR
    // CLOG_LEVEL_WARN  - 只显示 WARN/ERROR
    // CLOG_LEVEL_ERROR - 只显示 ERROR
    // CLOG_LEVEL_NONE  - 关闭所有日志
    // clog_set_level(CLOG_LEVEL_ERROR | CLOG_LEVEL_WARN | CLOG_LEVEL_INFO);
    extern void run_cpp(void);
    run_cpp();
    return 0;
}