#ifndef LEXER_H
#define LEXER_H

#include <vector>
#include <string>
#include "token.h"

// 词法分析器 - 分析单行代码
std::vector<Token> Lexer(const std::string& line, int lineNum);

#endif // LEXER_H
