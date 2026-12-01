#include "bank_import.hpp"

#include <string>
#include <vector>

static bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int daysInMonth(int year, int month) {
    if (month == 2) return isLeapYear(year) ? 29 : 28;
    if (month == 4 || month == 6 || month == 9 || month == 11) return 30;
    return 31;
}

// Обрезает пробелы с обеих сторон строки
static std::string trim(const std::string &s) {
    std::size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        --end;
    }
    return s.substr(start, end - start);
}

OperationType parseOperationType(const std::string &text) {
    std::string t = trim(text);
    if (t == "INCOME")   return OperationType::Income;
    if (t == "PAYMENT")  return OperationType::Payment;
    if (t == "TRANSFER") return OperationType::Transfer;
    if (t == "FEE")      return OperationType::Fee;
    throw LineError{"Неизвестный тип операции: '" + t + "'"};
}

Date parseDate(const std::string &text) {
    std::string t = trim(text);
    if (t.size() != 10 || t[4] != '-' || t[7] != '-')
        throw LineError{"Неверный формат даты: '" + t + "'"};

    for (std::size_t i = 0; i < t.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (t[i] < '0' || t[i] > '9')
            throw LineError{"Неверный формат даты: '" + t + "'"};
    }

    Date d;
    d.year  = (t[0] - '0') * 1000 + (t[1] - '0') * 100 +
              (t[2] - '0') * 10   + (t[3] - '0');
    d.month = (t[5] - '0') * 10 + (t[6] - '0');
    d.day   = (t[8] - '0') * 10 + (t[9] - '0');

    if (d.year < 1 || d.year > 9999)
        throw LineError{"Год вне диапазона: '" + t + "'"};
    if (d.month < 1 || d.month > 12)
        throw LineError{"Месяц вне диапазона: '" + t + "'"};
    if (d.day < 1 || d.day > daysInMonth(d.year, d.month))
        throw LineError{"День вне диапазона: '" + t + "'"};

    return d;
}

std::int64_t parseAmount(const std::string &text) {
    std::string t = trim(text);
    if (t.empty())
        throw LineError{"Пустая сумма"};

    std::size_t pos = 0;
    bool negative = false;
    if (t[0] == '-') {
        negative = true;
        pos = 1;
    }

    // Должна быть ровно одна точка
    std::size_t dots = 0;
    std::size_t dot = 0;
    for (std::size_t i = pos; i < t.size(); ++i) {
        if (t[i] == '.') { ++dots; dot = i; }
    }
    if (dots != 1)
        throw LineError{"В сумме должна быть одна точка: '" + t + "'"};
    if (dot == pos)
        throw LineError{"Пустая целая часть суммы: '" + t + "'"};
    if (t.size() - dot - 1 != 2)
        throw LineError{"В сумме должно быть ровно 2 знака после точки: '" + t + "'"};

    // Только цифры, кроме точки
    for (std::size_t i = pos; i < t.size(); ++i) {
        if (i == dot) continue;
        if (t[i] < '0' || t[i] > '9')
            throw LineError{"Недопустимый символ в сумме: '" + t + "'"};
    }

    // Целая часть
    std::int64_t intPart = 0;
    for (std::size_t i = pos; i < dot; ++i) {
        intPart = intPart * 10 + (t[i] - '0');
        if (intPart < 0)  // переполнение int64
            throw LineError{"Сумма вне диапазона: '" + t + "'"};
    }

    int frac = (t[dot + 1] - '0') * 10 + (t[dot + 2] - '0');

    std::int64_t cents = intPart * 100 + frac;
    if (cents < 0)  // переполнение при умножении на 100
        throw LineError{"Сумма вне диапазона: '" + t + "'"};

    return negative ? -cents : cents;
}

Transaction parseTransaction(const std::string &line) {
    if (line.empty() || line.find_first_not_of(" \t\r\n") == std::string::npos)
        throw LineError{"Пустая строка"};

    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        std::size_t pos = line.find(';', start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }

    if (fields.size() != 5)
        throw LineError{"Ожидалось 5 полей, получено " +
                        std::to_string(fields.size())};
    if (trim(fields[0]).empty())
        throw LineError{"Пустой id"};

    Transaction tx;
    tx.id = trim(fields[0]); // Обрезаем пробелы у id
    tx.date = parseDate(fields[1]);
    tx.type = parseOperationType(fields[2]);
    tx.amountCents = parseAmount(fields[3]);

    // Для описания не используем trim, чтобы пробелы внутри сохранялись,
    // но проверяем, пустое ли оно
    if (trim(fields[4]).empty())
        tx.description = std::nullopt;
    else
        tx.description = fields[4];

    return tx;
}

std::vector<std::string> parseCommandLine(int argc, char **argv) {
    std::vector<std::string> files;
    for (int i = 1; i < argc; ++i)
        files.push_back(argv[i]);
    return files;
}