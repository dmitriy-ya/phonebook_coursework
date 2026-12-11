#include "ContactDialog.h"
#include "core/PhoneBook.h"

#include <QTableWidget>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

ContactDialog::ContactDialog(PhoneBook& book, const Contact& contact, QWidget* parent)
    : QDialog(parent), book(book), id(contact.id), phones(new QTableWidget(0, 2, this)) {
    setWindowTitle(id ? tr("Изменить контакт") : tr("Новый контакт"));
    resize(460, 450);
    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    layout->addLayout(form);
    for (std::size_t i = 0; i < fields.size(); ++i) {
        auto field = textFields[i];
        fields[i] = new QLineEdit(QString::fromStdString(contact.*field.member), this);
        if (field.member == &Contact::birthday)
            fields[i]->setPlaceholderText(tr("ГГГГ-ММ-ДД"));
        form->addRow(QString::fromUtf8(field.label), fields[i]);
    }

    layout->addWidget(new QLabel(tr("Телефоны"), this));
    phones->setHorizontalHeaderLabels({tr("Тип"), tr("Номер")});
    phones->horizontalHeader()->setStretchLastSection(true);
    phones->setSelectionBehavior(QAbstractItemView::SelectRows);
    phones->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(phones);
    for (const auto& phone : contact.phones) addPhone(phone);
    if (contact.phones.empty()) addPhone({});

    auto* actions = new QHBoxLayout;
    layout->addLayout(actions);
    auto* add = new QPushButton(tr("Добавить номер"), this);
    auto* remove = new QPushButton(tr("Удалить номер"), this);
    actions->addWidget(add);
    actions->addWidget(remove);
    connect(add, &QPushButton::clicked, this, [this] { addPhone({}); });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (phones->currentRow() >= 0) phones->removeRow(phones->currentRow());
    });

    auto* buttons = new QDialogButtonBox(this);
    buttons->addButton(tr("Сохранить"), QDialogButtonBox::AcceptRole);
    buttons->addButton(tr("Отмена"), QDialogButtonBox::RejectRole);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ContactDialog::addPhone(const PhoneNumber& phone) {
    int row = phones->rowCount();
    phones->insertRow(row);
    auto* type = new QComboBox(phones);
    for (const char* label : phoneTypes) type->addItem(QString::fromUtf8(label));
    type->setCurrentIndex(static_cast<int>(phone.type) - 1);
    phones->setCellWidget(row, 0, type);
    phones->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(phone.number)));
    phones->setCurrentCell(row, 1);
}

void ContactDialog::save() {
    Contact contact;
    contact.id = id;
    for (std::size_t i = 0; i < fields.size(); ++i)
        contact.*textFields[i].member = fields[i]->text().toStdString();
    for (int row = 0; row < phones->rowCount(); ++row) {
        auto* type = static_cast<QComboBox*>(phones->cellWidget(row, 0));
        contact.phones.push_back({phones->item(row, 1)->text().toStdString(),
                                  static_cast<PhoneType>(type->currentIndex() + 1)});
    }
    try {
        if (id) book.update(contact);
        else book.add(contact);
        accept();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, tr("Не удалось сохранить контакт"), QString::fromUtf8(error.what()));
    }
}
