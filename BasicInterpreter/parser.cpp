#include "parser.h"
#include <stdexcept>
#include <fstream>

Parser::Parser(const std::vector<Token>& toks) : tokens(toks) {}

std::vector<Stmt*> Parser::parseProgram() {
    std::vector<Stmt*> stmts;
    while (current < tokens.size() && tokens[current].type == TokenType::EOL)
        current++;
    while (current < tokens.size() && tokens[current].type != TokenType::END_OF_FILE) {
        // Пропускаем метки (они не создают отдельных операторов)
        if (tokens[current].type == TokenType::LABEL) {
            current++; // пропускаем имя метки
            if (current < tokens.size() && tokens[current].type == TokenType::EOL)
                current++;
            continue;
        }
        Stmt* s = parseStatement();
        if (!s) error("statement");
        stmts.push_back(s);
        while (current < tokens.size() && tokens[current].type == TokenType::EOL)
            current++;
    }
    return stmts;
}

Stmt* Parser::parseStatement() {
    Stmt* result = nullptr;
    int saved = save();
    if (parseLet(result))   return result; else restore(saved);
    if (parseInput(result)) return result; else restore(saved);
    if (parsePrint(result)) return result; else restore(saved);
    if (parseWhile(result)) return result; else restore(saved);
    if (parseIf(result))    return result; else restore(saved);
    if (parseGoto(result))  return result; else restore(saved);
    if (parseEnd(result))   return result; else restore(saved);
    return nullptr;
}

bool Parser::parseLet(Stmt*& stmt) {
    if (!match(TokenType::LET)) return false;
    if (peek().type != TokenType::ID) error("identifier after LET");
    std::string var = tokens[current].value; current++;
    if (!match(TokenType::EQ)) error("'=' in LET");
    Expr* expr = parseExpr();
    if (!expr) error("expression after '='");
    stmt = new AssignStmt(var, expr);
    return true;
}

bool Parser::parseInput(Stmt*& stmt) {
    if (!match(TokenType::INPUT)) return false;
    if (peek().type != TokenType::ID) error("identifier after INPUT");
    stmt = new InputStmt(tokens[current].value);
    current++;
    return true;
}

bool Parser::parsePrint(Stmt*& stmt) {
    if (!match(TokenType::PRINT)) return false;
    std::vector<Expr*> exprs;
    do {
        Expr* e = parseExpr();
        if (!e) error("expression in PRINT");
        exprs.push_back(e);
    } while (match(TokenType::COMMA));
    auto* ps = new PrintStmt();
    ps->exprs = exprs;
    stmt = ps;
    return true;
}

bool Parser::parseWhile(Stmt*& stmt) {
    int saved = save();
    if (!match(TokenType::WHILE)) return false;
    CondExpr* cond = parseCondExpr();
    if (!cond) { restore(saved); return false; }
    if (!match(TokenType::EOL)) { delete cond; restore(saved); return false; }
    std::vector<Stmt*> body;
    while (current < tokens.size() && tokens[current].type != TokenType::WEND) {
        while (current < tokens.size() && tokens[current].type == TokenType::LABEL) {
            current++; // пропускаем метки внутри цикла
            if (current < tokens.size() && tokens[current].type == TokenType::EOL)
                current++;
        }
        Stmt* s = parseStatement();
        if (!s) {
            for (auto x : body) delete x; delete cond;
            restore(saved); return false;
        }
        body.push_back(s);
        if (current < tokens.size() && tokens[current].type == TokenType::EOL)
            current++;
        else if (tokens[current].type != TokenType::WEND) {
            for (auto x : body) delete x; delete cond;
            restore(saved); return false;
        }
    }
    if (!match(TokenType::WEND)) {
        for (auto x : body) delete x; delete cond;
        restore(saved); return false;
    }
    auto* ws = new WhileStmt(cond);
    ws->body = body;
    stmt = ws;
    return true;
}

bool Parser::parseGoto(Stmt*& stmt) {
    if (!match(TokenType::GOTO)) return false;
    if (peek().type != TokenType::ID) error("label name after GOTO");
    stmt = new GotoStmt(tokens[current].value);
    current++;
    return true;
}

bool Parser::parseIf(Stmt*& stmt) {
    if (!match(TokenType::IF)) return false;
    CondExpr* cond = parseCondExpr();
    if (!cond) return false;
    if (!match(TokenType::THEN)) { delete cond; return false; }
    Stmt* thenStmt = parseStatement();
    if (!thenStmt) { delete cond; return false; }
    stmt = new IfStmt(cond, thenStmt);
    return true;
}

bool Parser::parseEnd(Stmt*& stmt) {
    if (match(TokenType::END)) {
        stmt = new EndStmt();
        return true;
    }
    return false;
}

CondExpr* Parser::parseCondExpr() {
    Expr* left = parseExpr();
    if (!left) return nullptr;
    RelOp op = REL_NONE; Expr* right = nullptr;
    if (match(TokenType::LT)) op = REL_LT;
    else if (match(TokenType::GT)) op = REL_GT;
    else if (match(TokenType::LE)) op = REL_LE;
    else if (match(TokenType::GE)) op = REL_GE;
    else if (match(TokenType::EQ)) op = REL_EQ;
    else if (match(TokenType::NE)) op = REL_NE;
    if (op != REL_NONE) {
        right = parseExpr();
        if (!right) { delete left; return nullptr; }
        return new CondExpr(left, op, right);
    }
    return new CondExpr(left, REL_NONE, nullptr);
}

Expr* Parser::parseExpr() {
    Expr* left = parseTerm();
    if (!left) return nullptr;
    while (current < tokens.size() &&
        (tokens[current].type == TokenType::PLUS ||
            tokens[current].type == TokenType::MINUS)) {
        char op = (tokens[current].type == TokenType::PLUS) ? '+' : '-';
        current++;
        Expr* right = parseTerm();
        if (!right) { delete left; error("expression after operator"); }
        left = new BinaryExpr(op, left, right);
    }
    return left;
}

Expr* Parser::parseTerm() {
    Expr* left = parseFactor();
    if (!left) return nullptr;
    while (current < tokens.size() &&
        (tokens[current].type == TokenType::STAR ||
            tokens[current].type == TokenType::SLASH)) {
        char op = (tokens[current].type == TokenType::STAR) ? '*' : '/';
        current++;
        Expr* right = parseFactor();
        if (!right) { delete left; error("expression after operator"); }
        left = new BinaryExpr(op, left, right);
    }
    return left;
}

Expr* Parser::parseFactor() {
    if (match(TokenType::NUMBER))
        return new NumberExpr(std::stoi(tokens[current - 1].value));
    if (match(TokenType::RND))
        return new RndExpr();
    if (match(TokenType::ID))
        return new IdExpr(tokens[current - 1].value);
    if (match(TokenType::LPAREN)) {
        Expr* e = parseExpr();
        if (!e) error("expression inside parentheses");
        if (!match(TokenType::RPAREN)) { delete e; error("')'"); }
        return e;
    }
    if (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        char unary_op = tokens[current - 1].type == TokenType::PLUS ? '+' : '-';
        Expr* operand = parseFactor();
        if (!operand) error("expression after unary operator");
        if (unary_op == '-') return new UnaryExpr('-', operand);
        else return operand;
    }
    return nullptr;
}

bool Parser::match(TokenType type) {
    if (current < tokens.size() && tokens[current].type == type) {
        current++; return true;
    }
    return false;
}

Token Parser::peek() const {
    if (current >= tokens.size())
        throw std::runtime_error("Unexpected end of file");
    return tokens[current];
}

int Parser::save() { return current; }
void Parser::restore(int pos) { current = pos; }

void Parser::error(const std::string& expected) {
    int line = current < tokens.size() ? tokens[current].line : tokens.back().line;
    throw std::runtime_error("Parse error at line " + std::to_string(line) +
        ": expected " + expected);
}

// ---------- Вспомогательные функции для печати дерева ----------
static void printExpr(std::ofstream& out, Expr* e, int depth) {
    std::string indent(depth, ' ');
    if (auto* num = dynamic_cast<NumberExpr*>(e))
        out << indent << "'--- " << num->val << "\n";
    else if (auto* id = dynamic_cast<IdExpr*>(e))
        out << indent << "'--- " << id->name << "\n";
    else if (auto* rnd = dynamic_cast<RndExpr*>(e))
        out << indent << "'--- RND()\n";
    else if (auto* bin = dynamic_cast<BinaryExpr*>(e)) {
        out << indent << "|--- " << bin->op << "\n";
        printExpr(out, bin->left, depth + 4);
        printExpr(out, bin->right, depth + 4);
    }
    else if (auto* un = dynamic_cast<UnaryExpr*>(e)) {
        out << indent << "|--- " << (un->op == '-' ? "UMINUS" : "UPLUS") << "\n";
        printExpr(out, un->operand, depth + 4);
    }
}

static void printStmt(std::ofstream& out, Stmt* s, int depth) {
    std::string indent(depth, ' ');
    if (auto* assign = dynamic_cast<AssignStmt*>(s)) {
        out << indent << "|--- =\n";
        out << indent << "|   '--- " << assign->id << "\n";
        printExpr(out, assign->expr, depth + 6);
    }
    else if (auto* input = dynamic_cast<InputStmt*>(s)) {
        out << indent << "|--- INPUT\n" << indent << "|   '--- " << input->id << "\n";
    }
    else if (auto* print = dynamic_cast<PrintStmt*>(s)) {
        out << indent << "|--- PRINT\n";
        for (auto* e : print->exprs) printExpr(out, e, depth + 6);
    }
    else if (auto* whileSt = dynamic_cast<WhileStmt*>(s)) {
        out << indent << "|--- while\n";
        out << indent << "|   |--- <cond>\n";
        printExpr(out, whileSt->cond->left, depth + 10);
        out << indent << "|   |\n";
        out << indent << "|   |--- Body_Cycle\n";
        for (auto* bodySt : whileSt->body) printStmt(out, bodySt, depth + 6);
        out << indent << "|   '--- end while\n";
    }
    else if (auto* gotoStmt = dynamic_cast<GotoStmt*>(s)) {
        out << indent << "|--- GOTO\n" << indent << "|   '--- " << gotoStmt->label << "\n";
    }
    else if (auto* ifStmt = dynamic_cast<IfStmt*>(s)) {
        out << indent << "|--- IF\n";
        out << indent << "|   |--- <cond>\n";
        printExpr(out, ifStmt->cond->left, depth + 14);
        out << indent << "|   |\n";
        out << indent << "|   |--- THEN\n";
        printStmt(out, ifStmt->thenStmt, depth + 10);
    }
    else if (dynamic_cast<EndStmt*>(s)) {
        out << indent << "|--- END\n";
    }
}

void Parser::printTree(const std::string& filename, const std::vector<Stmt*>& stmts) {
    std::ofstream out(filename);
    if (!out) return;
    out << "Синтаксических ошибок не обнаружено\n\n";
    out << "'--- Syntax Analyzer\n";
    for (size_t i = 0; i < stmts.size(); ++i) {
        printStmt(out, stmts[i], 0);
        if (i != stmts.size() - 1) out << "    |\n";
    }
}