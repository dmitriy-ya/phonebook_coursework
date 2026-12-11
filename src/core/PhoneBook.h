#pragma once

#include "storage/IContactStorage.h"

struct Search {
    Contact text;
    std::string phone;
};

class PhoneBook {
public:
    explicit PhoneBook(IContactStorage& storage) : storage(storage) {}
    int add(Contact contact);
    void update(Contact contact);
    void remove(int id);
    Contact get(int id) const;
    std::vector<Contact> list(const Search& search = {}, unsigned sortField = 0) const;
private:
    IContactStorage& storage;
};
