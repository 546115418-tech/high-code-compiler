#ifndef PARSER_H
#define PARSER_H

#include <vector>
#include <memory>
#include <stdexcept>
#include <iostream>
#include "token.h"
#include "ast.h"
#include "module.h"
#include "debug.h"

// 语法分析器类
class SyntaxParser {
private:
    std::vector<Token> tokens;
    size_t current = 0;
    std::unique_ptr<ProgramNode> root;
    ModulePreprocessor* modulePreprocessor;
    std::vector<std::unique_ptr<ASTNode>> autoImports;

    void debugLog(const std::string& message);
    
    bool isAtEnd();
    Token peek();
    Token previous();
    Token advance();
    bool check(TokenType type);
    bool match(TokenType type);
    
    std::unique_ptr<ASTNode> parseStatement();
    std::unique_ptr<ASTNode> parsePrintStatement();
    std::unique_ptr<ASTNode> parseVarDeclaration();
    std::unique_ptr<ASTNode> parseImportStatement();
    std::unique_ptr<ASTNode> parseIncludeStatement();
    std::unique_ptr<ASTNode> parseExpression();
    std::unique_ptr<ASTNode> parseIdentifierOrModuleAccess();
    
    std::string findModuleFile(const std::string& moduleName);

public:
    SyntaxParser(std::vector<Token> t, ModulePreprocessor* preprocessor = nullptr);
    
    std::vector<std::unique_ptr<ASTNode>>& getAutoImports();
    
    std::unique_ptr<ProgramNode> parse();
};

#endif // PARSER_H
