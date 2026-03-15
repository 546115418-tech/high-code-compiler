#include "typechecker.h"

void TypeChecker::debugLog(const std::string& message) {
    DebugConfig::log("  " + message);
}

void TypeChecker::addError(const std::string& message, const Token& token) {
    std::string errorMsg = "Type Error at line " + std::to_string(token.line) + ": " + message;
    errors.push_back(errorMsg);
}

void TypeChecker::checkProgram(const std::unique_ptr<ProgramNode>& program) {
    DebugConfig::logSection("Type Checking");
    errors.clear();
    
    for (const auto& child : program->children) {
        checkStatement(child.get());
    }
    
    printResults();
}

void TypeChecker::checkStatement(ASTNode* node) {
    if (!node) return;
    
    if (node->nodeType == "VarDeclaration") {
        checkVarDeclaration(static_cast<VarDeclNode*>(node));
    } else if (node->nodeType == "PrintStatement") {
        checkPrintStatement(node);
    } else if (node->nodeType == "Import") {
        checkImportStatement(static_cast<ImportNode*>(node));
    } else if (node->nodeType == "Include") {
        checkIncludeStatement(static_cast<IncludeNode*>(node));
    } else if (node->nodeType == "ModuleAccess") {
        checkModuleAccess(static_cast<ModuleAccessNode*>(node));
    } else if (node->nodeType == "AutoImport") {
        checkAutoImport(static_cast<AutoImportNode*>(node));
    } else if (node->nodeType == "Identifier") {
        checkIdentifier(static_cast<IdentifierNode*>(node));
    }
}

void TypeChecker::checkVarDeclaration(VarDeclNode* node) {
    debugLog("Checking variable: " + node->varName + " with type: " + node->varType);
    
    if (node->dataType == DataType::UNKNOWN) {
        addError("Unknown type: " + node->varType, node->token);
        return;
    }
    
    if (!node->children.empty()) {
        auto initializer = node->children[0].get();
        DataType initType = getExpressionType(initializer);
        
        if (!typesCompatible(node->dataType, initType)) {
            addError("Type mismatch: cannot assign " + dataTypeToString(initType) + 
                    " to " + dataTypeToString(node->dataType), node->token);
        } else {
            debugLog("  Type correct: " + node->varName + " = " + dataTypeToString(initType));
        }
    }
}

void TypeChecker::checkPrintStatement(ASTNode* node) {
    if (!node->children.empty()) {
        auto expr = node->children[0].get();
        DataType exprType = getExpressionType(expr);
        debugLog("  Print expression type: " + dataTypeToString(exprType));
    }
}

void TypeChecker::checkImportStatement(ImportNode* node) {
    debugLog("Checking import: " + node->filePath);
    
    if (!PlatformAbstraction::fileExists(node->filePath)) {
        addError("Cannot open import file: " + node->filePath, node->token);
    } else {
        debugLog("  Import file exists: " + node->filePath);
    }
    
    if (!node->alias.empty()) {
        if (!std::regex_match(node->alias, std::regex("^[a-zA-Z_][a-zA-Z0-9_]*$"))) {
            addError("Invalid import alias: " + node->alias, node->token);
        }
    }
}

void TypeChecker::checkIncludeStatement(IncludeNode* node) {
    std::string headerType = node->isSystemHeader ? "system" : "user";
    debugLog("Checking " + headerType + " include: " + node->filePath);
    debugLog("  Include statement valid");
}

void TypeChecker::checkModuleAccess(ModuleAccessNode* node) {
    debugLog("Checking module access: " + node->moduleName + "::" + node->symbolName);
    
    if (!moduleExists(node->moduleName)) {
        addError("Module not found: " + node->moduleName, node->token);
        return;
    }
    
    if (!moduleExportsSymbol(node->moduleName, node->symbolName)) {
        addError("Symbol '" + node->symbolName + "' not found in module: " + node->moduleName, node->token);
        return;
    }
    
    debugLog("  Module access valid: " + node->moduleName + "::" + node->symbolName);
}

void TypeChecker::checkAutoImport(AutoImportNode* node) {
    debugLog("Checking auto-import: " + node->symbol + " from " + node->modulePath);
    
    if (!PlatformAbstraction::fileExists(node->modulePath)) {
        addError("Auto-import failed: cannot open " + node->modulePath, node->token);
        return;
    }
    
    debugLog("  Auto-import valid: " + node->symbol);
}

void TypeChecker::checkIdentifier(IdentifierNode* node) {
    debugLog("Checking identifier: " + node->token.value);
}

DataType TypeChecker::getExpressionType(ASTNode* node) {
    if (!node) return DataType::UNKNOWN;
    
    if (node->nodeType == "NumberLiteral") {
        auto numNode = static_cast<NumberLiteralNode*>(node);
        return numNode->exprType;
    } else if (node->nodeType == "StringLiteral") {
        return DataType::STRING;
    } else if (node->nodeType == "Identifier") {
        return DataType::UNKNOWN;
    } else if (node->nodeType == "ModuleAccess") {
        auto moduleNode = static_cast<ModuleAccessNode*>(node);
        if (moduleNode->moduleName == "math") {
            if (moduleNode->symbolName == "PI" || moduleNode->symbolName == "E") {
                return DataType::FLOAT;
            }
        }
        return DataType::UNKNOWN;
    }
    
    return DataType::UNKNOWN;
}

bool TypeChecker::typesCompatible(DataType expected, DataType actual) {
    if (expected == DataType::UNKNOWN || actual == DataType::UNKNOWN) {
        return true;
    }
    
    if (expected == DataType::FLOAT && actual == DataType::INT) {
        return true;
    }
    
    return expected == actual;
}

bool TypeChecker::moduleExists(const std::string& moduleName) {
    return moduleName == "math" || moduleName == "string" || moduleName == "io";
}

bool TypeChecker::moduleExportsSymbol(const std::string& moduleName, const std::string& symbol) {
    if (moduleName == "math") {
        return symbol == "PI" || symbol == "E" || symbol == "VERSION" || symbol == "square" || symbol == "circle_area";
    } else if (moduleName == "string") {
        return symbol == "length" || symbol == "concat";
    } else if (moduleName == "io") {
        return symbol == "read" || symbol == "write";
    }
    return false;
}

void TypeChecker::printResults() {
    if (errors.empty()) {
        DebugConfig::log("All type checks passed!");
    } else {
        DebugConfig::log("Found " + std::to_string(errors.size()) + " type error(s)");
        for (const auto& error : errors) {
            DebugConfig::log("  " + error);
        }
    }
}
