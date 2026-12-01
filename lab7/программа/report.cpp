#include "bank_import.hpp"

#include <iostream>
#include <sstream>
#include <iomanip>

static std::string formatCents(std::int64_t cents) {
    bool negative = cents < 0;
    if (negative) cents = -cents;

    std::ostringstream os;
    if (negative) os << '-';
    os << (cents / 100) << '.' << std::setw(2) << std::setfill('0')
       << (cents % 100);
    return os.str();
}

void printImportReport(const ImportResult &result) {
    std::cout << "Файл: " << result.fileName << '\n';
    std::cout << "  Строк: " << result.totalLines
              << ", принято: " << result.accepted.size()
              << ", ошибок: " << result.errors.size() << '\n';

    if (!result.errors.empty()) {
        std::cout << "  Ошибки:\n";
        for (std::size_t i = 0; i < result.errors.size(); ++i) {
            std::cout << "    строка " << result.errors[i].lineNumber
                      << ": " << result.errors[i].reason << '\n';
        }
    }

    std::cout << "  Баланс:  " << formatCents(result.balanceCents) << '\n';
    std::cout << "  Доходы:  " << formatCents(result.incomeCents) << '\n';
    std::cout << "  Расходы: " << formatCents(result.expenseCents) << '\n';
}