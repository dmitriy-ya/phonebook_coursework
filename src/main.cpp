#include "console/ConsoleUI.h"
#include "storage/FileContactStorage.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Использование: phonebook [файл контактов]\n";
        return 1;
    }
    FileContactStorage storage(argc == 2 ? argv[1] : "contacts.txt");
    PhoneBook book(storage);
    ConsoleUI menu(book);
    menu.run();
}
