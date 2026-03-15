#include "module.h"

ModulePreprocessor::ModulePreprocessor() {
    searchPaths = {".", "./modules", "./lib", "./include"};
}

void ModulePreprocessor::scanModules() {
    DebugConfig::logSection("Module Preprocessing");
    DebugConfig::log("Scanning for available modules...");
    
    availableModules.clear();
    
    for (const auto& path : searchPaths) {
        auto modules = findHCFiles(path);
        for (const auto& file : modules) {
            parseModuleExports(file);
        }
    }
    
    DebugConfig::log("Found " + std::to_string(availableModules.size()) + " modules");
    for (const auto& [name, module] : availableModules) {
        DebugConfig::log("  - " + name + " (" + std::to_string(module.exportedSymbols.size()) + " symbols)");
    }
}

ModuleInfo* ModulePreprocessor::findModuleContainingSymbol(const std::string& symbol) {
    for (auto& [name, module] : availableModules) {
        if (module.exportedSymbols.find(symbol) != module.exportedSymbols.end()) {
            return &module;
        }
    }
    return nullptr;
}

ModuleInfo* ModulePreprocessor::findModuleByName(const std::string& name) {
    auto it = availableModules.find(name);
    return it != availableModules.end() ? &it->second : nullptr;
}

std::vector<std::string> ModulePreprocessor::findHCFiles(const std::string& path) {
    std::vector<std::string> files;
    std::vector<std::string> commonModules = {"math.hch", "string.hch", "io.hch", "utils.hch"};
    
    for (const auto& module : commonModules) {
        std::string fullPath = path + "/" + module;
        if (path == ".") {
            fullPath = module;
        }
        if (PlatformAbstraction::fileExists(fullPath)) {
            files.push_back(fullPath);
        }
    }
    
    return files;
}

void ModulePreprocessor::parseModuleExports(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        DebugConfig::log("Warning: Cannot open module file: " + filePath);
        return;
    }
    
    std::string moduleName = extractModuleName(filePath);
    ModuleInfo module(moduleName, filePath);
    
    std::string line;
    while (std::getline(file, line)) {
        size_t start = line.find_first_not_of(" \t");
        if (start != std::string::npos) {
            line = line.substr(start);
        }
        
        if (line.find("export") == 0) {
            parseExportLine(line, module);
        }
    }
    
    file.close();
    availableModules[moduleName] = module;
    DebugConfig::log("  Loaded module: " + moduleName + " (" + std::to_string(module.exportedSymbols.size()) + " exports)");
    
    for (const auto& symbol : module.exportedSymbols) {
        DebugConfig::log("    Exported: " + symbol);
    }
}

std::string ModulePreprocessor::extractModuleName(const std::string& filePath) {
    size_t start = filePath.find_last_of("/\\");
    if (start == std::string::npos) start = 0;
    else start++;
    
    size_t end = filePath.find_last_of('.');
    if (end == std::string::npos) end = filePath.length();
    
    return filePath.substr(start, end - start);
}

void ModulePreprocessor::parseExportLine(const std::string& line, ModuleInfo& module) {
    std::vector<std::string> patterns = {"var", "func", "const"};
    
    for (const auto& pattern : patterns) {
        size_t pos = line.find(pattern);
        if (pos != std::string::npos) {
            extractSymbolName(line, pos + pattern.length(), module);
        }
    }
}

void ModulePreprocessor::extractSymbolName(const std::string& line, size_t start, ModuleInfo& module) {
    while (start < line.length() && std::isspace(line[start])) start++;
    
    size_t end = start;
    while (end < line.length() && 
           (std::isalnum(line[end]) || line[end] == '_')) {
        end++;
    }
    
    if (end > start) {
        std::string symbol = line.substr(start, end - start);
        if (!symbol.empty()) {
            module.exportedSymbols.insert(symbol);
        }
    }
}
