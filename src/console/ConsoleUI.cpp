#include "ConsoleUI.h"

#include <iostream>
#include <stdexcept>
#include <limits>
#include <sstream>

namespace {
struct EndOfInput {};

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) throw EndOfInput{};
    return line;
}

int choice(const std::string& prompt, int low, int high) {
    for (;;) {
        std::istringstream input(readLine(prompt));
        int value;
        char extra;
        if ((input >> value) && !(input >> extra) && low <= value && value <= high) return value;
        std::cout << "Введите целое число от " << low << " до " << high << ".\n";
    }
}

int readId() {
    return choice("ID контакта: ", 1, std::numeric_limits<int>::max());
}

void show(const Contact& contact) {
    std::cout << "\nID " << contact.id << '\n';
    for (auto field : textFields)
        std::cout << field.label << ": " << contact.*field.member << '\n';
    for (const auto& phone : contact.phones)
        std::cout << phoneTypes.at(static_cast<int>(phone.type) - 1) << ": " << phone.number << '\n';
}

std::vector<PhoneNumber> readPhones() {
    std::vector<PhoneNumber> phones;
    for (;;) {
        auto number = readLine("Телефон (Enter — закончить список): ");
        if (number.empty()) return phones;
        auto type = choice("Тип (1 — рабочий, 2 — домашний, 3 — служебный): ", 1, 3);
        phones.push_back({number, static_cast<PhoneType>(type)});
    }
}

void showFields() {
    for (std::size_t i = 0; i < textFields.size(); ++i)
        std::cout << i + 1 << " — " << textFields[i].label << '\n';
    std::cout << "7 — Телефоны\n";
}

std::string readField(TextField field) {
    std::string prompt = field.label;
    if (field.member == &Contact::birthday) prompt += " (ГГГГ-ММ-ДД)";
    return readLine(prompt + ": ");
}
}

void ConsoleUI::edit(Contact contact) {
    bool save = contact.id == 0;
    if (save) {
        std::cout << "Обязательны имя, фамилия, email и хотя бы один телефон.\n";
        for (auto field : textFields) contact.*field.member = readField(field);
        contact.phones = readPhones();
    }
    for (;;) {
        if (save) {
            try {
                if (contact.id == 0) contact.id = book.add(contact);
                else book.update(contact);
                std::cout << "Контакт сохранён. ID " << contact.id << '\n';
                return;
            } catch (const std::invalid_argument& error) {
                std::cout << error.what() << " Выберите поле для исправления.\n";
            }
        }
        show(contact);
        showFields();
        int field = choice("Поле для изменения, 8 — сохранить, 0 — отменить: ", 0, 8);
        if (field == 0) return;
        save = field == 8;
        if (field == 7) contact.phones = readPhones();
        else if (!save) {
            auto selected = textFields[field - 1];
            contact.*selected.member = readField(selected);
        }
    }
}

void ConsoleUI::showList(bool search) const {
    Search filters;
    if (search) {
        std::cout << "Введите часть значения. Enter пропускает поле.\n";
        for (auto field : textFields)
            filters.text.*field.member = readLine(std::string(field.label) + ": ");
        filters.phone = readLine("Телефон: ");
    }
    std::cout << "Сортировка по возрастанию (для телефонов — по первому номеру)\n0 — ID\n";
    showFields();
    auto contacts = book.list(filters, choice("Поле сортировки: ", 0, 7));
    if (contacts.empty()) std::cout << "Контактов нет.\n";
    for (const auto& contact : contacts) show(contact);
}

void ConsoleUI::run() {
    try {
        for (;;) {
            std::cout << "\n1 — Все контакты\n2 — Добавить\n3 — Изменить\n"
                         "4 — Удалить\n5 — Поиск\n0 — Выход\n";
            try {
                switch (choice("Действие: ", 0, 5)) {
                case 0: return;
                case 1: showList(false); break;
                case 2: edit(Contact{}); break;
                case 3: edit(book.get(readId())); break;
                case 4: {
                    auto contact = book.get(readId());
                    show(contact);
                    if (choice("Удалить контакт? 1 — да, 0 — отменить: ", 0, 1)) {
                        book.remove(contact.id);
                        std::cout << "Контакт удалён.\n";
                    }
                    break;
                }
                case 5: showList(true); break;
                }
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        std::cout << '\n';
    }
}
