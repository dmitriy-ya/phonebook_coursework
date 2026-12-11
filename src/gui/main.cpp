#include "MainWindow.h"
#include "core/PhoneBook.h"
#include "storage/FileContactStorage.h"

#include "storage/PostgresContactStorage.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>
#include <QSqlError>
#include <filesystem>
#include <memory>
#include <stdexcept>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription(QObject::tr("Телефонный справочник"));
    parser.addHelpOption();
    parser.addOption({"storage", QObject::tr("Хранилище: file или postgres"), "type", "file"});
    parser.addPositionalArgument("file", QObject::tr("Путь к файлу контактов"), "[file]");
    parser.process(app);
    const auto files = parser.positionalArguments();
    const auto mode = parser.value("storage");
    if (files.size() > 1 || (mode != "file" && mode != "postgres") ||
        (mode == "postgres" && !files.isEmpty())) parser.showHelp(1);

    try {
        std::unique_ptr<IContactStorage> storage;
        if (mode == "postgres") {
            if (!QSqlDatabase::isDriverAvailable("QPSQL"))
                throw std::runtime_error("Не найден драйвер Qt для PostgreSQL (QPSQL).");
            auto db = QSqlDatabase::addDatabase("QPSQL");
            db.setDatabaseName(qEnvironmentVariable("PGDATABASE", "phonebook"));
            if (!db.open()) throw std::runtime_error(db.lastError().text().toStdString());
            storage = std::make_unique<PostgresContactStorage>(db);
        } else {
            const auto file = files.value(0, QStringLiteral("contacts.txt"));
            storage = std::make_unique<FileContactStorage>(std::filesystem::u8path(file.toStdString()));
        }
        PhoneBook book(*storage);
        MainWindow window(book);
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QObject::tr("Ошибка открытия справочника"),
                              QString::fromUtf8(error.what()));
        return 1;
    }
}
