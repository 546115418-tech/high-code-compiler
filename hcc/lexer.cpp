#include "lexer.h"
#include <regex>
#include <cctype>

// 正则表达式模式
std::vector<std::regex> patterns = {
    std::regex(R"(^\"[^\"]*\")"),                    // 字符串
    std::regex(R"(^//[^\n]*)"),                      // 注释
    std::regex(R"(^\bprint\b)"),                     // print 关键字
    std::regex(R"(^\bvar\b)"),                       // var 关键字
    std::regex(R"(^\b(if|else|while|for|return|func|as)\b)"), // 其他关键字
    std::regex(R"(^\b(import|include)\b)"),          // import, include
    std::regex(R"(^<[^>]*>)"),                       // 类型
    std::regex(R"(^\b([0-9]+\.?[0-9]*)\b)"),         // 数字
    std::regex(R"(^[a-zA-Z_][a-zA-Z0-9_]*)"),        // 标识符
    std::regex(R"(^::)"),                            // 模块访问运算符
    std::regex(R"(^[=+\-*/%<>])"),                   // 运算符
    std::regex(R"(^[();{},])")                       // 分隔符
};

std::vector<Token> Lexer(const std::string& line, int lineNum) {
    std::vector<Token> lineTokens;
    int pos = 0;
    int length = line.length();
    
    while (pos < length) {
        while (pos < length && std::isspace(static_cast<unsigned char>(line[pos]))) {
            pos++;
        }
        if (pos >= length) break;
        
        bool matched = false;
        std::string remaining = line.substr(pos);
        
        for (size_t i = 0; i < patterns.size(); ++i) {
            const auto& pattern = patterns[i];
            std::smatch match;
            
            if (std::regex_search(remaining, match, pattern) && match.position() == 0) {
                std::string matchedStr = match.str();
                TokenType type = TokenType::UNKNOWN;
                
                switch (i) {
                    case 0: type = TokenType::STRING; break;
                    case 1: type = TokenType::COMMENT; break;
                    case 2: type = TokenType::PRINT; break;
                    case 3: type = TokenType::KEYWORD; break;
                    case 4: type = TokenType::KEYWORD; break;
                    case 5: 
                        if (matchedStr == "import") type = TokenType::IMPORT;
                        else if (matchedStr == "include") type = TokenType::INCLUDE;
                        else type = TokenType::KEYWORD;
                        break;
                    case 6: type = TokenType::TYPE; break;
                    case 7: type = TokenType::NUMBER; break;
                    case 8: type = TokenType::IDENTIFIER; break;
                    case 9: type = TokenType::OPERATOR; break;
                    case 10: type = TokenType::OPERATOR; break;
                    case 11: type = TokenType::DELIMITER; break;
                    default: type = TokenType::UNKNOWN; break;
                }
                
                if (type == TokenType::COMMENT) {
                    return lineTokens;
                } else if (type != TokenType::UNKNOWN) {
                    lineTokens.push_back(Token(type, matchedStr, pos, lineNum));
                    pos += matchedStr.length();
                    matched = true;
                    break;
                }
            }
        }
        
        if (!matched) {
            pos++;
        }
    }
    
    return lineTokens;
}
