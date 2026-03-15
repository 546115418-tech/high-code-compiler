// src/linker.cpp
#include "linker.h"
#include "elf.h"
#include "coff.h"

SimpleLinker::SimpleLinker(uint32_t base, bool verbose) 
    : baseAddress(base), verbose(verbose) {
    // 初始化默认平台配置
    platform = {"generic", false, false, "", true};
}

bool SimpleLinker::link(const std::vector<std::string>& objFiles, const std::string& outputFile) {
    std::cout << "========================================\n";
    std::cout << "      Simple COFF Linker v2.0\n";
    std::cout << "========================================\n";
    std::cout << "Output: " << outputFile << std::endl;
    std::cout << "Base:   0x" << std::hex << baseAddress << std::dec << std::endl;
    std::cout << "Inputs: " << objFiles.size() << " files\n";
    std::cout << "----------------------------------------\n";
    
    try {
        // 1. 加载所有目标文件
        for (const auto& file : objFiles) {
            if (!loadObjectFile(file)) {
                return false;
            }
        }
        
        // 2. 检测平台
        detectPlatformFromInput();
        
        // 3. 第一次符号收集
        collectSymbols();
        
        // 4. 解析符号引用
        if (!resolveSymbols()) {
            return false;
        }
        
        // 5. 分配地址
        assignAddresses();
        
        // 6. 应用重定位
        if (!applyRelocations()) {
            return false;
        }
        
        // 7. 生成二进制文件
        if (!generateBinary(outputFile)) {
            return false;
        }
        
        // 8. 打印统计信息
        printStatistics();
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return false;
    }
}

void SimpleLinker::setPlatform(const std::string& plat) {
    if (plat == "windows" || plat == "coff") {
        platform = {"COFF/Windows", true, true, "_", true};
    } else if (plat == "linux" || plat == "elf") {
        platform = {"ELF/Unix", false, false, "", true};
    } else if (plat == "arm") {
        platform = {"ARM", false, false, "", true};
    }
    if (verbose) {
        std::cout << "  Platform set to: " << platform.name << std::endl;
    }
}

void SimpleLinker::addSymbolAlias(const std::string& alias, const std::string& target) {
    symbolAliases[alias] = target;
    if (verbose) {
        std::cout << "  Added alias: " << alias << " -> " << target << std::endl;
    }
}

void SimpleLinker::enableUnderscoreHandling(bool enable) {
    if (enable) {
        platform.needs_underscore = true;
        platform.underscore_prefix = true;
    }
}

uint32_t SimpleLinker::alignAddress(uint32_t addr, uint32_t alignment) const {
    if (addr % alignment != 0) {
        addr += alignment - (addr % alignment);
    }
    return addr;
}

void SimpleLinker::detectPlatformFromInput() {
    if (sections.empty()) return;
    
    for (const auto& sec : sections) {
        for (const auto& sym : allSymbols) {
            for (const auto& s : sym.second) {
                if (!s.name.empty()) {
                    if (s.name[0] == '_') {
                        platform = {"COFF/Windows", true, true, "_", true};
                    } else {
                        platform = {"ELF/Unix", false, false, "", true};
                    }
                    if (verbose) {
                        std::cout << "  Detected platform: " << platform.name << std::endl;
                    }
                    return;
                }
            }
        }
    }
}

std::string SimpleLinker::normalizeSymbolName(const std::string& name, bool forSearch) const {
    std::string result = name;
    
    if (forSearch) {
        // 查找时根据平台调整
        if (platform.needs_underscore && !result.empty() && result[0] != '_') {
            result = "_" + result;
        }
        if (!platform.needs_underscore && !result.empty() && result[0] == '_') {
            result = result.substr(1);
        }
    }
    
    return result;
}

bool SimpleLinker::resolveSymbolWithPlatform(const std::string& name, uint32_t& value) {
    // 1. 直接查找
    auto it = globalSymbols.find(name);
    if (it != globalSymbols.end()) {
        value = it->second.value;
        return true;
    }
    
    // 2. 根据平台调整后查找
    std::string adjusted = normalizeSymbolName(name, true);
    if (adjusted != name) {
        it = globalSymbols.find(adjusted);
        if (it != globalSymbols.end()) {
            if (verbose) {
                std::cout << "    Platform adjusted: " << name << " -> " << adjusted << std::endl;
            }
            value = it->second.value;
            return true;
        }
    }
    
    // 3. 检查别名
    auto aliasIt = symbolAliases.find(name);
    if (aliasIt != symbolAliases.end()) {
        it = globalSymbols.find(aliasIt->second);
        if (it != globalSymbols.end()) {
            if (verbose) {
                std::cout << "    Alias: " << name << " -> " << aliasIt->second << std::endl;
            }
            value = it->second.value;
            return true;
        }
    }
    
    return false;
}

void SimpleLinker::collectSymbols() {
    if (verbose) std::cout << "\nCollecting symbols..." << std::endl;
    
    globalSymbols.clear();
    
    for (const auto& filePair : allSymbols) {
        for (const auto& sym : filePair.second) {
            if (sym.external && sym.defined) {
                auto it = globalSymbols.find(sym.name);
                if (it != globalSymbols.end()) {
                    if (verbose) {
                        std::cout << "  Warning: Duplicate symbol " << sym.name 
                                 << " in " << filePair.first << std::endl;
                    }
                } else {
                    globalSymbols[sym.name] = sym;
                    if (verbose > 1) {
                        std::cout << "  Global: " << sym.name << std::endl;
                    }
                }
            }
        }
    }
    
    if (verbose) {
        std::cout << "  Total global symbols: " << globalSymbols.size() << std::endl;
    }
}

bool SimpleLinker::resolveSymbols() {
    if (verbose) std::cout << "\nResolving symbols..." << std::endl;
    
    unresolvedSymbols.clear();
    
    // 建立节索引映射
    std::map<std::pair<std::string, int16_t>, uint32_t> sectionIndexMap;
    for (size_t i = 0; i < sections.size(); i++) {
        sectionIndexMap[{sections[i].filename, sections[i].originalIndex}] = i;
    }
    
    // 更新符号的全局节索引
    for (auto& symPair : globalSymbols) {
        auto& sym = symPair.second;
        if (sym.defined && sym.section > 0) {
            auto it = sectionIndexMap.find({sym.filename, sym.section});
            if (it != sectionIndexMap.end()) {
                sym.global_section = it->second;
            } else {
                std::cerr << "Error: Section " << sym.section << " not found for symbol " 
                         << sym.name << " in " << sym.filename << std::endl;
                return false;
            }
        } else {
            sym.global_section = -1;
        }
    }
    
    // 检查未解析的外部符号
    for (const auto& filePair : allSymbols) {
        for (const auto& sym : filePair.second) {
            if (sym.external && !sym.defined) {
                uint32_t dummy;
                if (!resolveSymbolWithPlatform(sym.name, dummy)) {
                    unresolvedSymbols[sym.name]++;
                    if (verbose) {
                        std::cout << "  Unresolved: " << sym.name 
                                 << " in " << filePair.first << std::endl;
                    }
                }
            }
        }
    }
    
    unresolvedCount = unresolvedSymbols.size();
    
    if (unresolvedCount > 0) {
        std::cerr << "\nError: " << unresolvedCount << " unresolved symbols!" << std::endl;
        for (const auto& us : unresolvedSymbols) {
            std::cerr << "  " << us.first << std::endl;
        }
        return false;
    }
    
    if (verbose) {
        std::cout << "  All symbols resolved successfully" << std::endl;
    }
    
    return true;
}

void SimpleLinker::assignAddresses() {
    if (verbose) std::cout << "\nAssigning addresses..." << std::endl;
    
    uint32_t currentAddr = baseAddress;
    
    std::vector<SectionInfo*> codeSections;
    std::vector<SectionInfo*> dataSections;
    std::vector<SectionInfo*> bssSections;
    
    for (auto& sec : sections) {
        if (sec.isCode) codeSections.push_back(&sec);
        else if (sec.isBSS) bssSections.push_back(&sec);
        else dataSections.push_back(&sec);
    }
    
    // 分配代码段
    for (auto* sec : codeSections) {
        currentAddr = alignAddress(currentAddr, 0x1000);
        sec->address = currentAddr;
        currentAddr += sec->data.size();
        if (verbose) {
            std::cout << "  " << sec->name << " @ 0x" << std::hex << sec->address 
                     << " (" << std::dec << sec->data.size() << " bytes) [CODE]" << std::endl;
        }
    }
    
    // 分配数据段
    for (auto* sec : dataSections) {
        currentAddr = alignAddress(currentAddr, 4);
        sec->address = currentAddr;
        currentAddr += sec->data.size();
        if (verbose) {
            std::cout << "  " << sec->name << " @ 0x" << std::hex << sec->address 
                     << " (" << std::dec << sec->data.size() << " bytes) [DATA]" << std::endl;
        }
    }
    
    // 分配BSS段
    for (auto* sec : bssSections) {
        currentAddr = alignAddress(currentAddr, 4);
        sec->address = currentAddr;
        sec->size = sec->data.size();
        currentAddr += sec->size;
        if (verbose) {
            std::cout << "  " << sec->name << " @ 0x" << std::hex << sec->address 
                     << " (" << std::dec << sec->size << " bytes) [BSS]" << std::endl;
        }
    }
    
    // 更新全局符号的值
    for (auto& symPair : globalSymbols) {
        auto& sym = symPair.second;
        if (sym.defined && sym.global_section >= 0) {
            sym.value += sections[sym.global_section].address;
            if (verbose > 1 && (sym.name == "_start" || sym.name == "main")) {
                std::cout << "  Symbol: " << sym.name << " = 0x" 
                         << std::hex << sym.value << std::dec << std::endl;
            }
        }
    }
}

bool SimpleLinker::applyRelocations() {
    if (verbose) std::cout << "\nApplying relocations..." << std::endl;
    
    std::map<std::string, uint32_t> symbolAddresses;
    for (const auto& symPair : globalSymbols) {
        if (symPair.second.defined) {
            symbolAddresses[symPair.first] = symPair.second.value;
            
            // 添加平台变体
            std::string normalized = normalizeSymbolName(symPair.first, true);
            if (normalized != symPair.first) {
                symbolAddresses[normalized] = symPair.second.value;
            }
        }
    }
    
    appliedRelocations = 0;
    
    for (auto& sec : sections) {
        for (size_t i = 0; i < sec.relocations.size(); i++) {
            if (applyRelocation(sec, i, symbolAddresses)) {
                appliedRelocations++;
            }
        }
    }
    
    if (verbose) {
        std::cout << "  Applied " << appliedRelocations << "/" << totalRelocations 
                 << " relocations" << std::endl;
    }
    
    return true;
}

bool SimpleLinker::applyRelocation(SectionInfo& sec, size_t relocIndex,
                                  const std::map<std::string, uint32_t>& symbolAddresses) {
    const auto& reloc = sec.relocations[relocIndex];
    uint16_t relocType = (relocIndex < sec.relocTypes.size()) ? 
                         sec.relocTypes[relocIndex].second : 0;
    
    std::string symName;
    auto it = symbolIndexToName.find(reloc.second);
    if (it != symbolIndexToName.end()) {
        symName = it->second;
    } else {
        symName = "sym_" + std::to_string(reloc.second);
    }
    
    uint32_t targetAddr;
    if (!resolveSymbolWithPlatform(symName, targetAddr)) {
        std::cerr << "  Error: Symbol '" << symName << "' not found" << std::endl;
        return false;
    }
    
    uint32_t relocAddr = sec.address + reloc.first;
    
    if (reloc.first + 4 > sec.data.size()) {
        std::cerr << "  Error: Relocation offset out of bounds" << std::endl;
        return false;
    }
    
    uint32_t* patchAddr = reinterpret_cast<uint32_t*>(&sec.data[reloc.first]);
    
    switch (relocType) {
        case RELOC_ABS32:
            *patchAddr = targetAddr;
            if (verbose > 1) {
                std::cout << "    ABS32 @0x" << std::hex << relocAddr 
                         << ": " << symName << " -> 0x" << targetAddr << std::dec << std::endl;
            }
            break;
            
        case RELOC_REL32:
            *patchAddr = targetAddr - (relocAddr + 4);
            if (verbose > 1) {
                std::cout << "    REL32 @0x" << std::hex << relocAddr 
                         << ": " << symName << " -> 0x" << targetAddr 
                         << " (offset " << std::dec << *patchAddr << ")" << std::endl;
            }
            break;
            
        default:
            *patchAddr = targetAddr;
            if (verbose > 1) {
                std::cout << "    UNK(" << relocType << ") @0x" << std::hex << relocAddr 
                         << ": " << symName << " -> 0x" << targetAddr << std::dec << std::endl;
            }
            break;
    }
    
    return true;
}

bool SimpleLinker::generateBinary(const std::string& outputFile) {
    if (verbose) std::cout << "\nGenerating binary..." << std::endl;
    
    uint32_t minAddr = UINT32_MAX;
    uint32_t maxAddr = 0;
    
    for (const auto& sec : sections) {
        if (sec.address < minAddr) minAddr = sec.address;
        uint32_t secEnd = sec.address + sec.data.size();
        if (secEnd > maxAddr) maxAddr = secEnd;
    }
    
    if (minAddr == UINT32_MAX) {
        std::cerr << "Error: No sections to output" << std::endl;
        return false;
    }
    
    uint32_t totalSize = maxAddr - minAddr;
    
    if (verbose) {
        std::cout << "  Total image size: " << totalSize << " bytes" << std::endl;
        std::cout << "  Address range: 0x" << std::hex << minAddr 
                 << " - 0x" << maxAddr << std::dec << std::endl;
    }
    
    std::vector<uint8_t> binary(totalSize, 0);
    
    for (const auto& sec : sections) {
        if (!sec.data.empty()) {
            uint32_t offset = sec.address - minAddr;
            if (offset + sec.data.size() <= totalSize) {
                std::copy(sec.data.begin(), sec.data.end(), binary.begin() + offset);
            }
        }
    }
    
    std::ofstream out(outputFile, std::ios::binary);
    if (!out) {
        std::cerr << "Error: Cannot create " << outputFile << std::endl;
        return false;
    }
    
    out.write((const char*)binary.data(), binary.size());
    out.close();
    
    if (verbose) {
        std::cout << "  Successfully wrote " << binary.size() 
                 << " bytes to " << outputFile << std::endl;
    }
    
    return true;
}

void SimpleLinker::printStatistics() const {
    std::cout << "\n========================================\n";
    std::cout << "            Link Statistics\n";
    std::cout << "========================================\n";
    std::cout << "  Platform:         " << platform.name << std::endl;
    std::cout << "  Input files:      " << allSymbols.size() << std::endl;
    std::cout << "  Sections:         " << sections.size() << std::endl;
    std::cout << "  Global symbols:   " << globalSymbols.size() << std::endl;
    std::cout << "  Relocations:      " << totalRelocations << std::endl;
    std::cout << "  Applied:          " << appliedRelocations << std::endl;
    std::cout << "  Unresolved:       " << unresolvedCount << std::endl;
    
    auto it = globalSymbols.find("_start");
    if (it == globalSymbols.end()) it = globalSymbols.find("main");
    if (it == globalSymbols.end()) it = globalSymbols.find("WinMain");
    
    if (it != globalSymbols.end() && it->second.defined) {
        std::cout << "  Entry point:      " << it->first 
                 << " @ 0x" << std::hex << it->second.value << std::dec << std::endl;
    }
    
    std::cout << "========================================\n";
}