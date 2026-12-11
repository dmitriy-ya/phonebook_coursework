#pragma once

#include "core/PhoneBook.h"
#include <QMainWindow>

class QAction;
class QTableWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(PhoneBook& book);

private:
    void reloadContacts();

    void editContact(int id);
    void removeContact();
    void searchContacts();
    int selectedId() const;

    QAction* resetSearch;
    Search filters;
    PhoneBook& book;
    QTableWidget* table;
};
