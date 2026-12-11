#include "PhoneBook.h"
#include "ContactValidator.h"
#include <algorithm>
#include <stdexcept>

int PhoneBook::add(Contact contact) {
    ContactValidator::validate(contact);
    return storage.add(contact);
}

void PhoneBook::update(Contact contact) {
    ContactValidator::validate(contact);
    storage.update(contact);
}

void PhoneBook::remove(int id) { storage.remove(id); }

Contact PhoneBook::get(int id) const {
    for (const auto& c : storage.list()) {
        if (c.id == id) return c;
    }
    throw std::runtime_error("Контакт не найден.");
}

std::vector<Contact> PhoneBook::list(const Search& search, unsigned sortField) const {
    if (sortField > textFields.size() + 1) throw std::invalid_argument("Неизвестное поле сортировки.");
    auto result = storage.list();
    auto rejected = [&](const Contact& c) {
        for (auto field : textFields) {
            if ((c.*field.member).find(search.text.*field.member) == std::string::npos) return true;
        }
        return !search.phone.empty() && std::none_of(c.phones.begin(), c.phones.end(),
            [&](const PhoneNumber& p) { return p.number.find(search.phone) != std::string::npos; });
    };
    result.erase(std::remove_if(result.begin(), result.end(), rejected), result.end());
    std::stable_sort(result.begin(), result.end(), [&](const Contact& a, const Contact& b) {
        if (sortField == 0) return a.id < b.id;
        if (sortField > textFields.size()) return a.phones.front().number < b.phones.front().number;
        auto member = textFields[sortField - 1].member;
        return a.*member < b.*member;
    });
    return result;
}
