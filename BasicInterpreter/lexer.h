#pragma once
#include "token.h"
#include <vector>
#include <string>

class Lexer {
    std::string source;
    size_t pos = 0;
    int line = 1;
    std::vector<Token> tokens;

public:
    explicit Lexer(const std::string& src);
    std::vector<Token> tokenize();
    void generateReport(const std::string& filename) const;

private:
    void skipSpaces();
    void skipComment();
    Token readNumber();
    std::string readIdentifier();
    TokenType keywordType(const std::string& s);
    bool isKeyword(const std::string& s);
    bool isValidIdentifier(const std::string& s);
};