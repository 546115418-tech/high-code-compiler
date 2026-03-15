#ifndef AST_H
#define AST_H

#include <string>
#include <vector>
#include <memory>
#include "token.h"
#include "datatype.h"

// AST 节点基类
struct ASTNode {
    std::string nodeType;
    Token token;
    std::vector<std::unique_ptr<ASTNode>> children;
    DataType exprType = DataType::UNKNOWN;
    
    ASTNode(const std::string& type, const Token& tok) : nodeType(type), token(tok) {}
    virtual ~ASTNode() = default;
    
    void addChild(std::unique_ptr<ASTNode> child) {
        children.push_back(std::move(child));
    }
};

// 程序根节点
struct ProgramNode : ASTNode {
    ProgramNode() : ASTNode("Program", Token{TokenType::UNKNOWN, "", 0, 0}) {}
};

// Print 语句节点
struct PrintNode : ASTNode {
    PrintNode(const Token& tok, std::unique_ptr<ASTNode> expr) 
        : ASTNode("PrintStatement", tok) {
        addChild(std::move(expr));
    }
};

// 变量声明节点
struct VarDeclNode : ASTNode {
    std::string varName;
    std::string varType;
    DataType dataType;
    
    VarDeclNode(const Token& tok, const std::string& name, const std::string& type, 
                std::unique_ptr<ASTNode> init = nullptr)
        : ASTNode("VarDeclaration", tok), varName(name), varType(type) {
        dataType = tokenTypeToDataType(type);
        if (init) {
            addChild(std::move(init));
        }
    }
};

// 字符串字面量节点
struct StringLiteralNode : ASTNode {
    StringLiteralNode(const Token& tok) : ASTNode("StringLiteral", tok) {
        exprType = DataType::STRING;
    }
};

// 数字字面量节点
struct NumberLiteralNode : ASTNode {
    NumberLiteralNode(const Token& tok) : ASTNode("NumberLiteral", tok) {
        if (tok.value.find('.') != std::string::npos) {
            exprType = DataType::FLOAT;
        } else {
            exprType = DataType::INT;
        }
    }
};

// 标识符节点
struct IdentifierNode : ASTNode {
    IdentifierNode(const Token& tok) : ASTNode("Identifier", tok) {}
};

// Import 节点
struct ImportNode : ASTNode {
    std::string filePath;
    std::string alias;
    
    ImportNode(const Token& tok, const std::string& path, const std::string& alias = "")
        : ASTNode("Import", tok), filePath(path), alias(alias) {}
};

// Include 节点
struct IncludeNode : ASTNode {
    std::string filePath;
    bool isSystemHeader;
    
    IncludeNode(const Token& tok, const std::string& path, bool system = false)
        : ASTNode("Include", tok), filePath(path), isSystemHeader(system) {}
};

// 模块访问节点
struct ModuleAccessNode : ASTNode {
    std::string moduleName;
    std::string symbolName;
    
    ModuleAccessNode(const Token& moduleToken, const Token& symbolToken)
        : ASTNode("ModuleAccess", symbolToken), 
          moduleName(moduleToken.value),
          symbolName(symbolToken.value) {}
};

// 自动导入节点
struct AutoImportNode : ASTNode {
    std::string modulePath;
    std::string symbol;
    
    AutoImportNode(const Token& tok, const std::string& path, const std::string& sym)
        : ASTNode("AutoImport", tok), modulePath(path), symbol(sym) {}
};

// AST 打印函数声明
void printASTToDebug(const ASTNode* node, int depth = 0);

#endif // AST_H
