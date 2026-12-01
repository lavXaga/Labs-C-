#include "bank_import.hpp"

#include <cassert>
#include <fstream>

void validateTransaction(const Transaction &tx) {
    if (tx.type == OperationType::Income && tx.amountCents <= 0)
        throw LineError{"Сумма INCOME должна быть больше 0"};
    if (tx.type == OperationType::Payment && tx.amountCents >= 0)
        throw LineError{"Сумма PAYMENT должна быть меньше 0"};
    if (tx.type == OperationType::Transfer && tx.amountCents == 0)
        throw LineError{"Сумма TRANSFER не должна быть равна 0"};
    if (tx.type == OperationType::Fee && tx.amountCents >= 0)
        throw LineError{"Сумма FEE должна быть меньше 0"};
}

ImportResult importStatement(const std::string &path) {
    std::ifstream input{path};
    if (!input)
        throw FileError{"Не удалось открыть файл: " + path};

    ImportResult result;
    result.fileName = path;

    std::vector<std::string> seenIds;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        result.totalLines += 1;

        try {
            Transaction tx = parseTransaction(line);
            validateTransaction(tx);

            // Проверка уникальности id среди уже принятых операций
            for (std::size_t i = 0; i < seenIds.size(); ++i) {
                if (seenIds[i] == tx.id)
                    throw LineError{"Повторный id: '" + tx.id + "'"};
            }

            // Считаем новые итоги; при переполнении — ошибка,
            // старые итоги не меняются
            std::int64_t newIncome  = result.incomeCents;
            std::int64_t newExpense = result.expenseCents;

            if (tx.amountCents > 0) {
                newIncome += tx.amountCents;
                if (newIncome < result.incomeCents)  // переполнение
                    throw LineError{"Переполнение итоговой суммы доходов"};
            } else if (tx.amountCents < 0) {
                newExpense += -tx.amountCents;
                if (newExpense < result.expenseCents)  // переполнение
                    throw LineError{"Переполнение итоговой суммы расходов"};
            }

            // Всё хорошо — фиксируем
            result.incomeCents  = newIncome;
            result.expenseCents = newExpense;
            result.balanceCents = newIncome - newExpense;
            seenIds.push_back(tx.id);
            result.accepted.push_back(tx);
        } catch (const LineError &error) {
            result.errors.push_back(ImportError{lineNumber, error.what()});
        }
    }

    if (input.bad())
        throw FileError{"Не удалось прочитать файл: " + path};

    // Внутреннее предположение: каждая строка либо принята, либо в ошибках
    assert(result.accepted.size() + result.errors.size() == result.totalLines);

    return result;
}

Balance calculateBalance(const std::vector<Transaction> &transactions) {
    Balance b;
    for (std::size_t i = 0; i < transactions.size(); ++i) {
        if (transactions[i].amountCents > 0)
            b.incomeCents += transactions[i].amountCents;
        else if (transactions[i].amountCents < 0)
            b.expenseCents += -transactions[i].amountCents;
    }
    b.balanceCents = b.incomeCents - b.expenseCents;
    return b;
}