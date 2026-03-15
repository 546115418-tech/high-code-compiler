// src/coff_loader.cpp
#include "linker.h"
#include "coff.h"

bool SimpleLinker::loadCOFFFile(std::ifstream& file, const std::string& filename, 
                                std::streamsize fileSize) {
    if (verbose) std::cout << "  Loading as COFF..." << std::endl;
    
    COFF_FileHeader fileHeader;
    file.read((char*)&fileHeader, sizeof(fileHeader));
    
    if (verbose) {
        std::cout << "  COFF Format: " << fileHeader.NumberOfSections << " sections, " 
                  << fileHeader.NumberOfSymbols << " symbols" << std::endl;
    }
    
    std::vector<COFF_SectionHeader> sectionHeaders(fileHeader.NumberOfSections);
    
    uint32_t sectionHeaderOffset = sizeof(fileHeader) + fileHeader.SizeOfOptionalHeader;
    file.seekg(sectionHeaderOffset);
    file.read((char*)sectionHeaders.data(), 
              sizeof(COFF_SectionHeader) * fileHeader.NumberOfSections);
    
    std::map<uint32_t, std::string> localSymbolMap;
    std::vector<char> stringTable;
    
    if (fileHeader.PointerToSymbolTable > 0 && fileHeader.NumberOfSymbols > 0) {
        uint32_t symbolTableOffset = fileHeader.PointerToSymbolTable;
        file.seekg(symbolTableOffset);
        
        std::vector<COFF_Symbol> symbols(fileHeader.NumberOfSymbols);
        file.read((char*)symbols.data(), sizeof(COFF_Symbol) * fileHeader.NumberOfSymbols);
        
        uint32_t stringTableOffset = symbolTableOffset + 
                                     fileHeader.NumberOfSymbols * sizeof(COFF_Symbol);
        
        if (stringTableOffset + 4 < (uint32_t)fileSize) {
            file.seekg(stringTableOffset);
            uint32_t stringTableSize;
            file.read((char*)&stringTableSize, 4);
            
            if (stringTableSize > 4 && stringTableOffset + stringTableSize <= (uint32_t)fileSize) {
                stringTable.resize(stringTableSize);
                file.seekg(stringTableOffset);
                file.read(stringTable.data(), stringTableSize);
            }
        }
        
        uint32_t symIndex = 0;
        for (uint32_t i = 0; i < fileHeader.NumberOfSymbols; i++) {
            const auto& sym = symbols[i];
            
            std::string symbolName;
            if (sym.LongName.Zeroes == 0 && sym.LongName.Offset < stringTable.size()) {
                symbolName = std::string(&stringTable[sym.LongName.Offset]);
            } else {
                symbolName = std::string(sym.ShortName, 8);
                size_t nullPos = symbolName.find('\0');
                if (nullPos != std::string::npos) {
                    symbolName = symbolName.substr(0, nullPos);
                }
            }
            
            if (!symbolName.empty()) {
                localSymbolMap[symIndex] = symbolName;
                
                SymbolInfo info;
                info.name = symbolName;
                info.filename = filename;
                info.value = sym.Value;
                info.section = sym.SectionNumber;
                info.size = 0;
                info.type = sym.Type;
                info.storageClass = sym.StorageClass;
                info.defined = (sym.SectionNumber > 0 && sym.SectionNumber != 0xFFFF);
                info.external = (sym.StorageClass == 2);
                info.weak = (sym.StorageClass == 0x69);
                
                allSymbols[filename].push_back(info);
                
                if (info.external && info.defined) {
                    globalSymbols[symbolName] = info;
                }
                
                symbolIndexToName[symIndex] = symbolName;
            }
            
            symIndex++;
            i += sym.NumberOfAuxSymbols;
        }
    }
    
    for (size_t i = 0; i < sectionHeaders.size(); i++) {
        const auto& sect = sectionHeaders[i];
        
        std::string sectionName = std::string(sect.Name, 8);
        size_t nullPos = sectionName.find('\0');
        if (nullPos != std::string::npos) {
            sectionName = sectionName.substr(0, nullPos);
        }
        
        if (sectionName.empty() || 
            sectionName.find(".debug") == 0 || 
            sectionName.find(".rel") == 0) {
            continue;
        }
        
        SectionInfo sec;
        sec.filename = filename;
        sec.name = sectionName;
        sec.originalAddress = sect.VirtualAddress;
        sec.originalIndex = i + 1;
        sec.globalIndex = sections.size();
        sec.characteristics = sect.Characteristics;
        
        sec.isCode = (sect.Characteristics & 0x20000000) != 0;
        sec.isData = (sect.Characteristics & 0x40000000) != 0;
        sec.isBSS = (sect.Characteristics & 0x00000080) != 0;
        
        if (!sec.isBSS && sect.SizeOfRawData > 0 && sect.PointerToRawData < (uint32_t)fileSize) {
            sec.data.resize(sect.SizeOfRawData);
            file.seekg(sect.PointerToRawData);
            file.read((char*)sec.data.data(), sect.SizeOfRawData);
        }
        
        if (sect.NumberOfRelocations > 0 && sect.PointerToRelocations < (uint32_t)fileSize) {
            file.seekg(sect.PointerToRelocations);
            for (uint16_t j = 0; j < sect.NumberOfRelocations; j++) {
                if ((uint32_t)file.tellg() + sizeof(COFF_Relocation) > (uint32_t)fileSize) break;
                
                COFF_Relocation reloc;
                file.read((char*)&reloc, sizeof(reloc));
                
                std::string symName = "unknown";
                auto it = localSymbolMap.find(reloc.SymbolTableIndex);
                if (it != localSymbolMap.end()) {
                    symName = it->second;
                }
                
                sec.relocations.push_back({reloc.VirtualAddress, reloc.SymbolTableIndex});
                totalRelocations++;
            }
        }
        
        sections.push_back(sec);
        
        if (verbose) {
            std::cout << "  Section [" << std::setw(2) << (i+1) << "]: " << sectionName;
            std::cout << " (" << sec.data.size() << " bytes)";
            if (sec.isCode) std::cout << " [CODE]";
            if (sec.isData) std::cout << " [DATA]";
            if (sec.isBSS) std::cout << " [BSS]";
            if (!sec.relocations.empty()) std::cout << " [" << sec.relocations.size() << " relocs]";
            std::cout << std::endl;
        }
    }
    
    return true;
}