#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <sys/stat.h>

bool fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

void runSource(const std::string& source) {
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    lexer.generateReport("lexer_output.txt");

    Parser parser(tokens);
    auto statements = parser.parseProgram();
    parser.printTree("parser_output.txt", statements);

    CodeGenerator::clearTetrads();
    Interpreter interpreter;
    interpreter.enableLogging("interpreter_log.txt");

    try {
        interpreter.executeProgram(statements);
    }
    catch (...) {
        interpreter.disableLogging();
        for (auto s : statements) delete s;
        throw;
    }

    interpreter.disableLogging();
    CodeGenerator::printTetrads("semantic_output.txt");
    for (auto s : statements) delete s;
}

int main(int argc, char* argv[]) {
    system("chcp 1251 > nul");

    try {
        std::string filePath = (argc == 2) ? argv[1] : "test.txt";

        if (!fileExists(filePath)) {
            std::cerr << "Error: File '" << filePath << "' does not exist.\n";
            std::cerr << "Please create the file and write a BASIC program in it.\n";
            std::cout << "\nPress Enter to exit...";
            std::cin.get();
            return 1;
        }

        std::ifstream file(filePath);
        if (!file) {
            std::cerr << "Error: Cannot open file '" << filePath << "'\n";
            std::cerr << "Reason: access denied or file is locked.\n";
            std::cout << "\nPress Enter to exit...";
            std::cin.get();
            return 1;
        }

        file.seekg(0, std::ios::end);
        size_t fileSize = file.tellg();
        file.seekg(0, std::ios::beg);

        const size_t MAX_FILE_SIZE = 1024 * 1024;
        if (fileSize > MAX_FILE_SIZE) {
            std::cerr << "Error: File '" << filePath << "' is too large ("
                << fileSize << " bytes). Maximum size is "
                << MAX_FILE_SIZE << " bytes.\n";
            std::cout << "Press Enter to exit...";
            std::cin.get();
            return 1;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();
        file.close();

        if (source.empty()) {
            std::cerr << "Error: File '" << filePath << "' is empty.\n";
            std::cerr << "Please write a BASIC program in the file and try again.\n";
            std::cout << "\nPress Enter to exit...";
            std::cin.get();
            return 1;
        }

        bool hasEnd = (source.find("END") != std::string::npos);
        if (!hasEnd) {
            std::cerr << "Warning: Program does not contain an END statement.\n";
            std::cerr << "The program will run but may behave unexpectedly.\n\n";
        }

        runSource(source);
    }
    catch (const std::exception& e) {
        std::cerr << "\n" << std::string(60, '=') << "\n";
        std::cerr << "Error: " << e.what() << std::endl;
        std::cerr << std::string(60, '=') << "\n";
        std::cout << "Press Enter to exit...";
        std::cin.get();
        return 1;
    }

    std::cout << "Press Enter to exit...";
    std::cin.get();
    return 0;
}