#include "MainWindow.h"
#include "core/PhoneBook.h"
#include "storage/FileContactStorage.h"

#include <QApplication>
#include <QCommandLineParser>
#include <filesystem>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription(QObject::tr("Просмотр телефонного справочника"));
    parser.addHelpOption();
    parser.addPositionalArgument("file", QObject::tr("Путь к файлу контактов"), "[file]");
    parser.process(app);
    const auto files = parser.positionalArguments();
    if (files.size() > 1) parser.showHelp(1);
    const auto file = files.value(0, QStringLiteral("contacts.txt"));
    FileContactStorage storage(std::filesystem::u8path(file.toStdString()));
    PhoneBook book(storage);
    MainWindow window(book);
    window.show();
    return app.exec();
}
