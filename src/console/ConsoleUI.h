#pragma once

#include "core/PhoneBook.h"

class ConsoleUI {
public:
    explicit ConsoleUI(PhoneBook& book) : book(book) {}
    void run();

private:
    void edit(Contact contact);
    void showList(bool search) const;
    PhoneBook& book;
};
