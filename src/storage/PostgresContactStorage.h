#pragma once

#include "IContactStorage.h"
#include <QSqlDatabase>

class PostgresContactStorage final : public IContactStorage {
public:
    explicit PostgresContactStorage(QSqlDatabase database);

    std::vector<Contact> list() const override;
    int add(Contact contact) override;
    void update(const Contact& contact) override;
    void remove(int id) override;

private:
    QSqlDatabase database;
};
