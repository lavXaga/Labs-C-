#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

enum class OperationType {
    Income,
    Payment,
    Transfer,
    Fee
};

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

struct Transaction {
    std::string id;
    Date date;
    OperationType type;
    std::int64_t amountCents = 0;
    std::optional<std::string> description;
};

// Ошибка одной строки — импорт продолжается
class LineError : public std::runtime_error {
public:
    explicit LineError(const std::string &message)
        : std::runtime_error{message} {}
};

// Ошибка файла — ловится в main
class FileError : public std::runtime_error {
public:
    explicit FileError(const std::string &message)
        : std::runtime_error{message} {}
};

OperationType parseOperationType(const std::string &text);
Date parseDate(const std::string &text);
std::int64_t parseAmount(const std::string &text);
Transaction parseTransaction(const std::string &line);
std::vector<std::string> parseCommandLine(int argc, char **argv);
void validateTransaction(const Transaction &tx);

struct ImportError {
    std::size_t lineNumber = 0;
    std::string reason;
};

struct ImportResult {
    std::string fileName;
    std::vector<Transaction> accepted;
    std::vector<ImportError> errors;
    std::size_t totalLines = 0;
    std::int64_t incomeCents = 0;
    std::int64_t expenseCents = 0;
    std::int64_t balanceCents = 0;
};

ImportResult importStatement(const std::string &path);

struct Balance {
    std::int64_t incomeCents = 0;
    std::int64_t expenseCents = 0;
    std::int64_t balanceCents = 0;
};

Balance calculateBalance(const std::vector<Transaction> &transactions);
void printImportReport(const ImportResult &result);