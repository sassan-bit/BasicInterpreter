#include "codegen.h"
#include <stdexcept>
#include <fstream>
#include <iomanip>

std::vector<Tetrad> CodeGenerator::allTetrads;

void CodeGenerator::clearTetrads() { allTetrads.clear(); }

void CodeGenerator::printTetrads(const std::string& filename) {
    std::ofstream out(filename);
    if (!out) return;
    out << "Семантических ошибок не обнаружено\n\n";
    out << "\t\t\tТетрады\n";
    out << "  Номер        Операция         Арг1       Арг2         Результат\n";
    for (size_t i = 0; i < allTetrads.size(); ++i) {
        const auto& t = allTetrads[i];
        out << std::setw(6) << i << "              "
            << std::setw(8) << t.op << "         "
            << std::setw(3) << t.arg1 << "       "
            << std::setw(3) << t.arg2 << "         "
            << t.result << "\n";
    }
}

std::string CodeGenerator::newTemp() { return "t" + std::to_string(tempCounter++); }

std::string CodeGenerator::genExpr(Expr* e, std::vector<Tetrad>& code) {
    if (auto* rnd = dynamic_cast<RndExpr*>(e)) {
        std::string t = newTemp();
        Tetrad tet = { "RND", "", "", t };
        code.push_back(tet); allTetrads.push_back(tet);
        return t;
    }
    if (auto num = dynamic_cast<NumberExpr*>(e)) {
        std::string t = newTemp();
        Tetrad tet = { "LOADI", std::to_string(num->val), "", t };
        code.push_back(tet); allTetrads.push_back(tet);
        return t;
    }
    if (auto id = dynamic_cast<IdExpr*>(e)) {
        std::string t = newTemp();
        Tetrad tet = { "LOAD", id->name, "", t };
        code.push_back(tet); allTetrads.push_back(tet);
        return t;
    }
    if (auto bin = dynamic_cast<BinaryExpr*>(e)) {
        std::string left = genExpr(bin->left, code);
        std::string right = genExpr(bin->right, code);
        std::string t = newTemp();
        std::string opstr;
        switch (bin->op) {
        case '+': opstr = "ADD"; break;
        case '-': opstr = "SUB"; break;
        case '*': opstr = "MUL"; break;
        case '/': opstr = "DIV"; break;
        }
        Tetrad tet = { opstr, left, right, t };
        code.push_back(tet); allTetrads.push_back(tet);
        return t;
    }
    if (auto un = dynamic_cast<UnaryExpr*>(e)) {
        if (un->op == '-') {
            std::string opnd = genExpr(un->operand, code);
            std::string t = newTemp();
            Tetrad tet = { "NEG", opnd, "", t };
            code.push_back(tet); allTetrads.push_back(tet);
            return t;
        }
    }
    throw std::runtime_error("Code generation: unknown expression type");
}

std::string CodeGenerator::genCond(CondExpr* c, std::vector<Tetrad>& code) {
    if (c->op == REL_NONE) {
        std::string res = genExpr(c->left, code);
        std::string t = newTemp();
        Tetrad tet = { "NEQ0", res, "", t };
        code.push_back(tet); allTetrads.push_back(tet);
        return t;
    }
    else {
        std::string left = genExpr(c->left, code);
        std::string right = genExpr(c->right, code);
        std::string t = newTemp();
        std::string opcode;
        switch (c->op) {
        case REL_LT: opcode = "LT"; break;
        case REL_GT: opcode = "GT"; break;
        case REL_LE: opcode = "LE"; break;
        case REL_GE: opcode = "GE"; break;
        case REL_EQ: opcode = "EQ"; break;
        case REL_NE: opcode = "NE"; break;
        default: throw std::runtime_error("Unknown rel op");
        }
        Tetrad tet = { opcode, left, right, t };
        code.push_back(tet); allTetrads.push_back(tet);
        return t;
    }
}