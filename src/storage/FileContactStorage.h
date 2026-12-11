#pragma once

#include "IContactStorage.h"
#include <filesystem>

class FileContactStorage final : public IContactStorage {
public:
    explicit FileContactStorage(const std::filesystem::path& file) : file(file) {}

    std::vector<Contact> list() const override;
    int add(Contact contact) override;
    void update(const Contact& contact) override;
    void remove(int id) override;

private:
    struct Contents {
        int lastId = 0;
        std::vector<Contact> contacts;
    };

    Contents read() const;
    void save(const Contents& contents) const;
    std::filesystem::path file;
};
