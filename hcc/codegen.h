#ifndef CODEGEN_H
#define CODEGEN_H

#include <sstream>
#include <iomanip>
#include <string>
#include <map>
#include <vector>
#include <memory>
#include "ast.h"
#include "datatype.h"
#include "platform.h"
#include "debug.h"

// 汇编代码生成器类
class AssemblyGenerator {
private:
    std::ostringstream asmCode;
    std::ostringstream dataSection;
    std::ostringstream bssSection;
    int labelCounter = 0;
    int stringCounter = 0;
    std::map<std::string, std::string> variables;
    std::map<std::string, std::string> stringTable;
    Platform platform;
    
    void debugLog(const std::string& message);
    
    // 汇编生成辅助函数
    std::string getNextLabel(const std::string& prefix);
    std::string getStringLabel(const std::string& str);
    std::string escapeString(const std::string& str);
    
    // 生成阶段
    void generateHeader();
    void generateDataSection();
    void generateBssSection();
    void generateTextSection(const ProgramNode* program);
    
    // 语句生成
    void generateStatement(const ASTNode* node);
    void generatePrintStatement(const ASTNode* node);
    void generateVarDeclaration(const VarDeclNode* node);
    
    // 表达式生成 - 注意这里改为返回 void 并接受目标寄存器参数
    void generateExpression(const ASTNode* node, const std::string& destReg);
    void generateStringLiteral(const StringLiteralNode* node, const std::string& destReg);
    void generateNumberLiteral(const NumberLiteralNode* node, const std::string& destReg);
    void generateIdentifier(const IdentifierNode* node, const std::string& destReg);
    void generateModuleAccess(const ModuleAccessNode* node, const std::string& destReg);
    
    // 平台特定的系统调用
    void generatePrintInt();
    void generatePrintString();

public:
    AssemblyGenerator();
    
    // 生成汇编代码
    std::string generate(const std::unique_ptr<ProgramNode>& ast);
};

#endif // CODEGEN_H