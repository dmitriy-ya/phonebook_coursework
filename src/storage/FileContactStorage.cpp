#include "FileContactStorage.h"
#include "core/ContactValidator.h"

#include <algorithm>
#include <stdexcept>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <limits>

namespace fs = std::filesystem;

namespace {
class WriteLock {
public:
    explicit WriteLock(const fs::path& file) : directory(file.string() + ".lock") {
        if (!fs::create_directory(directory))
            throw std::runtime_error("Файл занят другой операцией записи.");
    }
    ~WriteLock() {
        std::error_code ignored;
        fs::remove(directory / "contacts.tmp", ignored);
        fs::remove(directory, ignored);
    }
private:
    fs::path directory;
};

auto findContact(std::vector<Contact>& contacts, int id) {
    auto found = std::find_if(contacts.begin(), contacts.end(),
                              [id](const Contact& contact) { return contact.id == id; });
    if (found == contacts.end()) throw std::runtime_error("Контакт не найден.");
    return found;
}

bool atEnd(std::istringstream& row) {
    row >> std::ws;
    return row.eof();
}
}

FileContactStorage::Contents FileContactStorage::read() const {
    Contents contents;
    if (!fs::exists(file)) return contents;
    std::ifstream input(file);
    if (!input) throw std::runtime_error("Не удалось открыть файл справочника.");
    std::string line, signature;
    std::getline(input, line);
    std::istringstream header(line);
    if (!(header >> signature >> contents.lastId) || signature != "PHONEBOOK-1" ||
        contents.lastId < 0 || !atEnd(header))
        throw std::runtime_error("Неверный заголовок файла справочника.");

    std::set<int> ids;
    int lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        const std::runtime_error damaged("Ошибка в строке " + std::to_string(lineNumber) + " файла справочника.");
        std::istringstream row(line);
        Contact contact;
        if (!(row >> contact.id) || contact.id < 1 || contact.id > contents.lastId ||
            !ids.insert(contact.id).second) throw damaged;
        for (auto field : textFields) {
            if (!(row >> std::quoted(contact.*field.member))) throw damaged;
        }
        int count;
        if (!(row >> count) || count < 1) throw damaged;
        for (int i = 0; i < count; ++i) {
            int type;
            std::string number;
            if (!(row >> type >> std::quoted(number))) throw damaged;
            contact.phones.push_back({number, static_cast<PhoneType>(type)});
        }
        if (!atEnd(row)) throw damaged;
        try {
            ContactValidator::validate(contact);
        } catch (const std::invalid_argument&) {
            throw damaged;
        }
        contents.contacts.push_back(std::move(contact));
    }
    if (!input.eof() || input.bad()) throw std::runtime_error("Ошибка чтения файла справочника.");
    return contents;
}

void FileContactStorage::save(const Contents& contents) const {
    fs::path temporary = fs::path(file.string() + ".lock") / "contacts.tmp";
    std::ofstream output(temporary);
    output << "PHONEBOOK-1 " << contents.lastId << '\n';
    for (const auto& contact : contents.contacts) {
        output << contact.id;
        for (auto field : textFields) output << ' ' << std::quoted(contact.*field.member);
        output << ' ' << contact.phones.size();
        for (const auto& phone : contact.phones)
            output << ' ' << static_cast<int>(phone.type) << ' ' << std::quoted(phone.number);
        output << '\n';
    }
    output.close();
    if (!output) throw std::runtime_error("Не удалось записать файл справочника.");
    fs::rename(temporary, file);
}

std::vector<Contact> FileContactStorage::list() const { return read().contacts; }

int FileContactStorage::add(Contact contact) {
    WriteLock lock(file);
    auto contents = read();
    if (contents.lastId == std::numeric_limits<int>::max())
        throw std::runtime_error("Закончились доступные ID.");
    contact.id = ++contents.lastId;
    contents.contacts.push_back(std::move(contact));
    save(contents);
    return contents.lastId;
}

void FileContactStorage::update(const Contact& contact) {
    WriteLock lock(file);
    auto contents = read();
    *findContact(contents.contacts, contact.id) = contact;
    save(contents);
}

void FileContactStorage::remove(int id) {
    WriteLock lock(file);
    auto contents = read();
    contents.contacts.erase(findContact(contents.contacts, id));
    save(contents);
}
