#include "interpreter.h"
#include <iostream>
#include <stdexcept>
#include <limits>
#include <climits>
#include <chrono>
#include <cctype>

Interpreter::Interpreter()
    : rng(std::chrono::steady_clock::now().time_since_epoch().count()) {
}

void Interpreter::enableLogging(const std::string& logFilename) {
    logFile.open(logFilename);
    loggingEnabled = true;
    log("=== Interpreter log started ===");
}

void Interpreter::disableLogging() {
    if (loggingEnabled) {
        log("=== Interpreter log ended ===");
        logFile.close();
        loggingEnabled = false;
    }
}

void Interpreter::log(const std::string& message) {
    if (loggingEnabled && logFile.is_open()) {
        logFile << message << std::endl;
    }
}

void Interpreter::executeProgram(const std::vector<Stmt*>& stmts) {
    totalIterations = 0;
    varUsageCount.clear();
    for (auto s : stmts)
        execute(s);
    checkUnusedVariables();
}

void Interpreter::execute(Stmt* s) {
    if (auto assign = dynamic_cast<AssignStmt*>(s)) {
        tempValues.clear();
        std::vector<Tetrad> code;
        CodeGenerator gen;
        std::string res = gen.genExpr(assign->expr, code);
        runTetrads(code);
        auto it = tempValues.find(res);
        if (it == tempValues.end()) {
            throw std::runtime_error(
                "Runtime error: failed to evaluate expression for assignment to '" +
                assign->id + "'"
            );
        }
        variables[assign->id] = it->second;
        log("ASSIGN: " + assign->id + " = " + std::to_string(it->second));
    }
    else if (auto input = dynamic_cast<InputStmt*>(s)) {
        std::string inputStr;
        bool validInput = false;
        int attempts = 0;
        const int MAX_ATTEMPTS = 3;

        while (!validInput && attempts < MAX_ATTEMPTS) {
            std::cout << "Enter value for " << input->id << ": ";
            std::getline(std::cin, inputStr);

            if (inputStr.empty()) {
                std::cerr << "Error: empty input. Please enter an integer." << std::endl;
                attempts++;
                continue;
            }

            bool isNumber = true;
            size_t start = (inputStr[0] == '-') ? 1 : 0;
            if (start >= inputStr.length()) isNumber = false;
            for (size_t i = start; i < inputStr.length() && isNumber; i++) {
                if (!isdigit(inputStr[i])) isNumber = false;
            }

            if (!isNumber) {
                std::cerr << "Error: '" << inputStr << "' is not a valid integer. "
                    << "Please enter an integer." << std::endl;
                attempts++;
                continue;
            }

            try {
                long long val = std::stoll(inputStr);
                if (val > (std::numeric_limits<int>::max)() ||
                    val < (std::numeric_limits<int>::min)()) {
                    std::cerr << "Error: value " << val << " is out of range. "
                        << "Please enter a value between "
                        << (std::numeric_limits<int>::min)() << " and "
                        << (std::numeric_limits<int>::max)() << "." << std::endl;
                    attempts++;
                    continue;
                }
                variables[input->id] = static_cast<int>(val);
                validInput = true;
            }
            catch (std::out_of_range&) {
                std::cerr << "Error: number too large." << std::endl;
                attempts++;
            }
        }
        if (!validInput) {
            throw std::runtime_error(
                "Runtime error: failed to read valid input for '" +
                input->id + "' after " + std::to_string(MAX_ATTEMPTS) + " attempts"
            );
        }
        log("INPUT: " + input->id + " = " + std::to_string(variables[input->id]));
    }
    else if (auto print = dynamic_cast<PrintStmt*>(s)) {
        log("PRINT: output to console");
        for (size_t i = 0; i < print->exprs.size(); i++) {
            tempValues.clear();
            std::vector<Tetrad> code;
            CodeGenerator gen;
            std::string res = gen.genExpr(print->exprs[i], code);
            runTetrads(code);
            auto it = tempValues.find(res);
            if (it == tempValues.end()) {
                throw std::runtime_error("Runtime error: failed to evaluate expression in PRINT");
            }
            std::cout << it->second;
            if (i < print->exprs.size() - 1) std::cout << " ";
        }
        std::cout << std::endl;
    }
    else if (auto whil = dynamic_cast<WhileStmt*>(s)) {
        log("WHILE: entering loop");
        CodeGenerator gen;
        while (true) {
            totalIterations++;
            if (totalIterations > MAX_ITERATIONS) {
                throw std::runtime_error(
                    "Runtime error: program exceeded maximum number of iterations (" +
                    std::to_string(MAX_ITERATIONS) + "). Possible infinite loop detected."
                );
            }
            tempValues.clear();
            std::vector<Tetrad> condCode;
            std::string condRes = gen.genCond(whil->cond, condCode);
            runTetrads(condCode);
            auto it = tempValues.find(condRes);
            if (it == tempValues.end()) {
                throw std::runtime_error("Runtime error: failed to evaluate loop condition");
            }
            if (it->second == 0) break;
            for (auto bodyStmt : whil->body)
                execute(bodyStmt);
        }
        log("WHILE: exiting loop");
    }
    else if (auto ifStmt = dynamic_cast<IfStmt*>(s)) {
        log("IF: evaluating condition");
        tempValues.clear();
        std::vector<Tetrad> condCode;
        CodeGenerator gen;
        std::string condRes = gen.genCond(ifStmt->cond, condCode);
        runTetrads(condCode);
        auto it = tempValues.find(condRes);
        if (it != tempValues.end() && it->second != 0) {
            log("IF: condition true, executing THEN branch");
            execute(ifStmt->thenStmt);
        }
        else {
            log("IF: condition false, skipping THEN branch");
        }
    }
    else if (auto gotoStmt = dynamic_cast<GotoStmt*>(s)) {
        log("GOTO: jumping to label '" + gotoStmt->label + "' (not fully supported)");
        throw std::runtime_error(
            "Runtime error: GOTO to label '" + gotoStmt->label +
            "' - labels are not yet fully supported in interpreter"
        );
    }
    else if (dynamic_cast<EndStmt*>(s)) {
        log("END: program termination");
    }
}

int Interpreter::safeAdd(int a, int b) {
    if ((b > 0 && a > (std::numeric_limits<int>::max)() - b) ||
        (b < 0 && a < (std::numeric_limits<int>::min)() - b)) {
        throw std::runtime_error(
            "Runtime error: integer overflow in addition (" +
            std::to_string(a) + " + " + std::to_string(b) + ")"
        );
    }
    return a + b;
}

int Interpreter::safeSub(int a, int b) {
    if ((b < 0 && a >(std::numeric_limits<int>::max)() + b) ||
        (b > 0 && a < (std::numeric_limits<int>::min)() + b)) {
        throw std::runtime_error(
            "Runtime error: integer overflow in subtraction (" +
            std::to_string(a) + " - " + std::to_string(b) + ")"
        );
    }
    return a - b;
}

int Interpreter::safeMul(int a, int b) {
    if (a > 0 && b > 0 && a > (std::numeric_limits<int>::max)() / b) {
        throw std::runtime_error(
            "Runtime error: integer overflow in multiplication (" +
            std::to_string(a) + " * " + std::to_string(b) + ")"
        );
    }
    if (a > 0 && b < 0 && b < (std::numeric_limits<int>::min)() / a) {
        throw std::runtime_error(
            "Runtime error: integer overflow in multiplication (" +
            std::to_string(a) + " * " + std::to_string(b) + ")"
        );
    }
    if (a < 0 && b > 0 && a < (std::numeric_limits<int>::min)() / b) {
        throw std::runtime_error(
            "Runtime error: integer overflow in multiplication (" +
            std::to_string(a) + " * " + std::to_string(b) + ")"
        );
    }
    if (a == -1 && b == (std::numeric_limits<int>::min)()) {
        throw std::runtime_error(
            "Runtime error: integer overflow in multiplication (" +
            std::to_string(a) + " * " + std::to_string(b) + ")"
        );
    }
    return a * b;
}

int Interpreter::safeDiv(int a, int b) {
    if (b == 0) {
        throw std::runtime_error("Runtime error: division by zero");
    }
    if (a == (std::numeric_limits<int>::min)() && b == -1) {
        throw std::runtime_error(
            "Runtime error: integer overflow in division (" +
            std::to_string(a) + " / " + std::to_string(b) + ")"
        );
    }
    return a / b;
}

void Interpreter::runTetrads(const std::vector<Tetrad>& code) {
    for (const auto& t : code) {
        if (t.op == "LOADI") {
            tempValues[t.result] = std::stoi(t.arg1);
        }
        else if (t.op == "LOAD") {
            tempValues[t.result] = getVariable(t.arg1);
            varUsageCount[t.arg1]++;
        }
        else if (t.op == "RND") {
            std::uniform_int_distribution<int> dist(0, (std::numeric_limits<int>::max)());
            tempValues[t.result] = dist(rng);
        }
        else if (t.op == "ADD") {
            tempValues[t.result] = safeAdd(tempValues[t.arg1], tempValues[t.arg2]);
        }
        else if (t.op == "SUB") {
            tempValues[t.result] = safeSub(tempValues[t.arg1], tempValues[t.arg2]);
        }
        else if (t.op == "MUL") {
            tempValues[t.result] = safeMul(tempValues[t.arg1], tempValues[t.arg2]);
        }
        else if (t.op == "DIV") {
            tempValues[t.result] = safeDiv(tempValues[t.arg1], tempValues[t.arg2]);
        }
        else if (t.op == "NEG") {
            if (tempValues[t.arg1] == (std::numeric_limits<int>::min)()) {
                throw std::runtime_error(
                    "Runtime error: integer overflow in negation of " +
                    std::to_string(tempValues[t.arg1])
                );
            }
            tempValues[t.result] = -tempValues[t.arg1];
        }
        else if (t.op == "NEQ0") {
            tempValues[t.result] = (tempValues[t.arg1] != 0) ? 1 : 0;
        }
        else if (t.op == "LT") {
            tempValues[t.result] = (tempValues[t.arg1] < tempValues[t.arg2]) ? 1 : 0;
        }
        else if (t.op == "GT") {
            tempValues[t.result] = (tempValues[t.arg1] > tempValues[t.arg2]) ? 1 : 0;
        }
        else if (t.op == "LE") {
            tempValues[t.result] = (tempValues[t.arg1] <= tempValues[t.arg2]) ? 1 : 0;
        }
        else if (t.op == "GE") {
            tempValues[t.result] = (tempValues[t.arg1] >= tempValues[t.arg2]) ? 1 : 0;
        }
        else if (t.op == "EQ") {
            tempValues[t.result] = (tempValues[t.arg1] == tempValues[t.arg2]) ? 1 : 0;
        }
        else if (t.op == "NE") {
            tempValues[t.result] = (tempValues[t.arg1] != tempValues[t.arg2]) ? 1 : 0;
        }
        else {
            throw std::runtime_error("Unknown tetrad operation: " + t.op);
        }
    }
}

int Interpreter::getVariable(const std::string& name) {
    auto it = variables.find(name);
    if (it == variables.end())
        throw std::runtime_error(
            "Runtime error: variable '" + name + "' is not defined. " +
            "All variables must be initialized with LET or INPUT before use."
        );
    return it->second;
}

void Interpreter::checkUnusedVariables() {
    std::vector<std::string> unused;
    for (const auto& var : variables) {
        auto it = varUsageCount.find(var.first);
        if (it == varUsageCount.end() || it->second == 0) {
            // Переменная была присвоена, но ни разу не использовалась
            if (var.first[0] != '_') {  // не предупреждаем о системных переменных
                unused.push_back(var.first);
            }
        }
    }
    if (!unused.empty()) {
        log("WARNING: Assigned but never used variables:");
        for (const auto& name : unused) {
            log("  - " + name);
        }
    }
}