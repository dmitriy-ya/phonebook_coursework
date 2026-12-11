#include "core/ContactValidator.h"
#include "core/PhoneBook.h"
#include "storage/FileContactStorage.h"

#include <random>
#include <stdexcept>
#include <ctime>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>

namespace fs = std::filesystem;

namespace {
void check(bool passed, const std::string& message) {
    if (!passed) throw std::runtime_error(message);
}

template<class Error, class Action>
void expectError(Action action, const std::string& message) {
    try {
        action();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error(message);
}

struct TempDirectory {
    fs::path path = fs::temp_directory_path() /
                    ("phonebook-test-" + std::to_string(std::random_device{}()));
    TempDirectory() { check(fs::create_directory(path), "Temporary directory already exists"); }
    ~TempDirectory() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

Contact example() {
    Contact c;
    c.name = "Анна-Мария";
    c.surname = "Ёлкина";
    c.email = "anna42@example.ru";
    c.phones = {{"88121234567", PhoneType::Home}};
    return c;
}

void validation() {
    Contact c = example();
    c.name = " Анна-Мария ";
    c.email = " anna42  @ example.ru ";
    c.birthday = "2000-02-29";
    c.phones.clear();
    for (auto number : {"+78121234567", "88121234567", "+7(812)1234567", "8(812)1234567",
                        "+7(812)123-45-67", "8(812)123-45-67"})
        c.phones.push_back({number, PhoneType::Work});
    ContactValidator::validate(c);
    check(c.name == example().name && c.email == example().email, "Whitespace not normalized");

    auto reject = [](Contact invalid) {
        expectError<std::invalid_argument>([&] { ContactValidator::validate(invalid); },
                                           "Validator accepted invalid contact");
    };
    for (auto name : {"", "1Анна", "-Анна", "Анна- ", "Анна!"}) {
        auto invalid = c;
        invalid.name = name;
        reject(invalid);
    }
    for (auto email : {"", "user@@mail", "@mail", "a@b..ru", "и@mail", "a b@mail"}) {
        auto invalid = c;
        invalid.email = email;
        reject(invalid);
    }
    for (auto date : {"1900-02-29", "2020-04-31", "2020-00-01", "2020-13-01",
                      "2020-01-00", "0000-01-01", "01.01.2000", "9999-12-31"}) {
        auto invalid = c;
        invalid.birthday = date;
        reject(invalid);
    }
    auto now = std::time(nullptr);
    char today[11];
    check(std::strftime(today, sizeof today, "%Y-%m-%d", std::localtime(&now)), "Date unavailable");
    auto invalid = c;
    invalid.birthday = today;
    reject(invalid);
    invalid = c;
    invalid.surname.clear();
    reject(invalid);
    invalid = c;
    invalid.patronymic = "1";
    reject(invalid);
    invalid = c;
    invalid.address = "two\nlines";
    reject(invalid);
    invalid = c;
    invalid.phones.back().number = "8(812)123-4567";
    reject(invalid);
    invalid.phones.clear();
    reject(invalid);
}

void contacts(const fs::path& file) {
    FileContactStorage storage(file);
    PhoneBook book(storage);
    auto first = example();
    first.address = R"(дом "А" \ 2)";
    first.phones.push_back({"8(812)777-77-77", PhoneType::Service});
    int id = book.add(first);
    auto second = example();
    second.name = "Адам";
    second.surname = "Другой";
    int other = book.add(second);
    FileContactStorage reopened(file);
    PhoneBook reader(reopened);
    auto saved = reader.get(id);
    check(saved.address == first.address && saved.phones.size() == 2 &&
          saved.phones.back().type == PhoneType::Service, "File round trip failed");
    check(reader.list({}, 1).front().id == other, "Incorrect name order");
    Search filters;
    filters.text.surname = "лкин";
    filters.phone = "77-77";
    auto matches = reader.list(filters);
    check(matches.size() == 1 && matches.front().id == id, "Combined search failed");
    filters.text.surname = second.surname;
    check(reader.list(filters).empty(), "Search ignored one field");
    saved.name = "Борис";
    saved.patronymic = "Ильич";
    saved.birthday = "1999-12-31";
    saved.phones.erase(saved.phones.begin());
    reader.update(saved);
    auto edited = book.get(id);
    check(edited.name == saved.name && edited.patronymic == saved.patronymic &&
          edited.birthday == saved.birthday && edited.phones.size() == 1, "Edit lost");
    saved.email.clear();
    expectError<std::invalid_argument>([&] { reader.update(saved); }, "Invalid edit accepted");
    check(book.get(id).email == first.email, "Invalid edit changed file");
    book.remove(other);
    expectError<std::runtime_error>([&] { reader.get(other); }, "Deleted record exists");
    check(book.add(second) > other && reader.get(id).name == saved.name, "IDs not preserved");
}

std::string bytes(const fs::path& file) {
    std::ifstream input(file);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void storageErrors(const fs::path& file) {
    FileContactStorage storage(file);
    PhoneBook book(storage);
    check(book.list().empty(), "New file not empty");
    book.add(example());
    std::string original = bytes(file);
    fs::create_directory(file.string() + ".lock");
    expectError<std::runtime_error>([&] { book.remove(1); }, "Write while locked");
    check(bytes(file) == original, "Locked file changed");
    fs::remove(file.string() + ".lock");
    for (std::string damaged : {std::string("invalid header\n"), original + "2 \"unfinished",
                                original + original.substr(original.find('\n') + 1)}) {
        std::ofstream(file) << damaged;
        expectError<std::runtime_error>([&] { book.list(); }, "Read damaged file");
        expectError<std::runtime_error>([&] { book.add(example()); }, "Overwrote damaged file");
        check(bytes(file) == damaged && !fs::exists(file.string() + ".lock"), "Failed write left changes");
    }
}
}

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Expected suite name");
        std::string suite = argv[1];
        TempDirectory directory;
        auto file = directory.path / "contacts.txt";
        if (suite == "validation") validation();
        else if (suite == "contacts") contacts(file);
        else if (suite == "storage") storageErrors(file);
        else throw std::runtime_error("Unknown suite");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
