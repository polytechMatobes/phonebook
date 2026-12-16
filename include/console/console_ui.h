#pragma once
#include <iosfwd>

#include "phonebook/phone_book.h"

namespace console {

class ConsoleUI {
public:
    ConsoleUI(phonebook::PhoneBook& book, std::istream& in, std::ostream& out);
    void run();

private:
    void showContacts() const;
    void addContact();
    void editContact();
    void removeContact();
    void searchContacts();
    void sortContacts();

    phonebook::PhoneBook& book_;
    std::istream& in_;
    std::ostream& out_;
};

}
