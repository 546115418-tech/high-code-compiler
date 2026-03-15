#ifndef DEBUG_H
#define DEBUG_H

#include <string>
#include <fstream>
#include <iostream>

// 调试配置类
class DebugConfig {
public:
    static bool enableDebug;
    static std::string debugFilename;
    
    // 设置调试
    static void setup(bool enable, const std::string& filename = "debug.lst");
    
    // 记录日志
    static void log(const std::string& message);
    
    // 记录章节分隔
    static void logSection(const std::string& section);
};

#endif // DEBUG_H
