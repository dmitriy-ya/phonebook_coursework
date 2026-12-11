#include "core/PhoneBook.h"
#include "storage/PostgresContactStorage.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

QSqlQuery sql(const QSqlDatabase& db, const QString& statement) {
    QSqlQuery query(db);
    if (!query.exec(statement)) throw std::runtime_error(query.lastError().text().toStdString());
    return query;
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const auto name = qEnvironmentVariable("PHONEBOOK_TEST_DB");
    if (name.isEmpty()) {
        std::cerr << "Set PHONEBOOK_TEST_DB to run the PostgreSQL integration test.\n";
        return 77;
    }
    try {
        auto db = QSqlDatabase::addDatabase("QPSQL");
        db.setDatabaseName(name);
        if (!db.open()) throw std::runtime_error(db.lastError().text().toStdString());

        // Limit all application tables and sequences to this test connection.
        sql(db, "CREATE TEMP TABLE test_session (id integer)");
        sql(db, "SET search_path TO pg_temp");
        PostgresContactStorage storage(db);
        PhoneBook book(storage);
        Contact c;
        c.name = "Анна";
        c.surname = "Ёлкина";
        c.email = "anna@example.ru";
        c.address = "дом 'А'";
        c.phones = {{"88121234567", PhoneType::Home}, {"+7(812)123-45-67", PhoneType::Work}};
        c.id = book.add(c);
        auto saved = book.get(c.id);
        require(saved.birthday.empty() && saved.address == c.address && saved.phones.size() == 2 &&
                saved.phones[1].number == c.phones[1].number && saved.phones[1].type == PhoneType::Work,
                "Insert or round trip failed");
        c.birthday = "2000-02-29";
        c.phones.erase(c.phones.begin());
        book.update(c);
        saved = book.get(c.id);
        require(saved.birthday == c.birthday && saved.phones.size() == 1, "Update failed");

        // Fail the phone insert after the contact row has already been updated.
        sql(db, "ALTER TABLE phonebook_phones ADD CHECK (number <> '88120000000')");
        c.address = "Другой адрес";
        c.phones.front().number = "88120000000";
        bool rejected = false;
        try { book.update(c); }
        catch (const std::runtime_error&) { rejected = true; }
        auto restored = book.get(c.id);
        require(rejected && restored.address == saved.address && restored.phones.size() == 1 &&
                restored.phones.front().number == saved.phones.front().number, "Rollback failed");
        book.remove(c.id);
        auto count = sql(db, "SELECT count(*) FROM phonebook_phones");
        require(book.list().empty() && count.next() && count.value(0).toInt() == 0, "Cascade delete failed");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
