#include "MainWindow.h"
#include "ContactDialog.h"

#include <algorithm>

#include <QAction>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QPushButton>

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
    toolbar->addAction(tr("Добавить"), this, [this] { editContact(0); });
    auto* edit = toolbar->addAction(tr("Изменить"), this, [this] { editContact(selectedId()); });
    auto* remove = toolbar->addAction(tr("Удалить"), this, &MainWindow::removeContact);
    edit->setEnabled(false);
    remove->setEnabled(false);
    connect(table, &QTableWidget::itemSelectionChanged, this, [this, edit, remove] {
        bool selected = selectedId() != 0;
        edit->setEnabled(selected);
        remove->setEnabled(selected);
    });
    connect(table, &QTableWidget::cellDoubleClicked, this, [this] { editContact(selectedId()); });
    toolbar->addSeparator();
    toolbar->addAction(tr("Поиск"), this, &MainWindow::searchContacts);
    resetSearch = toolbar->addAction(tr("Сбросить поиск"), this, [this] {
        filters = {};
        reloadContacts();
    });
    auto* header = table->horizontalHeader();
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(true);
    header->setSortIndicator(0, Qt::AscendingOrder);
    connect(header, &QHeaderView::sortIndicatorChanged, this, [this] { reloadContacts(); });
    toolbar->addAction(tr("Обновить"), this, &MainWindow::reloadContacts);
    reloadContacts();
}

void MainWindow::reloadContacts() {
    bool filtering = !filters.phone.empty();
    for (auto field : textFields)
        filtering = filtering || !(filters.text.*field.member).empty();
    resetSearch->setEnabled(filtering);
    try {
        auto* header = table->horizontalHeader();
        auto contacts = book.list(filters, header->sortIndicatorSection());
        if (header->sortIndicatorOrder() == Qt::DescendingOrder)
            std::reverse(contacts.begin(), contacts.end());
        table->clearSelection();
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

int MainWindow::selectedId() const {
    auto rows = table->selectionModel()->selectedRows(0);
    return rows.isEmpty() ? 0 : rows.first().data().toInt();
}

void MainWindow::editContact(int id) {
    try {
        ContactDialog dialog(book, id ? book.get(id) : Contact{}, this);
        if (dialog.exec() == QDialog::Accepted) reloadContacts();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, tr("Ошибка чтения"), QString::fromUtf8(error.what()));
    }
}

void MainWindow::removeContact() {
    int id = selectedId();
    if (!id) return;
    try {
        auto contact = book.get(id);
        auto question = tr("Удалить контакт %1 %2 (ID %3)?")
            .arg(QString::fromStdString(contact.name), QString::fromStdString(contact.surname)).arg(id);
        if (QMessageBox::question(this, tr("Удаление контакта"), question,
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
        book.remove(id);
        reloadContacts();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, tr("Ошибка удаления"), QString::fromUtf8(error.what()));
    }
}

void MainWindow::searchContacts() {
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Поиск контактов"));
    auto* form = new QFormLayout(&dialog);
    std::array<QLineEdit*, textFields.size()> inputs{};
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        auto field = textFields[i];
        inputs[i] = new QLineEdit(QString::fromStdString(filters.text.*field.member), &dialog);
        form->addRow(QString::fromUtf8(field.label), inputs[i]);
    }
    auto* phone = new QLineEdit(QString::fromStdString(filters.phone), &dialog);
    form->addRow(tr("Телефон"), phone);
    auto* buttons = new QDialogButtonBox(&dialog);
    buttons->addButton(tr("Найти"), QDialogButtonBox::AcceptRole);
    buttons->addButton(tr("Отмена"), QDialogButtonBox::RejectRole);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    for (std::size_t i = 0; i < inputs.size(); ++i)
        filters.text.*textFields[i].member = inputs[i]->text().trimmed().toStdString();
    filters.phone = phone->text().trimmed().toStdString();
    reloadContacts();
}
