#ifndef PLATFORM_H
#define PLATFORM_H

#include <string>
#include <sys/stat.h>
#include <cstdlib>
#include "debug.h"

// 平台类型枚举
enum class Platform {
    WINDOWS,
    LINUX,
    MACOS,
    UNKNOWN
};

// 平台抽象层类
class PlatformAbstraction {
public:
    // 获取当前平台
    static Platform getPlatform();
    
    // 获取目标文件扩展名
    static std::string getObjectExtension();
    
    // 获取可执行文件扩展名
    static std::string getExecutableExtension();
    
    // 设置控制台为UTF-8
    static void setupConsole();
    
    // 执行系统命令
    static int executeCommand(const std::string& command);
    
    // 检查文件是否存在
    static bool fileExists(const std::string& path);
    
    // 删除文件
    static void removeFile(const std::string& path);
};

#endif // PLATFORM_H
