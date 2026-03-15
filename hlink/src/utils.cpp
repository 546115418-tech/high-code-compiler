// src/utils.cpp
#include "linker.h"
#include "elf.h"
#include "coff.h"

bool SimpleLinker::loadRawBinary(std::ifstream& file, const std::string& filename, 
                                 std::streamsize fileSize) {
    file.seekg(0, std::ios::beg);
    
    SectionInfo sec;
    sec.filename = filename;
    sec.name = ".text";
    sec.isCode = true;
    sec.isData = false;
    sec.originalIndex = 1;
    sec.globalIndex = sections.size();
    sec.data.resize(fileSize);
    file.read((char*)sec.data.data(), fileSize);
    
    sections.push_back(sec);
    
    if (verbose) {
        std::cout << "  Raw binary: " << fileSize << " bytes [CODE]" << std::endl;
    }
    
    return true;
}

bool SimpleLinker::loadObjectFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file) {
        std::cerr << "Error: Cannot open " << filename << std::endl;
        return false;
    }
    
    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    if (verbose) std::cout << "\nLoading: " << filename << " (" << fileSize << " bytes)" << std::endl;
    
    char magic[4];
    file.read(magic, 4);
    file.seekg(0, std::ios::beg);
    
    // 检查ELF格式
    if (magic[0] == 0x7F && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'F') {
        std::cout << "  Detected ELF format" << std::endl;
        return loadELFFile(file, filename, fileSize);
    }
    
    // 检查COFF格式
    COFF_FileHeader testHeader;
    file.read((char*)&testHeader, sizeof(testHeader));
    file.seekg(0, std::ios::beg);
    
    bool isCOFF = (testHeader.Machine == 0x14c ||   // x86
                   testHeader.Machine == 0x8664 ||  // x64
                   testHeader.Machine == 0x1c0);    // ARM
    
    if (isCOFF) {
        std::cout << "  Detected COFF format" << std::endl;
        return loadCOFFFile(file, filename, fileSize);
    }
    
    std::cout << "  Unknown format, treating as raw binary" << std::endl;
    return loadRawBinary(file, filename, fileSize);
}