#include "parser.h"

SyntaxParser::SyntaxParser(std::vector<Token> t, ModulePreprocessor* preprocessor) 
    : tokens(std::move(t)), modulePreprocessor(preprocessor) {
    root = std::make_unique<ProgramNode>();
}

std::vector<std::unique_ptr<ASTNode>>& SyntaxParser::getAutoImports() {
    return autoImports;
}

void SyntaxParser::debugLog(const std::string& message) {
    DebugConfig::log("  " + message);
}

bool SyntaxParser::isAtEnd() { 
    return current >= tokens.size(); 
}

Token SyntaxParser::peek() { 
    return isAtEnd() ? Token{TokenType::UNKNOWN, "", 0, 0} : tokens[current]; 
}

Token SyntaxParser::previous() { 
    return tokens[current - 1]; 
}

Token SyntaxParser::advance() { 
    if (!isAtEnd()) current++; 
    return previous(); 
}

bool SyntaxParser::check(TokenType type) { 
    return !isAtEnd() && peek().type == type; 
}

bool SyntaxParser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

std::unique_ptr<ProgramNode> SyntaxParser::parse() {
    DebugConfig::logSection("Syntax Analysis");
    try {
        while (!isAtEnd()) {
            auto stmt = parseStatement();
            if (stmt) {
                root->addChild(std::move(stmt));
            } else {
                advance();
            }
        }
        DebugConfig::log("Syntax analysis successful!");
        return std::move(root);
    } catch (const std::exception& e) {
        DebugConfig::log("Parsing failed: " + std::string(e.what()));
        return nullptr;
    }
}

std::unique_ptr<ASTNode> SyntaxParser::parseStatement() {
    if (isAtEnd()) return nullptr;
    
    try {
        if (peek().type == TokenType::PRINT) {
            advance();
            return parsePrintStatement();
        } else if (peek().type == TokenType::KEYWORD && peek().value == "var") {
            advance();
            return parseVarDeclaration();
        } else if (peek().type == TokenType::IMPORT) {
            advance();
            return parseImportStatement();
        } else if (peek().type == TokenType::INCLUDE) {
            advance();
            return parseIncludeStatement();
        } else {
            std::cerr << "Unexpected statement: " << peek().value << " - skipping" << std::endl;
            advance();
            return nullptr;
        }
    } catch (const std::exception& e) {
        std::cerr << "Parse error: " << e.what() << std::endl;
        return nullptr;
    }
}

std::unique_ptr<ASTNode> SyntaxParser::parsePrintStatement() {
    Token printToken = previous();
    
    if (isAtEnd()) {
        throw std::runtime_error("Print statement must be followed by an expression");
    }
    
    auto expression = parseExpression();
    if (!expression) {
        throw std::runtime_error("Invalid expression in print statement");
    }
    
    debugLog("Parsed print statement: " + expression->token.value);
    return std::make_unique<PrintNode>(printToken, std::move(expression));
}

std::unique_ptr<ASTNode> SyntaxParser::parseVarDeclaration() {
    Token varToken = previous();
    
    if (!check(TokenType::IDENTIFIER)) {
        throw std::runtime_error("Variable declaration must have a name");
    }
    Token nameToken = advance();
    std::string varName = nameToken.value;
    
    if (!check(TokenType::TYPE)) {
        throw std::runtime_error("Variable declaration must have a type");
    }
    Token typeToken = advance();
    std::string varType = typeToken.value;
    
    std::unique_ptr<ASTNode> initializer = nullptr;
    
    if (check(TokenType::OPERATOR) && peek().value == "=") {
        advance();
        initializer = parseExpression();
    }
    
    debugLog("Parsed var declaration: " + varName + " " + varType);
    return std::make_unique<VarDeclNode>(varToken, varName, varType, std::move(initializer));
}

std::unique_ptr<ASTNode> SyntaxParser::parseImportStatement() {
    Token importToken = previous();
    
    if (!check(TokenType::STRING)) {
        throw std::runtime_error("Import must be followed by file path string");
    }
    
    Token fileToken = advance();
    std::string filePath = fileToken.value.substr(1, fileToken.value.length() - 2);
    std::string alias = "";
    
    if (match(TokenType::KEYWORD) && previous().value == "as") {
        if (!check(TokenType::IDENTIFIER)) {
            throw std::runtime_error("Expected identifier after 'as'");
        }
        Token aliasToken = advance();
        alias = aliasToken.value;
    }
    
    debugLog("Parsed import: " + filePath + (alias.empty() ? "" : " as " + alias));
    return std::make_unique<ImportNode>(importToken, filePath, alias);
}

std::unique_ptr<ASTNode> SyntaxParser::parseIncludeStatement() {
    Token includeToken = previous();
    
    bool isSystemHeader = false;
    std::string filePath = "";
    
    if (check(TokenType::STRING)) {
        Token fileToken = advance();
        filePath = fileToken.value.substr(1, fileToken.value.length() - 2);
        isSystemHeader = false;
    } else if (peek().value == "<") {
        advance();
        
        if (!check(TokenType::IDENTIFIER)) {
            throw std::runtime_error("Expected filename after '<'");
        }
        
        Token fileToken = advance();
        filePath = fileToken.value;
        
        if (!check(TokenType::OPERATOR) || peek().value != ">") {
            throw std::runtime_error("Expected '>' to close include");
        }
        advance();
        
        isSystemHeader = true;
    } else {
        throw std::runtime_error("Include must be followed by file path in \"\" or <>");
    }
    
    std::string debugMsg = "Parsed include: ";
    if (isSystemHeader) {
        debugMsg += "<" + filePath + ">";
    } else {
        debugMsg += "\"" + filePath + "\"";
    }
    debugLog(debugMsg);
    
    return std::make_unique<IncludeNode>(includeToken, filePath, isSystemHeader);
}

std::unique_ptr<ASTNode> SyntaxParser::parseExpression() {
    if (check(TokenType::NUMBER)) {
        Token numToken = advance();
        return std::make_unique<NumberLiteralNode>(numToken);
    } else if (check(TokenType::STRING)) {
        Token strToken = advance();
        return std::make_unique<StringLiteralNode>(strToken);
    } else if (check(TokenType::IDENTIFIER)) {
        return parseIdentifierOrModuleAccess();
    } else {
        return nullptr;
    }
}

std::unique_ptr<ASTNode> SyntaxParser::parseIdentifierOrModuleAccess() {
    Token firstToken = advance();
    
    if (check(TokenType::OPERATOR) && peek().value == "::") {
        advance();
        
        if (!check(TokenType::IDENTIFIER)) {
            throw std::runtime_error("Expected identifier after '::'");
        }
        
        Token secondToken = advance();
        
        if (modulePreprocessor) {
            auto moduleInfo = modulePreprocessor->findModuleByName(firstToken.value);
            if (!moduleInfo) {
                std::string modulePath = findModuleFile(firstToken.value);
                if (!modulePath.empty()) {
                    auto autoImport = std::make_unique<AutoImportNode>(
                        firstToken, modulePath, firstToken.value);
                    autoImports.push_back(std::move(autoImport));
                    
                    debugLog("Auto-imported module: " + firstToken.value + " from " + modulePath);
                }
            }
        }
        
        debugLog("Parsed module access: " + firstToken.value + "::" + secondToken.value);
        return std::make_unique<ModuleAccessNode>(firstToken, secondToken);
    }
    
    if (modulePreprocessor) {
        auto moduleInfo = modulePreprocessor->findModuleContainingSymbol(firstToken.value);
        if (moduleInfo) {
            auto autoImport = std::make_unique<AutoImportNode>(
                firstToken, moduleInfo->filePath, firstToken.value);
            autoImports.push_back(std::move(autoImport));
            
            debugLog("Auto-imported symbol: " + firstToken.value + " from " + moduleInfo->name);
        }
    }
    
    return std::make_unique<IdentifierNode>(firstToken);
}

std::string SyntaxParser::findModuleFile(const std::string& moduleName) {
    if (moduleName == "math") return "math.hc";
    if (moduleName == "string") return "string.hc"; 
    if (moduleName == "io") return "io.hc";
    return "";
}
