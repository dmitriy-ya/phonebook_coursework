#pragma once

#include <QMainWindow>

class PhoneBook;
class QTableWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(PhoneBook& book);

private:
    void reloadContacts();

    PhoneBook& book;
    QTableWidget* table;
};
