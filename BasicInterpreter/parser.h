#pragma once
#include "token.h"
#include "ast.h"
#include <vector>
#include <string>

class Parser {
    std::vector<Token> tokens;
    size_t current = 0;
public:
    explicit Parser(const std::vector<Token>& toks);
    std::vector<Stmt*> parseProgram();
    void printTree(const std::string& filename, const std::vector<Stmt*>& stmts);

private:
    Stmt* parseStatement();
    bool parseLet(Stmt*& stmt);
    bool parseInput(Stmt*& stmt);
    bool parsePrint(Stmt*& stmt);
    bool parseWhile(Stmt*& stmt);
    bool parseGoto(Stmt*& stmt);
    bool parseIf(Stmt*& stmt);
    bool parseEnd(Stmt*& stmt);

    CondExpr* parseCondExpr();
    Expr* parseExpr();
    Expr* parseTerm();
    Expr* parseFactor();

    bool match(TokenType type);
    Token peek() const;
    int save();
    void restore(int pos);
    [[noreturn]] void error(const std::string& expected);
};