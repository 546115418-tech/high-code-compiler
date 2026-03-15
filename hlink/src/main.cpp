// src/main.cpp
#include "linker.h"
#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>

int main(int argc, char* argv[]) {
    uint32_t baseAddr = 0x10000;
    bool verbose = true;
    std::string outputFile;
    std::vector<std::string> inputFiles;
    std::string platform = "auto";
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            std::cout << "hlink - Simple COFF/ELF Linker\n";
            std::cout << "Usage: " << argv[0] << " [options] <output> <inputs...>\n";
            std::cout << "Options:\n";
            std::cout << "  -b <addr>     Base address (default: 0x10000)\n";
            std::cout << "  -o <file>     Output file\n";
            std::cout << "  --platform <p> Platform (auto/windows/linux/arm)\n";
            std::cout << "  --add-underscore Add underscore to symbols\n";
            std::cout << "  -q            Quiet mode\n";
            std::cout << "  -v            Verbose mode\n";
            std::cout << "  -h            This help\n";
            std::cout << "\nExample:\n";
            std::cout << "  " << argv[0] << " -b 0x80000000 -o kernel.bin start.o main.o\n";
            return 0;
        }
        else if (arg == "-b" && i + 1 < argc) {
            baseAddr = strtoul(argv[++i], nullptr, 0);
        }
        else if (arg == "-o" && i + 1 < argc) {
            outputFile = argv[++i];
        }
        else if (arg == "--platform" && i + 1 < argc) {
            platform = argv[++i];
        }
        else if (arg == "--add-underscore") {
            // 将在链接器中处理
        }
        else if (arg == "-q") {
            verbose = false;
        }
        else if (arg == "-v") {
            verbose = true;
        }
        else if (outputFile.empty()) {
            outputFile = arg;
        }
        else {
            inputFiles.push_back(arg);
        }
    }
    
    if (outputFile.empty() || inputFiles.empty()) {
        std::cerr << "Error: Missing output file or input files\n";
        std::cerr << "Usage: " << argv[0] << " [-b addr] [-o output] <input1.o> [input2.o ...]\n";
        return 1;
    }
    
    SimpleLinker linker(baseAddr, verbose);
    
    if (platform != "auto") {
        linker.setPlatform(platform);
    }
    
    // 添加常见符号别名
    linker.addSymbolAlias("kernel_main", "_kernel_main");
    linker.addSymbolAlias("main", "_main");
    linker.addSymbolAlias("_start", "start");
    
    if (linker.link(inputFiles, outputFile)) {
        std::cout << "\n✅ Linking successful!" << std::endl;
        return 0;
    } else {
        std::cerr << "\n❌ Linking failed!" << std::endl;
        return 1;
    }
}