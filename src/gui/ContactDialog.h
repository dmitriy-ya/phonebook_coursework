#pragma once

#include "core/Contact.h"
#include <QDialog>

class PhoneBook;
class QLineEdit;
class QTableWidget;

class ContactDialog : public QDialog {
public:
    ContactDialog(PhoneBook& book, const Contact& contact, QWidget* parent);

private:
    void addPhone(const PhoneNumber& phone);
    void save();

    PhoneBook& book;
    int id;
    std::array<QLineEdit*, textFields.size()> fields{};
    QTableWidget* phones;
};
