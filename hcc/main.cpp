#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include "debug.h"
#include "platform.h"
#include "token.h"
#include "datatype.h"
#include "ast.h"
#include "module.h"
#include "parser.h"
#include "typechecker.h"
#include "codegen.h"  // 现在用的是 AssemblyGenerator
#include "lexer.h"

// 全局变量
std::vector<Token> tokens;
std::string outputFilename = "a.out";
ModulePreprocessor modulePreprocessor;

// 函数声明
void processFile(const std::string& filename);
std::unique_ptr<ProgramNode> parseProgram();
void generateCode(const std::unique_ptr<ProgramNode>& ast);
bool checkBuildTools();

// 处理输入文件
void processFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << filename << std::endl;
        return;
    }

    std::string line;
    int lineNum = 1;
    
    while (std::getline(file, line)) {
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start != std::string::npos) {
            size_t end = line.find_last_not_of(" \t\r\n");
            line = line.substr(start, end - start + 1);
            
            if (!line.empty() && line.find("//") != 0) {
                auto lineTokens = Lexer(line, lineNum);
                tokens.insert(tokens.end(), lineTokens.begin(), lineTokens.end());
            }
        }
        lineNum++;
    }
    
    file.close();
}

// 语法分析
std::unique_ptr<ProgramNode> parseProgram() {
    SyntaxParser parser(tokens, &modulePreprocessor);
    auto ast = parser.parse();
    
    if (ast) {
        auto& autoImports = parser.getAutoImports();
        if (!autoImports.empty()) {
            for (auto& import : autoImports) {
                ast->addChild(std::move(import));
            }
            autoImports.clear();
        }
        
        TypeChecker typeChecker;
        typeChecker.checkProgram(ast);
        
        DebugConfig::logSection("Abstract Syntax Tree");
        printASTToDebug(ast.get());
        
        return ast;
    } else {
        return nullptr;
    }
}

// 检查构建工具
bool checkBuildTools() {
    DebugConfig::log("Checking build tools...");
    
    bool hasHasm = (PlatformAbstraction::executeCommand("hasm --version >nul 2>&1") == 0) ||
                   (PlatformAbstraction::executeCommand("which hasm > /dev/null 2>&1") == 0);
    
    bool hasHlink = (PlatformAbstraction::executeCommand("hlink --help >nul 2>&1") == 0) ||
                    (PlatformAbstraction::executeCommand("which hlink > /dev/null 2>&1") == 0);
    
    DebugConfig::log("  HASM: " + std::string(hasHasm ? "Found" : "Missing"));
    DebugConfig::log("  HLINK: " + std::string(hasHlink ? "Found" : "Missing"));
    
    if (!hasHasm) {
        std::cerr << "Warning: HASM assembler not found. Assembly file will be generated but not assembled." << std::endl;
        std::cerr << "You can manually assemble with: hasm -f coff -o output.obj output.asm" << std::endl;
    }
    
    if (!hasHlink) {
        std::cerr << "Warning: HLINK linker not found. Object file will be generated but not linked." << std::endl;
        std::cerr << "You can manually link with: hlink -b 0x10000 -o output.exe output.obj" << std::endl;
    }
    
    return hasHasm && hasHlink;  // 返回两个工具是否存在
}

// 生成代码
void generateCode(const std::unique_ptr<ProgramNode>& ast) {
    DebugConfig::log("Generating assembly to: " + outputFilename);
    
    if (!ast) {
        std::cerr << "Error: Cannot generate code from null AST" << std::endl;
        return;
    }
    
    // 获取当前平台
    Platform platform = PlatformAbstraction::getPlatform();
    
    // 检查构建工具
    if (!checkBuildTools()) {
        return;
    }
    
    AssemblyGenerator generator;
    std::string assembly = generator.generate(ast);
    
    std::string asmFilename = outputFilename + ".asm";
    std::ofstream asmFile(asmFilename);
    
    if (!asmFile.is_open()) {
        std::cerr << "Error: Cannot create assembly file: " << asmFilename << std::endl;
        return;
    }
    
    asmFile << assembly;
    asmFile.close();
    
    DebugConfig::log("Assembly generated: " + asmFilename);
    std::cout << "Assembly file: " << asmFilename << std::endl;
    
    // 1. 先调用 HASM 汇编器生成 .obj 文件
    std::string hasmCmd;
    if (platform == Platform::WINDOWS) {
        hasmCmd = "hasm -f coff -o \"" + outputFilename + ".obj\" \"" + asmFilename + "\"";
    } else {
        hasmCmd = "hasm -f elf64 -o \"" + outputFilename + ".o\" \"" + asmFilename + "\"";
    }
    
    if (PlatformAbstraction::executeCommand(hasmCmd) != 0) {
        std::cerr << "Error: Assembly failed. ASM file preserved: " << asmFilename << std::endl;
        return;
    }
    
    DebugConfig::log("Assembly successful");
    std::cout << "Object file generated" << std::endl;
    
    // 2. 然后使用 hlink 链接器
    std::string objFile = (platform == Platform::WINDOWS) ? 
                          outputFilename + ".obj" : 
                          outputFilename + ".o";
    
    std::string exeFile = outputFilename;
    if (platform == Platform::WINDOWS) {
        exeFile += ".exe";
    }
    
    std::string linkCmd = "hlink -b 0x10000 -o \"" + exeFile + "\" \"" + objFile + "\"";
    
    std::cout << "Linking: " << linkCmd << std::endl;
    
    if (PlatformAbstraction::executeCommand(linkCmd) == 0) {
        DebugConfig::log("Linked executable: " + exeFile);
        std::cout << "Executable: " << exeFile << std::endl;
        
        // 清理中间文件（可选）
        if (!DebugConfig::enableDebug) {  // 调试模式下保留中间文件
            PlatformAbstraction::removeFile(asmFilename);
            PlatformAbstraction::removeFile(objFile);
            DebugConfig::log("Cleaned intermediate files");
        }
    } else {
        std::cerr << "Warning: Linking failed. Object file preserved: " << objFile << std::endl;
        std::cerr << "You can manually link with: hlink -b 0x10000 -o " << exeFile << " " << objFile << std::endl;
    }
}
// 主函数
int main(int argc, char* argv[]) {
    // 设置UTF-8
    PlatformAbstraction::setupConsole();
    
    std::string inputFilename;
    bool enableDebug = false;
    
    if (argc < 2) {
        std::cout << "High-Code Compiler v2.0 (HASM Backend)" << std::endl;
        std::cout << "Usage: hc <input-file> [-o output] [-d]" << std::endl;
        std::cout << "Options:" << std::endl;
        std::cout << "  -o, --output <file>  Specify output file" << std::endl;
        std::cout << "  -d, --debug          Enable debug logging to debug.lst" << std::endl;
        std::cout << "  -h, --help           Display this help message" << std::endl;
        std::cout << std::endl;
        std::cout << "Note: This version generates x64 assembly and requires HASM to assemble." << std::endl;
        return 0;
    }
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            std::cout << "High-Code Compiler v2.0 (HASM Backend)" << std::endl;
            std::cout << "Usage: hc <input-file> [-o output] [-d]" << std::endl;
            std::cout << std::endl;
            std::cout << "Language syntax:" << std::endl;
            std::cout << "  print \"text\"             Output text" << std::endl;
            std::cout << "  var name <type>          Variable declaration" << std::endl;
            std::cout << "  import \"file\" [as name]  Import module" << std::endl;
            std::cout << "  include \"file\"           Include file" << std::endl;
            std::cout << "  module::symbol           Access module symbol" << std::endl;
            std::cout << std::endl;
            std::cout << "Supported types: <int>, <float>, <string>, <bool>" << std::endl;
            return 0;
        }
        else if (arg == "-d" || arg == "--debug") {
            enableDebug = true;
        }
        else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                outputFilename = argv[i + 1];
                i++;
            } else {
                std::cerr << "fatal error: no input files" << std::endl;
                return 1;
            }
        }
        else {
            if (inputFilename.empty()) {
                inputFilename = arg;
            }
        }
    }
    
    // 设置调试
    DebugConfig::setup(enableDebug);
    
    if (inputFilename.empty()) {
        std::cerr << "Error: No input file specified" << std::endl;
        return 1;
    }
    
    // 编译流程
    modulePreprocessor.scanModules();
    processFile(inputFilename);
    auto ast = parseProgram();
    
    if (ast) {
        generateCode(ast);
        
        if (enableDebug) {
            std::cout << "Debug info written to: " << DebugConfig::debugFilename << std::endl;
        }
    } else {
        std::cerr << "Compilation failed" << std::endl;
        return 1;
    }
    
    return 0;
}