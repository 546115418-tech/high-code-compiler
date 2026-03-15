#ifndef MODULE_H
#define MODULE_H

#include <string>
#include <vector>
#include <map>
#include <set>
#include <fstream>
#include <cctype>
#include "datatype.h"
#include "debug.h"
#include "platform.h"

// 模块信息结构
struct ModuleInfo {
    std::string name;
    std::string filePath;
    std::set<std::string> exportedSymbols;
    std::map<std::string, DataType> symbolTypes;
    
    ModuleInfo() : name(""), filePath("") {}
    
    ModuleInfo(const std::string& n, const std::string& path) 
        : name(n), filePath(path) {}
};

// 模块预处理器类
class ModulePreprocessor {
private:
    std::map<std::string, ModuleInfo> availableModules;
    std::vector<std::string> searchPaths;
    
    std::vector<std::string> findHCFiles(const std::string& path);
    void parseModuleExports(const std::string& filePath);
    std::string extractModuleName(const std::string& filePath);
    void parseExportLine(const std::string& line, ModuleInfo& module);
    void extractSymbolName(const std::string& line, size_t start, ModuleInfo& module);

public:
    ModulePreprocessor();
    
    void scanModules();
    ModuleInfo* findModuleContainingSymbol(const std::string& symbol);
    ModuleInfo* findModuleByName(const std::string& name);
};

#endif // MODULE_H
