#pragma once

#include "core/Contact.h"

class IContactStorage {
public:
    virtual ~IContactStorage() = default;
    virtual std::vector<Contact> list() const = 0;
    virtual int add(Contact contact) = 0;
    virtual void update(const Contact& contact) = 0;
    virtual void remove(int id) = 0;
};
