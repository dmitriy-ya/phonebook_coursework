#include "MainWindow.h"
#include "core/PhoneBook.h"

#include <QStringList>
#include <QStatusBar>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidget>
#include <QToolBar>

MainWindow::MainWindow(PhoneBook& book)
    : book(book), table(new QTableWidget(this)) {
    setWindowTitle(tr("Телефонный справочник"));
    resize(1000, 500);
    setCentralWidget(table);

    QStringList headers{tr("ID")};
    for (const auto& field : textFields)
        headers << QString::fromUtf8(field.label);
    headers << tr("Телефоны");
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);

    auto* toolbar = addToolBar(tr("Справочник"));
    toolbar->addAction(tr("Обновить"), this, &MainWindow::reloadContacts);
    reloadContacts();
}

void MainWindow::reloadContacts() {
    try {
        const auto contacts = book.list();
        table->setRowCount(static_cast<int>(contacts.size()));
        for (int row = 0; row < table->rowCount(); ++row) {
            const auto& contact = contacts[row];
            auto* id = new QTableWidgetItem;
            id->setData(Qt::DisplayRole, contact.id);
            table->setItem(row, 0, id);
            int column = 1;
            for (const auto& field : textFields) {
                table->setItem(row, column++, new QTableWidgetItem(
                    QString::fromStdString(contact.*field.member)));
            }
            QStringList phones;
            for (const auto& phone : contact.phones) {
                const auto type = phoneTypes.at(static_cast<int>(phone.type) - 1);
                phones << QString::fromUtf8(type) + ": " + QString::fromStdString(phone.number);
            }
            table->setItem(row, column, new QTableWidgetItem(phones.join("\n")));
        }
        table->resizeColumnsToContents();
        table->resizeRowsToContents();
        statusBar()->showMessage(tr("Контактов: %1").arg(table->rowCount()));
    } catch (const std::exception& error) {
        statusBar()->showMessage(tr("Не удалось обновить список"));
        QMessageBox::warning(this, tr("Ошибка чтения"), QString::fromUtf8(error.what()));
    }
}
