/**
 * @file util_log.c
 * @brief 简洁的 C 语言日志库实现
 */

#include "util_log.h"
#include <time.h>
#include <string.h>
#include <pthread.h>

// ============================================================================
// 终端颜色定义 (ANSI escape codes)
// ============================================================================
#define COLOR_RESET   "\033[0m"
#define COLOR_DEBUG   "\033[36m"    // 青色
#define COLOR_INFO    "\033[32m"    // 绿色
#define COLOR_WARN    "\033[33m"    // 黄色
#define COLOR_ERROR   "\033[31m"    // 红色

// 日志级别名称
static const char* LEVEL_NAMES[] = {
    "DEBUG",
    "INFO ",
    "WARN ",
    "ERROR",
    "NONE "
};

// 日志级别对应的颜色
static const char* LEVEL_COLORS[] = {
    COLOR_DEBUG,
    COLOR_INFO,
    COLOR_WARN,
    COLOR_ERROR,
    COLOR_RESET
};

/**
 * @brief 将日志级别位掩码转换为数组索引
 * @param level 日志级别位掩码
 * @return 对应的数组索引
 */
static int level_to_index(clog_level_t level)
{
    switch (level) {
        case CLOG_LEVEL_DEBUG:
            return 0;
        case CLOG_LEVEL_INFO:
            return 1;
        case CLOG_LEVEL_WARN:
            return 2;
        case CLOG_LEVEL_ERROR:
            return 3;
        default:
            return 4; // COLOR_RESET
    }
}

// ============================================================================
// 全局配置 (线程安全)
// ============================================================================
static clog_config_t g_config = {
    .level        = CLOG_LEVEL_ALL,  // 默认启用所有日志级别
    .enable_color = true,
    .enable_time  = true,
    .enable_file  = true,
    .output       = NULL  // 将在 init 时设为 stdout
};

static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
static bool g_initialized = false;

// ============================================================================
// 辅助函数
// ============================================================================

/**
 * @brief 获取当前时间字符串
 */
static void get_time_str(char* buf, size_t size)
{
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buf, size, "%H:%M:%S", tm_info);
}

/**
 * @brief 从完整路径提取文件名
 */
static const char* extract_filename(const char* path)
{
    if (!path) return "unknown";
    
    const char* name = path;
    const char* p = path;
    
    while (*p) {
        if (*p == '/' || *p == '\\') {
            name = p + 1;
        }
        p++;
    }
    return name;
}

// ============================================================================
// 公共 API 实现
// ============================================================================

void clog_init(const clog_config_t* config)
{
    pthread_mutex_lock(&g_mutex);
    
    if (config) {
        g_config = *config;
    }
    
    // 确保有输出流
    if (!g_config.output) {
        g_config.output = stdout;
    }
    
    g_initialized = true;
    
    pthread_mutex_unlock(&g_mutex);
}

void clog_set_level(clog_level_t level)
{
    pthread_mutex_lock(&g_mutex);
    g_config.level = level;
    pthread_mutex_unlock(&g_mutex);
}

clog_level_t clog_get_level(void)
{
    return g_config.level;
}

void clog_set_color(bool enable)
{
    pthread_mutex_lock(&g_mutex);
    g_config.enable_color = enable;
    pthread_mutex_unlock(&g_mutex);
}

void clog_set_time(bool enable)
{
    pthread_mutex_lock(&g_mutex);
    g_config.enable_time = enable;
    pthread_mutex_unlock(&g_mutex);
}

void clog_set_file_info(bool enable)
{
    pthread_mutex_lock(&g_mutex);
    g_config.enable_file = enable;
    pthread_mutex_unlock(&g_mutex);
}

void clog_output(clog_level_t level, const char* file, int line, const char* fmt, ...)
{
    // 快速路径：级别过滤 - 使用位与操作检查该级别是否启用
    if (!(level & g_config.level)) {
        return;
    }
    
    pthread_mutex_lock(&g_mutex);
    
    // 自动初始化
    if (!g_initialized) {
        g_config.output = stdout;
        g_initialized = true;
    }
    
    FILE* out = g_config.output;
    
    // 获取日志级别的数组索引
    int level_index = level_to_index(level);
    
    // 输出颜色前缀
    if (g_config.enable_color) {
        fprintf(out, "%s", LEVEL_COLORS[level_index]);
    }
    
    // 输出时间戳
    if (g_config.enable_time) {
        char time_buf[16];
        get_time_str(time_buf, sizeof(time_buf));
        fprintf(out, "[%s] ", time_buf);
    }
    
    // 输出级别
    fprintf(out, "[%s] ", LEVEL_NAMES[level_index]);
    
    // 输出文件名和行号
    if (g_config.enable_file) {
        const char* filename = extract_filename(file);
        fprintf(out, "[%s:%d] ", filename, line);
    }
    
    // 输出用户消息
    va_list args;
    va_start(args, fmt);
    vfprintf(out, fmt, args);
    va_end(args);
    
    // 重置颜色
    if (g_config.enable_color) {
        fprintf(out, "%s", COLOR_RESET);
    }
    
    // 刷新输出
    fflush(out);
    
    pthread_mutex_unlock(&g_mutex);
}

void clog_raw(const char* fmt, ...)
{
    pthread_mutex_lock(&g_mutex);
    
    // 自动初始化
    if (!g_initialized) {
        g_config.output = stdout;
        g_initialized = true;
    }
    
    FILE* out = g_config.output;
    
    va_list args;
    va_start(args, fmt);
    vfprintf(out, fmt, args);
    va_end(args);
    
    fflush(out);
    
    pthread_mutex_unlock(&g_mutex);
}