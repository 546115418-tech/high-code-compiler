#ifndef TYPECHECKER_H
#define TYPECHECKER_H

#include <vector>
#include <string>
#include <regex>
#include "ast.h"
#include "datatype.h"
#include "platform.h"
#include "debug.h"

// 类型检查器类
class TypeChecker {
private:
    std::vector<std::string> errors;
    
    void debugLog(const std::string& message);
    void addError(const std::string& message, const Token& token);
    
    void checkStatement(ASTNode* node);
    void checkVarDeclaration(VarDeclNode* node);
    void checkPrintStatement(ASTNode* node);
    void checkImportStatement(ImportNode* node);
    void checkIncludeStatement(IncludeNode* node);
    void checkModuleAccess(ModuleAccessNode* node);
    void checkAutoImport(AutoImportNode* node);
    void checkIdentifier(IdentifierNode* node);
    
    DataType getExpressionType(ASTNode* node);
    bool typesCompatible(DataType expected, DataType actual);
    bool moduleExists(const std::string& moduleName);
    bool moduleExportsSymbol(const std::string& moduleName, const std::string& symbol);
    
    void printResults();

public:
    void checkProgram(const std::unique_ptr<ProgramNode>& program);
};

#endif // TYPECHECKER_H
