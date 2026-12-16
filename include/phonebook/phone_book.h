#pragma once
#include <memory>
#include <string>
#include <vector>

#include "phonebook/contact_storage.h"
#include "phonebook/validator.h"

namespace phonebook {

enum class SortField { FirstName, LastName, MiddleName, Address, BirthDate, Email };

struct SearchQuery {
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string address;
    std::string email;
    std::string phone;
};

class PhoneBook {
public:
    explicit PhoneBook(std::unique_ptr<IContactStorage> storage);

    void load();
    const std::vector<Contact>& contacts() const { return contacts_; }

    std::vector<ValidationError> add(const Contact& contact);
    std::vector<ValidationError> update(const Contact& contact);
    bool remove(ContactId id);

    std::vector<Contact> find(const SearchQuery& query) const;
    std::vector<Contact> sorted(SortField field, bool ascending = true) const;

private:
    std::unique_ptr<IContactStorage> storage_;
    std::vector<Contact> contacts_;
};

}
