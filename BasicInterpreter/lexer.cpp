#include "lexer.h"
#include <stdexcept>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <set>
#include <limits>

Lexer::Lexer(const std::string& src) : source(src) {}

void Lexer::skipComment() {
    if (pos >= source.size()) return;
    // Комментарий REM
    if (pos + 2 < source.size() && source.substr(pos, 3) == "REM") {
        if (pos + 3 >= source.size() || !isalnum(source[pos + 3])) {
            while (pos < source.size() && source[pos] != '\n') pos++;
            return;
        }
    }
    // Комментарий '
    if (source[pos] == '\'') {
        while (pos < source.size() && source[pos] != '\n') pos++;
        return;
    }
}

std::vector<Token> Lexer::tokenize() {
    tokens.clear();
    while (pos < source.size()) {
        skipSpaces();
        if (pos >= source.size()) break;

        // Пропускаем комментарии
        size_t savedPos = pos;
        skipComment();
        if (pos != savedPos) continue;

        if (source[pos] == '\n') {
            tokens.push_back({ TokenType::EOL, "\n", line });
            pos++; line++;
            continue;
        }

        if (isdigit(source[pos])) {
            Token tok = readNumber();
            try {
                long long val = std::stoll(tok.value);
                if (val > (std::numeric_limits<int>::max)() ||
                    val < (std::numeric_limits<int>::min)()) {
                    throw std::runtime_error(
                        "Lexer error: number '" + tok.value +
                        "' is out of range at line " + std::to_string(line) +
                        " (allowed: " + std::to_string((std::numeric_limits<int>::min)()) +
                        " to " + std::to_string((std::numeric_limits<int>::max)()) + ")"
                    );
                }
            }
            catch (std::out_of_range&) {
                throw std::runtime_error(
                    "Lexer error: number '" + tok.value +
                    "' is too large at line " + std::to_string(line)
                );
            }
            tokens.push_back(tok);
            continue;
        }

        if (isalpha(source[pos]) || source[pos] == '_') {
            savedPos = pos;
            std::string word = readIdentifier();
            // Проверка на метку (идентификатор с двоеточием)
            if (pos < source.size() && source[pos] == ':') {
                pos++;
                if (!isValidIdentifier(word)) {
                    throw std::runtime_error(
                        "Lexer error: invalid label name '" + word +
                        "' at line " + std::to_string(line)
                    );
                }
                tokens.push_back({ TokenType::LABEL, word, line });
                continue;
            }
            // Обычный идентификатор или ключевое слово
            if (!isValidIdentifier(word)) {
                throw std::runtime_error(
                    "Lexer error: invalid identifier '" + word +
                    "' at line " + std::to_string(line)
                );
            }
            TokenType t = keywordType(word);
            tokens.push_back({ t, word, line });
            continue;
        }

        switch (source[pos]) {
        case '+': tokens.push_back({ TokenType::PLUS, "+", line }); pos++; break;
        case '-': tokens.push_back({ TokenType::MINUS, "-", line }); pos++; break;
        case '*': tokens.push_back({ TokenType::STAR, "*", line }); pos++; break;
        case '/': tokens.push_back({ TokenType::SLASH, "/", line }); pos++; break;
        case '(': tokens.push_back({ TokenType::LPAREN, "(", line }); pos++; break;
        case ')': tokens.push_back({ TokenType::RPAREN, ")", line }); pos++; break;
        case ',': tokens.push_back({ TokenType::COMMA, ",", line }); pos++; break;
        case '=': tokens.push_back({ TokenType::EQ, "=", line }); pos++; break;
        case '<':
            if (pos + 1 < source.size() && source[pos + 1] == '=') {
                tokens.push_back({ TokenType::LE, "<=", line }); pos += 2;
            }
            else if (pos + 1 < source.size() && source[pos + 1] == '>') {
                tokens.push_back({ TokenType::NE, "<>", line }); pos += 2;
            }
            else {
                tokens.push_back({ TokenType::LT, "<", line }); pos++;
            }
            break;
        case '>':
            if (pos + 1 < source.size() && source[pos + 1] == '=') {
                tokens.push_back({ TokenType::GE, ">=", line }); pos += 2;
            }
            else {
                tokens.push_back({ TokenType::GT, ">", line }); pos++;
            }
            break;
        default:
            throw std::runtime_error(
                "Lexer error: invalid character '" +
                std::string(1, source[pos]) +
                "' (ASCII " + std::to_string(static_cast<int>(source[pos])) +
                ") at line " + std::to_string(line) +
                ", position " + std::to_string(pos)
            );
        }
    }
    tokens.push_back({ TokenType::END_OF_FILE, "", line });
    return tokens;
}

void Lexer::skipSpaces() {
    while (pos < source.size() && (source[pos] == ' ' || source[pos] == '\t'))
        pos++;
}

Token Lexer::readNumber() {
    size_t start = pos;
    while (pos < source.size() && isdigit(source[pos])) pos++;
    return { TokenType::NUMBER, source.substr(start, pos - start), line };
}

std::string Lexer::readIdentifier() {
    size_t start = pos;
    while (pos < source.size() && (isalnum(source[pos]) || source[pos] == '_')) pos++;
    return source.substr(start, pos - start);
}

bool Lexer::isValidIdentifier(const std::string& s) {
    if (s.empty()) return false;
    const size_t MAX_ID_LEN = 64;
    if (s.length() > MAX_ID_LEN) {
        throw std::runtime_error(
            "Lexer error: identifier '" + s.substr(0, 20) + "...' is too long " +
            "(" + std::to_string(s.length()) + " chars, max " +
            std::to_string(MAX_ID_LEN) + ") at line " + std::to_string(line)
        );
    }
    if (isdigit(s[0])) {
        throw std::runtime_error(
            "Lexer error: identifier '" + s + "' cannot start with a digit " +
            "at line " + std::to_string(line)
        );
    }
    for (size_t i = 0; i < s.length(); i++) {
        if (!isalnum(s[i]) && s[i] != '_') {
            throw std::runtime_error(
                "Lexer error: invalid character '" + std::string(1, s[i]) +
                "' in identifier '" + s + "' at line " + std::to_string(line)
            );
        }
    }
    return true;
}

TokenType Lexer::keywordType(const std::string& s) {
    if (s == "LET")   return TokenType::LET;
    if (s == "INPUT") return TokenType::INPUT;
    if (s == "PRINT") return TokenType::PRINT;
    if (s == "WHILE") return TokenType::WHILE;
    if (s == "WEND")  return TokenType::WEND;
    if (s == "END")   return TokenType::END;
    if (s == "REM")   return TokenType::REM;
    if (s == "GOTO")  return TokenType::GOTO;
    if (s == "IF")    return TokenType::IF;
    if (s == "THEN")  return TokenType::THEN;
    if (s == "RND")   return TokenType::RND;
    if (isKeyword(s))
        throw std::runtime_error(
            "Lexer error: '" + s + "' is a reserved keyword and cannot be used " +
            "as identifier at line " + std::to_string(line)
        );
    return TokenType::ID;
}

bool Lexer::isKeyword(const std::string& s) {
    static const std::string kw[] = {
        "LET","INPUT","PRINT","WHILE","WEND","END",
        "REM","GOTO","IF","THEN","RND"
    };
    for (auto& k : kw) if (k == s) return true;
    return false;
}

void Lexer::generateReport(const std::string& filename) const {
    std::ofstream out(filename);
    if (!out) return;

    std::vector<std::string> ids, consts, keywords, symbols;
    std::set<std::string> seenIds, seenConsts, seenKeys, seenSyms;
    std::vector<std::pair<int, std::pair<int, std::string>>> errors;

    int tokPos = 0;
    for (const auto& tok : tokens) {
        std::string val = tok.value;
        switch (tok.type) {
        case TokenType::ID:
            if (seenIds.insert(val).second) ids.push_back(val);
            break;
        case TokenType::NUMBER:
            if (seenConsts.insert(val).second) consts.push_back(val);
            break;
        case TokenType::LET: case TokenType::INPUT: case TokenType::PRINT:
        case TokenType::WHILE: case TokenType::WEND: case TokenType::END:
        case TokenType::REM: case TokenType::GOTO: case TokenType::IF:
        case TokenType::THEN: case TokenType::RND:
            if (seenKeys.insert(val).second) keywords.push_back(val);
            break;
        case TokenType::PLUS: case TokenType::MINUS: case TokenType::STAR:
        case TokenType::SLASH: case TokenType::EQ:
        case TokenType::LT: case TokenType::GT: case TokenType::LE:
        case TokenType::GE: case TokenType::NE:
        case TokenType::LPAREN: case TokenType::RPAREN: case TokenType::COMMA:
            if (seenSyms.insert(val).second) symbols.push_back(val);
            break;
        case TokenType::UNKNOWN:
            errors.push_back({ tok.line, {tokPos, val} });
            break;
        default: break;
        }
        tokPos++;
    }

    // Заголовок с рамкой
    out << "+" << std::string(58, '=') << "+\n";
    out << "|" << std::setw(40) << "LEXICAL ANALYSIS REPORT" << std::setw(19) << "|\n";
    out << "+" << std::string(58, '=') << "+\n\n";

    out << "  Table 1. Identifiers\n";
    out << "  " << std::string(50, '-') << "\n";
    out << "  " << std::setw(10) << "Number" << "  " << std::setw(30) << std::left << "Lexeme" << "\n";
    out << "  " << std::string(50, '-') << "\n";
    for (size_t i = 0; i < ids.size(); ++i)
        out << "  " << std::setw(10) << (i + 1) << "  " << std::setw(30) << std::left << ids[i] << "\n";

    out << "\n  Table 2. Constants\n";
    out << "  " << std::string(50, '-') << "\n";
    out << "  " << std::setw(10) << "Number" << "  " << std::setw(30) << std::left << "Lexeme" << "\n";
    out << "  " << std::string(50, '-') << "\n";
    for (size_t i = 0; i < consts.size(); ++i)
        out << "  " << std::setw(10) << (i + 1) << "  " << std::setw(30) << std::left << consts[i] << "\n";

    out << "\n  Table 3. Keywords\n";
    out << "  " << std::string(50, '-') << "\n";
    out << "  " << std::setw(10) << "Number" << "  " << std::setw(30) << std::left << "Lexeme" << "\n";
    out << "  " << std::string(50, '-') << "\n";
    for (size_t i = 0; i < keywords.size(); ++i)
        out << "  " << std::setw(10) << (i + 1) << "  " << std::setw(30) << std::left << keywords[i] << "\n";

    out << "\n  Table 4. Special Symbols\n";
    out << "  " << std::string(50, '-') << "\n";
    out << "  " << std::setw(10) << "Number" << "  " << std::setw(30) << std::left << "Lexeme" << "\n";
    out << "  " << std::string(50, '-') << "\n";
    for (size_t i = 0; i < symbols.size(); ++i)
        out << "  " << std::setw(10) << (i + 1) << "  " << std::setw(30) << std::left << symbols[i] << "\n";

    out << "\n  Table 5. Errors\n";
    out << "  " << std::string(50, '-') << "\n";
    out << "  " << std::setw(8) << "Line" << "  " << std::setw(8) << "Position" << "  " << "Lexeme\n";
    out << "  " << std::string(50, '-') << "\n";
    for (const auto& err : errors)
        out << "  " << std::setw(8) << err.first << "  "
        << std::setw(8) << err.second.first << "  "
        << err.second.second << "\n";

    if (errors.empty()) {
        out << "  (no errors found)\n";
    }

    out << "\n+" << std::string(58, '=') << "+\n";
    out << "|" << std::setw(58) << "END OF REPORT" << "|\n";
    out << "+" << std::string(58, '=') << "+\n";
}