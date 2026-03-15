#include "platform.h"

Platform PlatformAbstraction::getPlatform() {
#ifdef _WIN32
    return Platform::WINDOWS;
#elif defined(__linux__)
    return Platform::LINUX;
#elif defined(__APPLE__)
    return Platform::MACOS;
#else
    return Platform::UNKNOWN;
#endif
}

std::string PlatformAbstraction::getObjectExtension() {
    switch (getPlatform()) {
        case Platform::WINDOWS: return ".obj";
        case Platform::LINUX: return ".o";
        case Platform::MACOS: return ".o";
        default: return ".o";
    }
}

std::string PlatformAbstraction::getExecutableExtension() {
    switch (getPlatform()) {
        case Platform::WINDOWS: return ".exe";
        case Platform::LINUX: return "";
        case Platform::MACOS: return "";
        default: return "";
    }
}

void PlatformAbstraction::setupConsole() {
#ifdef _WIN32
    std::system("chcp 65001 > nul");
#endif
}

int PlatformAbstraction::executeCommand(const std::string& command) {
    DebugConfig::log("Executing: " + command);
    return std::system(command.c_str());
}

bool PlatformAbstraction::fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

void PlatformAbstraction::removeFile(const std::string& path) {
    std::remove(path.c_str());
}
