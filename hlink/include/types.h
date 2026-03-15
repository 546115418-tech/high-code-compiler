// include/types.h
#ifndef HLINK_TYPES_H
#define HLINK_TYPES_H

#include <cstdint>
#include <string>
#include <vector>
#include <map>

// 符号信息
struct SymbolInfo {
    std::string name;
    uint32_t value;
    int16_t section;           // 所属节（在目标文件中的索引）
    int16_t global_section;     // 在全局节列表中的索引
    uint32_t size;
    uint16_t type;
    uint8_t storageClass;
    bool defined;
    bool external;
    bool weak;
    std::string filename;
};

// 节区信息
struct SectionInfo {
    std::string name;
    std::vector<uint8_t> data;
    uint32_t address;
    uint32_t size;
    std::vector<std::pair<uint32_t, uint32_t>> relocations; // offset, symbolIndex
    std::vector<std::pair<uint32_t, uint16_t>> relocTypes;   // offset, type
    std::string filename;
    uint32_t originalAddress;
    uint32_t originalIndex;     // 在原始文件中的索引
    uint32_t globalIndex;        // 在全局节列表中的索引
    bool isCode;
    bool isData;
    bool isBSS;
    uint32_t characteristics;
};

// 平台配置
struct PlatformConfig {
    std::string name;
    bool needs_underscore;      // 是否需要下划线
    bool underscore_prefix;      // 符号是否带下划线前缀
    std::string symbol_prefix;   // 符号前缀
    bool case_sensitive;         // 是否大小写敏感
};

#endif // HLINK_TYPES_H