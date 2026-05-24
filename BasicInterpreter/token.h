#pragma once
#include <string>

enum class TokenType {
    NUMBER, ID,
    LET, INPUT, PRINT, WHILE, WEND, END,
    PLUS, MINUS, STAR, SLASH,
    ASSIGN, EQ, LT, GT, LE, GE, NE,
    LPAREN, RPAREN, COMMA, EOL,
    REM, GOTO, IF, THEN, RND, LABEL,
    UNKNOWN, END_OF_FILE
};

struct Token {
    TokenType type;
    std::string value;
    int line;
};