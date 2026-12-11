#include "PostgresContactStorage.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <stdexcept>

namespace {
std::runtime_error sqlError(const QSqlError& error) {
    return std::runtime_error(error.text().toStdString());
}

class Transaction {
public:
    explicit Transaction(QSqlDatabase& database) : database(database) {
        if (!database.transaction()) throw sqlError(database.lastError());
    }
    ~Transaction() {
        if (active) database.rollback();
    }
    void commit() {
        if (!database.commit()) throw sqlError(database.lastError());
        active = false;
    }

private:
    QSqlDatabase& database;
    bool active = true;
};

QSqlQuery execute(const QSqlDatabase& db, const QString& sql, const QVariantList& values = {}) {
    QSqlQuery query(db);
    if (values.isEmpty()) {
        if (!query.exec(sql)) throw sqlError(query.lastError());
    } else {
        if (!query.prepare(sql)) throw sqlError(query.lastError());
        for (const auto& value : values) query.addBindValue(value);
        if (!query.exec()) throw sqlError(query.lastError());
    }
    return query;
}

QVariantList contactValues(const Contact& contact) {
    return {QString::fromStdString(contact.name), QString::fromStdString(contact.surname),
            QString::fromStdString(contact.patronymic), QString::fromStdString(contact.address),
            QString::fromStdString(contact.birthday), QString::fromStdString(contact.email)};
}

void insertPhones(const QSqlDatabase& db, int id, const std::vector<PhoneNumber>& phones) {
    int position = 0;
    for (const auto& phone : phones) {
        execute(db, "INSERT INTO phonebook_phones (contact_id, position, phone_type, number) "
                    "VALUES (?, ?, ?, ?)",
                {id, position++, static_cast<int>(phone.type), QString::fromStdString(phone.number)});
    }
}
}

PostgresContactStorage::PostgresContactStorage(QSqlDatabase db) : database(db) {
    Transaction transaction(database);
    execute(database, "CREATE TABLE IF NOT EXISTS phonebook_contacts ("
                      "id SERIAL PRIMARY KEY, name TEXT NOT NULL, surname TEXT NOT NULL, "
                      "patronymic TEXT, address TEXT, birthday DATE, email TEXT NOT NULL)");
    execute(database, "CREATE TABLE IF NOT EXISTS phonebook_phones ("
                      "contact_id INTEGER NOT NULL REFERENCES phonebook_contacts(id) ON DELETE CASCADE, "
                      "position INTEGER NOT NULL, phone_type INTEGER NOT NULL CHECK (phone_type BETWEEN 1 AND 3), "
                      "number TEXT NOT NULL, PRIMARY KEY (contact_id, position))");
    transaction.commit();
}

std::vector<Contact> PostgresContactStorage::list() const {
    auto query = execute(database,
        "SELECT c.id, c.name, c.surname, c.patronymic, c.address, to_char(c.birthday, 'YYYY-MM-DD'), "
        "c.email, p.phone_type, p.number FROM phonebook_contacts c "
        "LEFT JOIN phonebook_phones p ON p.contact_id = c.id ORDER BY c.id, p.position");
    std::vector<Contact> contacts;
    while (query.next()) {
        int id = query.value(0).toInt();
        if (contacts.empty() || contacts.back().id != id) {
            contacts.emplace_back();
            auto& contact = contacts.back();
            contact.id = id;
            for (std::size_t i = 0; i < textFields.size(); ++i)
                contact.*textFields[i].member = query.value(static_cast<int>(i + 1)).toString().toStdString();
        }
        if (query.value(7).isNull()) throw std::runtime_error("В базе найден контакт без телефонов.");
        contacts.back().phones.push_back({query.value(8).toString().toStdString(),
                                          static_cast<PhoneType>(query.value(7).toInt())});
    }
    if (query.lastError().isValid()) throw sqlError(query.lastError());
    return contacts;
}

int PostgresContactStorage::add(Contact contact) {
    Transaction transaction(database);
    auto query = execute(database,
        "INSERT INTO phonebook_contacts (name, surname, patronymic, address, birthday, email) "
        "VALUES (?, ?, ?, ?, CAST(NULLIF(?, '') AS DATE), ?) RETURNING id", contactValues(contact));
    if (!query.next()) throw std::runtime_error("Не удалось получить ID нового контакта.");
    int id = query.value(0).toInt();
    query.finish();
    insertPhones(database, id, contact.phones);
    transaction.commit();
    return id;
}

void PostgresContactStorage::update(const Contact& contact) {
    Transaction transaction(database);
    auto values = contactValues(contact);
    values.append(contact.id);
    auto query = execute(database,
        "UPDATE phonebook_contacts SET name = ?, surname = ?, patronymic = ?, address = ?, "
        "birthday = CAST(NULLIF(?, '') AS DATE), email = ? WHERE id = ?", values);
    if (query.numRowsAffected() == 0) throw std::runtime_error("Контакт не найден.");
    execute(database, "DELETE FROM phonebook_phones WHERE contact_id = ?", {contact.id});
    insertPhones(database, contact.id, contact.phones);
    transaction.commit();
}

void PostgresContactStorage::remove(int id) {
    auto query = execute(database, "DELETE FROM phonebook_contacts WHERE id = ?", {id});
    if (query.numRowsAffected() == 0) throw std::runtime_error("Контакт не найден.");
}
