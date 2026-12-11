#include "ContactValidator.h"

#include <stdexcept>
#include <ctime>
#include <codecvt>
#include <locale>
#include <regex>

namespace {
std::string trim(const std::string& value) {
    auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

bool validName(const std::string& name) {
    static const std::wregex pattern(L"[A-Za-zА-Яа-яЁё][A-Za-zА-Яа-яЁё0-9 -]*");
    try {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8;
        return std::regex_match(utf8.from_bytes(name), pattern) && name.back() != '-';
    } catch (const std::range_error&) {
        return false;
    }
}

bool validDate(const std::string& date) {
    static const std::regex pattern("[0-9]{4}-[0-9]{2}-[0-9]{2}");
    if (!std::regex_match(date, pattern)) return false;
    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    int days[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year == 0 || month < 1 || month > 12 || day < 1 || day > days[month-1]) return false;
    auto now = std::time(nullptr);
    auto today = std::localtime(&now);
    if (!today) throw std::runtime_error("Не удалось определить текущую дату.");
    int current = (today->tm_year + 1900) * 10000 + (today->tm_mon + 1) * 100 + today->tm_mday;
    return year * 10000 + month * 100 + day < current;
}
}

void ContactValidator::validate(Contact& c) {
    for (auto field : textFields) c.*field.member = trim(c.*field.member);
    for (auto field : {textFields[0], textFields[1], textFields[2]}) {
        const auto& value = c.*field.member;
        if (field.member == &Contact::patronymic && value.empty()) continue;
        if (!validName(value)) throw std::invalid_argument(std::string(field.label) + ": проверьте написание.");
    }
    static const std::regex address(R"([^\r\n]*)");
    if (!std::regex_match(c.address, address)) throw std::invalid_argument("Адрес должен занимать одну строку.");
    if (!c.birthday.empty() && !validDate(c.birthday))
        throw std::invalid_argument("Дата рождения: введите существующую дату в прошлом (ГГГГ-ММ-ДД).");

    static const std::regex aroundAt("[ \t]*@[ \t]*");
    static const std::regex email(R"([A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*)");
    c.email = std::regex_replace(c.email, aroundAt, "@");
    if (!std::regex_match(c.email, email)) throw std::invalid_argument("Некорректный email.");

    static const std::regex number(R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");
    if (c.phones.empty()) throw std::invalid_argument("Нужен хотя бы один телефон.");
    for (auto& phone : c.phones) {
        phone.number = trim(phone.number);
        if (phone.type < PhoneType::Work || phone.type > PhoneType::Service ||
            !std::regex_match(phone.number, number))
            throw std::invalid_argument("Некорректный телефон: " + phone.number);
    }
}
