#include "codegen.h"

AssemblyGenerator::AssemblyGenerator() : platform(PlatformAbstraction::getPlatform()) {}

void AssemblyGenerator::debugLog(const std::string& message) {
    DebugConfig::log("  " + message);
}

std::string AssemblyGenerator::getNextLabel(const std::string& prefix) {
    return prefix + std::to_string(labelCounter++);
}

std::string AssemblyGenerator::getStringLabel(const std::string& str) {
    auto it = stringTable.find(str);
    if (it != stringTable.end()) {
        return it->second;
    }
    
    std::string label = "str" + std::to_string(stringCounter++);
    std::string escaped = escapeString(str);
    
    dataSection << label << " db \"" << escaped << "\", 0\n";
    
    stringTable[str] = label;
    return label;
}

std::string AssemblyGenerator::escapeString(const std::string& str) {
    std::ostringstream result;
    for (char c : str) {
        switch (c) {
            case '\\': result << "\\\\"; break;
            case '"': result << "\\\""; break;
            case '\n': result << "\\n"; break;
            case '\r': result << "\\r"; break;
            case '\t': result << "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 32 || static_cast<unsigned char>(c) > 126) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\x%02X", static_cast<unsigned char>(c));
                    result << buf;
                } else {
                    result << c;
                }
        }
    }
    return result.str();
}

void AssemblyGenerator::generateHeader() {
    asmCode << "; High-Code Compiler Generated Assembly\n";
    asmCode << "; Target: ";
    switch (platform) {
        case Platform::WINDOWS: asmCode << "Windows x64\n"; break;
        case Platform::LINUX: asmCode << "Linux x64\n"; break;
        case Platform::MACOS: asmCode << "macOS x64\n"; break;
        default: asmCode << "Generic x64\n"; break;
    }
    asmCode << "\n";
    
    // 根据平台选择输出格式
    if (platform == Platform::WINDOWS) {
        asmCode << "format PE64 console\n";
        asmCode << "entry start\n\n";
    } else {
        asmCode << "bits 64\n";
        asmCode << "global _start\n\n";
    }
}

void AssemblyGenerator::generatePrintInt() {
    asmCode << "; 打印整数函数\n";
    asmCode << "print_int:\n";
    
    if (platform == Platform::LINUX || platform == Platform::MACOS) {
        // Linux/macOS 使用 syscall
        asmCode << "    push rbp\n";
        asmCode << "    mov rbp, rsp\n";
        asmCode << "    sub rsp, 32\n";
        asmCode << "    mov [rbp-8], rdi\n";
        asmCode << "    mov rax, 1          ; sys_write\n";
        asmCode << "    mov rdi, 1          ; stdout\n";
        asmCode << "    lea rsi, [rbp-16]   ; buffer\n";
        asmCode << "    mov rdx, 20         ; max length\n";
        asmCode << "    syscall\n";
        asmCode << "    leave\n";
        asmCode << "    ret\n\n";
    } else {
        // Windows 使用 API
        asmCode << "    push rbp\n";
        asmCode << "    mov rbp, rsp\n";
        asmCode << "    sub rsp, 32\n";
        asmCode << "    extern GetStdHandle\n";
        asmCode << "    extern WriteConsoleA\n";
        asmCode << "    extern ExitProcess\n";
        asmCode << "    mov ecx, -11        ; STD_OUTPUT_HANDLE\n";
        asmCode << "    call GetStdHandle\n";
        asmCode << "    mov rcx, rax\n";
        asmCode << "    lea rdx, [rbp-16]   ; buffer\n";
        asmCode << "    mov r8d, 20         ; length\n";
        asmCode << "    xor r9, r9          ; reserved\n";
        asmCode << "    push 0\n";
        asmCode << "    sub rsp, 32\n";
        asmCode << "    call WriteConsoleA\n";
        asmCode << "    leave\n";
        asmCode << "    ret\n\n";
    }
}

void AssemblyGenerator::generatePrintString() {
    asmCode << "; 打印字符串函数\n";
    asmCode << "print_string:\n";
    
    if (platform == Platform::LINUX || platform == Platform::MACOS) {
        asmCode << "    push rbp\n";
        asmCode << "    mov rbp, rsp\n";
        asmCode << "    mov rsi, rdi        ; string pointer\n";
        asmCode << "    xor rdx, rdx        ; length counter\n";
        asmCode << "count_loop:\n";
        asmCode << "    cmp byte [rsi+rdx], 0\n";
        asmCode << "    je print_done\n";
        asmCode << "    inc rdx\n";
        asmCode << "    jmp count_loop\n";
        asmCode << "print_done:\n";
        asmCode << "    mov rax, 1          ; sys_write\n";
        asmCode << "    mov rdi, 1          ; stdout\n";
        asmCode << "    syscall\n";
        asmCode << "    pop rbp\n";
        asmCode << "    ret\n\n";
    } else {
        asmCode << "    push rbp\n";
        asmCode << "    mov rbp, rsp\n";
        asmCode << "    sub rsp, 32\n";
        asmCode << "    extern GetStdHandle\n";
        asmCode << "    extern WriteConsoleA\n";
        asmCode << "    extern lstrlenA\n";
        asmCode << "    mov ecx, -11        ; STD_OUTPUT_HANDLE\n";
        asmCode << "    call GetStdHandle\n";
        asmCode << "    mov rcx, rax\n";
        asmCode << "    mov rdx, rdi        ; string pointer\n";
        asmCode << "    call lstrlenA       ; get string length\n";
        asmCode << "    mov r8d, eax        ; length\n";
        asmCode << "    xor r9, r9          ; reserved\n";
        asmCode << "    push 0\n";
        asmCode << "    sub rsp, 32\n";
        asmCode << "    call WriteConsoleA\n";
        asmCode << "    leave\n";
        asmCode << "    ret\n\n";
    }
}

void AssemblyGenerator::generateDataSection() {
    asmCode << "section .data\n";
    asmCode << dataSection.str();
    asmCode << "\n";
}

void AssemblyGenerator::generateBssSection() {
    asmCode << "section .bss\n";
    asmCode << bssSection.str();
    asmCode << "\n";
}

void AssemblyGenerator::generateTextSection(const ProgramNode* program) {
    asmCode << "section .text\n";
    
    // 入口点
    if (platform == Platform::LINUX || platform == Platform::MACOS) {
        asmCode << "_start:\n";
    } else {
        asmCode << "start:\n";
    }
    asmCode << "    push rbp\n";
    asmCode << "    mov rbp, rsp\n";
    asmCode << "    sub rsp, 32\n";
    
    // 生成所有语句
    for (const auto& stmt : program->children) {
        generateStatement(stmt.get());
    }
    
    // 退出
    if (platform == Platform::LINUX || platform == Platform::MACOS) {
        asmCode << "    mov rax, 60         ; sys_exit\n";
        asmCode << "    xor rdi, rdi        ; status 0\n";
        asmCode << "    syscall\n";
    } else {
        asmCode << "    xor ecx, ecx        ; exit code\n";
        asmCode << "    call ExitProcess\n";
    }
    asmCode << "\n";
    
    // 辅助函数
    generatePrintInt();
    generatePrintString();
}

void AssemblyGenerator::generateStatement(const ASTNode* node) {
    if (!node) return;
    
    if (node->nodeType == "PrintStatement") {
        generatePrintStatement(node);
    } else if (node->nodeType == "VarDeclaration") {
        generateVarDeclaration(static_cast<const VarDeclNode*>(node));
    } else if (node->nodeType == "Import" || node->nodeType == "Include" || 
               node->nodeType == "AutoImport") {
        asmCode << "    ; " << node->nodeType << " (compile-time)\n";
    } else if (node->nodeType == "ModuleAccess") {
        std::string temp = getNextLabel("temp");
        generateModuleAccess(static_cast<const ModuleAccessNode*>(node), temp);
    }
}

void AssemblyGenerator::generatePrintStatement(const ASTNode* node) {
    if (node->children.empty()) return;
    
    auto expr = node->children[0].get();
    
    if (expr->nodeType == "StringLiteral") {
        std::string strContent = static_cast<const StringLiteralNode*>(expr)->token.value;
        strContent = strContent.substr(1, strContent.length() - 2);
        std::string strLabel = getStringLabel(strContent);
        asmCode << "    mov rdi, " << strLabel << "\n";
        asmCode << "    call print_string\n";
        
    } else if (expr->nodeType == "NumberLiteral") {
        auto numNode = static_cast<const NumberLiteralNode*>(expr);
        asmCode << "    mov rdi, " << numNode->token.value << "\n";
        asmCode << "    call print_int\n";
        
    } else if (expr->nodeType == "Identifier") {
        auto varName = static_cast<const IdentifierNode*>(expr)->token.value;
        asmCode << "    mov rdi, [" << varName << "]\n";
        asmCode << "    call print_int\n";
        
    } else if (expr->nodeType == "ModuleAccess") {
        std::string temp = getNextLabel("temp");
        generateModuleAccess(static_cast<const ModuleAccessNode*>(expr), temp);
        asmCode << "    mov rdi, " << temp << "\n";
        asmCode << "    call print_string\n";
    }
}

void AssemblyGenerator::generateVarDeclaration(const VarDeclNode* node) {
    // 在 bss 段分配空间
    if (node->dataType == DataType::INT || node->dataType == DataType::FLOAT) {
        bssSection << node->varName << " resq 1\n";
    } else if (node->dataType == DataType::STRING) {
        bssSection << node->varName << " resq 1\n";  // 字符串指针
    }
    
    variables[node->varName] = node->varName;
    
    // 如果有初始化值
    if (!node->children.empty()) {
        auto init = node->children[0].get();
        
        if (init->nodeType == "NumberLiteral") {
            asmCode << "    mov qword [" << node->varName << "], " 
                   << static_cast<const NumberLiteralNode*>(init)->token.value << "\n";
        } else if (init->nodeType == "StringLiteral") {
            std::string strContent = static_cast<const StringLiteralNode*>(init)->token.value;
            strContent = strContent.substr(1, strContent.length() - 2);
            std::string strLabel = getStringLabel(strContent);
            asmCode << "    mov qword [" << node->varName << "], " << strLabel << "\n";
        } else if (init->nodeType == "Identifier") {
            asmCode << "    mov rax, [" << static_cast<const IdentifierNode*>(init)->token.value << "]\n";
            asmCode << "    mov [" << node->varName << "], rax\n";
        }
    }
}

void AssemblyGenerator::generateExpression(const ASTNode* node, const std::string& destReg) {
    if (!node) return;
    
    if (node->nodeType == "StringLiteral") {
        generateStringLiteral(static_cast<const StringLiteralNode*>(node), destReg);
    } else if (node->nodeType == "NumberLiteral") {
        generateNumberLiteral(static_cast<const NumberLiteralNode*>(node), destReg);
    } else if (node->nodeType == "Identifier") {
        generateIdentifier(static_cast<const IdentifierNode*>(node), destReg);
    } else if (node->nodeType == "ModuleAccess") {
        generateModuleAccess(static_cast<const ModuleAccessNode*>(node), destReg);
    }
}

void AssemblyGenerator::generateStringLiteral(const StringLiteralNode* node, const std::string& destReg) {
    std::string strContent = node->token.value.substr(1, node->token.value.length() - 2);
    std::string strLabel = getStringLabel(strContent);
    asmCode << "    mov " << destReg << ", " << strLabel << "\n";
}

void AssemblyGenerator::generateNumberLiteral(const NumberLiteralNode* node, const std::string& destReg) {
    asmCode << "    mov " << destReg << ", " << node->token.value << "\n";
}

void AssemblyGenerator::generateIdentifier(const IdentifierNode* node, const std::string& destReg) {
    asmCode << "    mov " << destReg << ", [" << node->token.value << "]\n";
}

void AssemblyGenerator::generateModuleAccess(const ModuleAccessNode* node, const std::string& destReg) {
    std::string displayText;
    
    if (node->moduleName == "math") {
        if (node->symbolName == "PI") {
            displayText = "3.14159";
        } else if (node->symbolName == "E") {
            displayText = "2.71828";
        } else if (node->symbolName == "VERSION") {
            displayText = "1.0";
        } else {
            displayText = node->moduleName + "::" + node->symbolName;
        }
    } else {
        displayText = node->moduleName + "::" + node->symbolName;
    }
    
    std::string strLabel = getStringLabel(displayText);
    asmCode << "    mov " << destReg << ", " << strLabel << "\n";
}

std::string AssemblyGenerator::generate(const std::unique_ptr<ProgramNode>& ast) {
    DebugConfig::logSection("Code Generation");
    debugLog("Generating Assembly code...");
    
    asmCode.str("");
    dataSection.str("");
    bssSection.str("");
    labelCounter = 0;
    stringCounter = 0;
    variables.clear();
    stringTable.clear();
    
    generateHeader();
    generateTextSection(ast.get());
    generateDataSection();
    generateBssSection();
    
    return asmCode.str();
}