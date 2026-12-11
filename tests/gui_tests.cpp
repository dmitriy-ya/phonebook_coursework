#include "gui/MainWindow.h"
#include "storage/FileContactStorage.h"

#include <QTimer>
#include <QDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QAction>
#include <QApplication>

namespace {
void require(bool ok, const char* message) {
    if (!ok) qFatal("%s", message);
}

void action(QWidget& window, const QString& text) {
    for (auto* item : window.findChildren<QAction*>()) {
        if (item->text() == text && item->isEnabled()) {
            item->trigger();
            return;
        }
    }
    qFatal("Action unavailable: %s", qPrintable(text));
}

void click(QWidget& dialog, const QString& text) {
    for (auto* button : dialog.findChildren<QPushButton*>()) {
        if (button->text() == text) {
            button->click();
            return;
        }
    }
    qFatal("Button missing: %s", qPrintable(text));
}

QDialog& modal() {
    auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
    require(dialog, "Expected a modal dialog");
    return *dialog;
}

void field(QDialog& dialog, int row, const QString& value) {
    auto* form = dialog.findChild<QFormLayout*>();
    auto* item = form ? form->itemAt(row, QFormLayout::FieldRole) : nullptr;
    auto* input = item ? qobject_cast<QLineEdit*>(item->widget()) : nullptr;
    require(input, "Expected a text field");
    input->setText(value);
}
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QTemporaryDir directory;
    require(directory.isValid(), "Temporary directory unavailable");
    FileContactStorage storage(directory.filePath("contacts.txt").toStdString());
    PhoneBook book(storage);
    Contact other;
    other.name = "Яна";
    other.surname = "Лебедева";
    other.email = "ya@domain";
    other.phones.push_back({"88129876543", PhoneType::Home});
    int otherId = book.add(other);

    MainWindow window(book);
    window.show();
    auto* table = window.findChild<QTableWidget*>();
    require(table && table->rowCount() == 1, "Existing contact missing");

    QTimer::singleShot(0, [] {
        auto& dialog = modal();
        field(dialog, 0, "Анна");
        field(dialog, 1, "Лебедева");
        field(dialog, 5, "anna @ domain");
        auto* phones = dialog.findChild<QTableWidget*>();
        phones->item(0, 1)->setText("123");
        QTimer::singleShot(0, [] {
            auto* error = qobject_cast<QMessageBox*>(&modal());
            require(error && error->text().contains("телефон"), "Expected phone validation error");
            error->accept();
        });
        click(dialog, "Сохранить");
        phones->item(0, 1)->setText("88121234567");
        click(dialog, "Добавить номер");
        phones->item(1, 1)->setText("+7(812)123-45-67");
        click(dialog, "Сохранить");
    });
    action(window, "Добавить");
    require(table->rowCount() == 2, "New contact missing");
    table->horizontalHeader()->setSortIndicator(1, Qt::AscendingOrder);
    require(table->item(0, 1)->text() == "Анна", "Incorrect sort order");

    QTimer::singleShot(0, [] {
        auto& dialog = modal();
        field(dialog, 1, "Лебедева");
        field(dialog, 6, "45-67");
        click(dialog, "Найти");
    });
    action(window, "Поиск");
    require(table->rowCount() == 1 && table->item(0, 1)->text() == "Анна", "Search failed");
    table->selectRow(0);
    int id = table->item(0, 0)->text().toInt();
    QTimer::singleShot(0, [] {
        auto& dialog = modal();
        field(dialog, 3, "Омск");
        click(dialog, "Сохранить");
    });
    action(window, "Изменить");
    FileContactStorage reopened(directory.filePath("contacts.txt").toStdString());
    require(PhoneBook(reopened).get(id).address == "Омск", "Edited address was not persisted");
    action(window, "Сбросить поиск");
    require(table->rowCount() == 2, "Reset search failed");
    table->selectRow(0);
    QTimer::singleShot(0, [] {
        auto* confirmation = qobject_cast<QMessageBox*>(&modal());
        require(confirmation, "Missing delete confirmation");
        confirmation->button(QMessageBox::Yes)->click();
    });
    action(window, "Удалить");
    require(table->rowCount() == 1 && book.list().front().id == otherId, "Wrong contact deleted");
}
