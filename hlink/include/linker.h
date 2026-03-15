// include/linker.h
#ifndef HLINK_LINKER_H
#define HLINK_LINKER_H

#include "types.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <string>
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <iomanip>

class SimpleLinker {
private:
    uint32_t baseAddress;
    std::map<std::string, std::vector<SymbolInfo>> allSymbols;
    std::map<std::string, SymbolInfo> globalSymbols;
    std::vector<SectionInfo> sections;
    std::map<uint32_t, std::string> symbolIndexToName;
    std::map<std::string, uint32_t> unresolvedSymbols;
    bool verbose;
    
    // 统计信息
    int totalRelocations = 0;
    int appliedRelocations = 0;
    int unresolvedCount = 0;
    
    // 平台相关
    PlatformConfig platform;
    std::map<std::string, std::string> symbolAliases;

public:
    SimpleLinker(uint32_t base = 0x10000, bool verbose = true);
    
    bool link(const std::vector<std::string>& objFiles, const std::string& outputFile);
    
    // 平台配置
    void setPlatform(const std::string& plat);
    void addSymbolAlias(const std::string& alias, const std::string& target);
    void enableUnderscoreHandling(bool enable);
    
    // 统计信息
    void printStatistics() const;

private:
    // 文件加载
    bool loadObjectFile(const std::string& filename);
    bool loadELFFile(std::ifstream& file, const std::string& filename, std::streamsize fileSize);
    bool loadCOFFFile(std::ifstream& file, const std::string& filename, std::streamsize fileSize);
    bool loadRawBinary(std::ifstream& file, const std::string& filename, std::streamsize fileSize);
    
    // 符号处理
    void collectSymbols();
    bool resolveSymbols();
    bool resolveSymbolWithPlatform(const std::string& name, uint32_t& value);
    void detectPlatformFromInput();
    std::string normalizeSymbolName(const std::string& name, bool forSearch) const;
    
    // 地址分配
    void assignAddresses();
    
    // 重定位
    bool applyRelocations();
    bool applyRelocation(SectionInfo& sec, size_t relocIndex, 
                        const std::map<std::string, uint32_t>& symbolAddresses);
    
    // 输出生成
    bool generateBinary(const std::string& outputFile);
    
    // 辅助函数
    uint32_t alignAddress(uint32_t addr, uint32_t alignment) const;
};

#endif // HLINK_LINKER_H