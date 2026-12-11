#pragma once

#include <string>
#include <array>
#include <vector>

enum class PhoneType { Work = 1, Home, Service };
inline constexpr std::array phoneTypes{"рабочий", "домашний", "служебный"};

struct PhoneNumber {
    std::string number;
    PhoneType type = PhoneType::Home;
};

struct Contact {
    int id = 0;
    std::string name, surname, patronymic, address, birthday, email;
    std::vector<PhoneNumber> phones;
};

struct TextField {
    const char* label;
    std::string Contact::*member;
};

inline constexpr std::array<TextField, 6> textFields{{
    {"Имя", &Contact::name}, {"Фамилия", &Contact::surname},
    {"Отчество", &Contact::patronymic}, {"Адрес", &Contact::address},
    {"Дата рождения", &Contact::birthday}, {"Email", &Contact::email}
}};
