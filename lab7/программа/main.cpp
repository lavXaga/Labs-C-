#include "bank_import.hpp"
#include <windows.h>
#include <exception>
#include <iostream>

int main(int argc, char **argv) {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    std::vector<std::string> files = parseCommandLine(argc, argv);
    if (files.empty()) {
        std::cerr << "Использование: bank_import <файл1.txt> [файл2.txt ...]\n"
                  << "Пример: bank_import valid_statement.txt "
                     "mixed_statement.txt edge_cases_statement.txt\n";
        return 1;
    }

    for (std::size_t i = 0; i < files.size(); ++i) {
        try {
            ImportResult result = importStatement(files[i]);
            printImportReport(result);
        } catch (const std::exception &error) {
            std::cerr << "Файл: " << files[i] << '\n';
            std::cerr << "  Ошибка: " << error.what() << '\n';
        }
    }

    return 0;
}