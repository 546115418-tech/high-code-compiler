#include "ast.h"
#include "debug.h"

void printASTToDebug(const ASTNode* node, int depth) {
    if (!node) return;
    
    std::string indent(depth * 2, ' ');
    std::string line = indent + node->nodeType;
    
    if (!node->token.value.empty()) {
        line += " [" + node->token.value + "]";
    }
    
    if (auto importNode = dynamic_cast<const ImportNode*>(node)) {
        line += " (file: " + importNode->filePath;
        if (!importNode->alias.empty()) {
            line += ", alias: " + importNode->alias;
        }
        line += ")";
    } else if (auto includeNode = dynamic_cast<const IncludeNode*>(node)) {
        line += " (file: " + includeNode->filePath
             + ", system: " + (includeNode->isSystemHeader ? "yes" : "no") + ")";
    } else if (auto varNode = dynamic_cast<const VarDeclNode*>(node)) {
        line += " (name: " + varNode->varName + ", type: " + varNode->varType + ")";
    } else if (auto moduleNode = dynamic_cast<const ModuleAccessNode*>(node)) {
        line += " (module: " + moduleNode->moduleName 
             + ", symbol: " + moduleNode->symbolName + ")";
    } else if (auto autoImportNode = dynamic_cast<const AutoImportNode*>(node)) {
        line += " (module: " + autoImportNode->modulePath
             + ", symbol: " + autoImportNode->symbol + ")";
    }
    
    DebugConfig::log(line);
    
    for (const auto& child : node->children) {
        printASTToDebug(child.get(), depth + 1);
    }
}
