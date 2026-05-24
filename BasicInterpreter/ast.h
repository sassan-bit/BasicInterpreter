#pragma once
#include <string>
#include <vector>

struct Expr {
    virtual ~Expr() = default;
};

struct NumberExpr : Expr {
    int val;
    NumberExpr(int v) : val(v) {}
};

struct IdExpr : Expr {
    std::string name;
    IdExpr(const std::string& n) : name(n) {}
};

struct RndExpr : Expr {};

struct BinaryExpr : Expr {
    char op;
    Expr* left;
    Expr* right;
    BinaryExpr(char o, Expr* l, Expr* r) : op(o), left(l), right(r) {}
    ~BinaryExpr() { delete left; delete right; }
};

struct UnaryExpr : Expr {
    char op;
    Expr* operand;
    UnaryExpr(char o, Expr* e) : op(o), operand(e) {}
    ~UnaryExpr() { delete operand; }
};

enum RelOp { REL_LT, REL_GT, REL_LE, REL_GE, REL_EQ, REL_NE, REL_NONE };

struct CondExpr {
    Expr* left;
    RelOp op;
    Expr* right;
    CondExpr(Expr* l, RelOp o, Expr* r) : left(l), op(o), right(r) {}
    ~CondExpr() { delete left; if (right) delete right; }
};

struct Stmt {
    virtual ~Stmt() = default;
};

struct AssignStmt : Stmt {
    std::string id;
    Expr* expr;
    AssignStmt(const std::string& i, Expr* e) : id(i), expr(e) {}
    ~AssignStmt() { delete expr; }
};

struct InputStmt : Stmt {
    std::string id;
    InputStmt(const std::string& i) : id(i) {}
};

struct PrintStmt : Stmt {
    std::vector<Expr*> exprs;
    ~PrintStmt() { for (auto e : exprs) delete e; }
};

struct WhileStmt : Stmt {
    CondExpr* cond;
    std::vector<Stmt*> body;
    WhileStmt(CondExpr* c) : cond(c) {}
    ~WhileStmt() { delete cond; for (auto s : body) delete s; }
};

struct GotoStmt : Stmt {
    std::string label;
    GotoStmt(const std::string& l) : label(l) {}
};

struct IfStmt : Stmt {
    CondExpr* cond;
    Stmt* thenStmt;
    IfStmt(CondExpr* c, Stmt* t) : cond(c), thenStmt(t) {}
    ~IfStmt() { delete cond; delete thenStmt; }
};

struct EndStmt : Stmt {};