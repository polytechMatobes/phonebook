#pragma once
#include <stdexcept>
#include <vector>

#include "phonebook/contact.h"

namespace phonebook {

class StorageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class IContactStorage {
public:
    virtual ~IContactStorage() = default;

    virtual std::vector<Contact> loadAll() = 0;
    virtual ContactId add(const Contact& contact) = 0;
    virtual void update(const Contact& contact) = 0;
    virtual void remove(ContactId id) = 0;
};

}
