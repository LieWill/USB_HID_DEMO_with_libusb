/**
 * @file util_log.h
 * @brief 简洁的 C 语言日志库
 * 
 * 功能特性:
 * - 支持多种日志级别: DEBUG, INFO, WARN, ERROR
 * - 支持终端颜色输出 (可关闭)
 * - 支持时间戳
 * - 显示文件名和行号
 * - 线程安全
 * - 支持 C/C++ 混合编程
 */

#ifndef __UTIL_LOG_H__
#define __UTIL_LOG_H__

#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 日志级别位掩码定义
 */
typedef enum {
    CLOG_LEVEL_DEBUG = (1 << 0),   // 调试信息 (0x01)
    CLOG_LEVEL_INFO  = (1 << 1),   // 普通信息 (0x02)
    CLOG_LEVEL_WARN  = (1 << 2),   // 警告信息 (0x04)
    CLOG_LEVEL_ERROR = (1 << 3),   // 错误信息 (0x08)
    CLOG_LEVEL_ALL   = (CLOG_LEVEL_DEBUG | CLOG_LEVEL_INFO | CLOG_LEVEL_WARN | CLOG_LEVEL_ERROR), // 启用所有日志
    CLOG_LEVEL_NONE  = 0           // 关闭所有日志
} clog_level_t;

/**
 * @brief 日志配置结构体
 */
typedef struct {
    clog_level_t level;         // 当前日志级别
    bool         enable_color;  // 是否启用颜色
    bool         enable_time;   // 是否显示时间戳
    bool         enable_file;   // 是否显示文件名和行号
    FILE*        output;        // 输出流 (默认 stdout)
} clog_config_t;

/**
 * @brief 初始化日志系统
 * @param config 日志配置，传 NULL 使用默认配置
 */
void clog_init(const clog_config_t* config);

/**
 * @brief 设置日志级别
 * @param level 日志级别
 */
void clog_set_level(clog_level_t level);

/**
 * @brief 获取当前日志级别
 * @return 当前日志级别
 */
clog_level_t clog_get_level(void);

/**
 * @brief 启用/禁用颜色输出
 * @param enable true: 启用, false: 禁用
 */
void clog_set_color(bool enable);

/**
 * @brief 启用/禁用时间戳输出
 * @param enable true: 启用, false: 禁用
 */
void clog_set_time(bool enable);

/**
 * @brief 启用/禁用文件名行号输出
 * @param enable true: 启用, false: 禁用
 */
void clog_set_file_info(bool enable);

/**
 * @brief 日志输出函数 (内部使用)
 * @param level 日志级别
 * @param file 文件名
 * @param line 行号
 * @param fmt 格式化字符串
 * @param ... 可变参数
 */
void clog_output(clog_level_t level, const char* file, int line, const char* fmt, ...);

/**
 * @brief 原始输出 (不带任何前缀，用于替换纯 printf)
 * @param fmt 格式化字符串
 * @param ... 可变参数
 */
void clog_raw(const char* fmt, ...);

// ============================================================================
// 便捷宏定义
// ============================================================================

// DEBUG 级别日志
#define CLOG_DEBUG(fmt, ...) \
    clog_output(CLOG_LEVEL_DEBUG, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

// INFO 级别日志
#define CLOG_INFO(fmt, ...) \
    clog_output(CLOG_LEVEL_INFO, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

// WARN 级别日志
#define CLOG_WARN(fmt, ...) \
    clog_output(CLOG_LEVEL_WARN, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

// ERROR 级别日志
#define CLOG_ERROR(fmt, ...) \
    clog_output(CLOG_LEVEL_ERROR, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

// 原始输出 (无前缀)
#define CLOG_RAW(fmt, ...) \
    clog_raw(fmt, ##__VA_ARGS__)

// 简化别名
#define LOG_D(fmt, ...)  CLOG_DEBUG(fmt, ##__VA_ARGS__)
#define LOG_I(fmt, ...)  CLOG_INFO(fmt, ##__VA_ARGS__)
#define LOG_W(fmt, ...)  CLOG_WARN(fmt, ##__VA_ARGS__)
#define LOG_E(fmt, ...)  CLOG_ERROR(fmt, ##__VA_ARGS__)
#define LOG_R(fmt, ...)  CLOG_RAW(fmt, ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif // __UTIL_LOG_H__