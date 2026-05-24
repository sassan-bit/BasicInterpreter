#pragma once
#include "ast.h"
#include "codegen.h"
#include <map>
#include <string>
#include <fstream>
#include <random>

class Interpreter {
    std::map<std::string, int> variables;
    std::map<std::string, int> tempValues;
    std::map<std::string, int> varUsageCount;
    std::ofstream logFile;
    bool loggingEnabled = false;

    static const int MAX_ITERATIONS = 1000000;
    int totalIterations = 0;

    std::mt19937 rng;

public:
    Interpreter();
    void executeProgram(const std::vector<Stmt*>& stmts);
    void enableLogging(const std::string& logFilename);
    void disableLogging();
    void log(const std::string& message);

private:
    void execute(Stmt* s);
    void runTetrads(const std::vector<Tetrad>& code);
    int getVariable(const std::string& name);
    int safeAdd(int a, int b);
    int safeSub(int a, int b);
    int safeMul(int a, int b);
    int safeDiv(int a, int b);
    void checkUnusedVariables();
};