#ifndef TOKEN_H
#define TOKEN_H

#include <string>

// Token 类型定义
enum class TokenType {
    KEYWORD, IDENTIFIER, TYPE, OPERATOR, NUMBER, 
    STRING, PRINT, ASM, DELIMITER, COMMENT, UNKNOWN,
    IMPORT, INCLUDE
};

// Token 结构
struct Token {
    TokenType type;
    std::string value;
    int position;
    int line;
    
    Token(TokenType t, const std::string& v, int p, int l)
        : type(t), value(v), position(p), line(l) {}
};

#endif // TOKEN_H
