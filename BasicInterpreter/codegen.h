#pragma once
#include "ast.h"
#include <vector>
#include <string>

struct Tetrad {
    std::string op;
    std::string arg1;
    std::string arg2;
    std::string result;
};

class CodeGenerator {
    int tempCounter = 0;
    std::string newTemp();
public:
    static std::vector<Tetrad> allTetrads;
    static void clearTetrads();
    static void printTetrads(const std::string& filename);

    std::string genExpr(Expr* e, std::vector<Tetrad>& code);
    std::string genCond(CondExpr* c, std::vector<Tetrad>& code);
};