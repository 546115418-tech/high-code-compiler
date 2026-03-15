#include "debug.h"

// 初始化静态成员
bool DebugConfig::enableDebug = false;
std::string DebugConfig::debugFilename = "debug.lst";

void DebugConfig::setup(bool enable, const std::string& filename) {
    enableDebug = enable;
    debugFilename = filename;
    // 清空之前的日志
    if (enable) {
        std::ofstream file(debugFilename, std::ios::trunc);
    }
}

void DebugConfig::log(const std::string& message) {
    if (enableDebug) {
        std::ofstream file(debugFilename, std::ios::app);
        if (file.is_open()) {
            file << message << std::endl;
        }
    }
}

void DebugConfig::logSection(const std::string& section) {
    if (enableDebug) {
        std::ofstream file(debugFilename, std::ios::app);
        if (file.is_open()) {
            file << "\n=== " << section << " ===" << std::endl;
        }
    }
}
