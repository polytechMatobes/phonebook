#pragma once
#include <optional>
#include <string>
#include <vector>

#include "phonebook/date.h"
#include "phonebook/phone_number.h"

namespace phonebook {

using ContactId = long long;

class Contact {
public:
    ContactId id() const { return id_; }
    const std::string& firstName() const { return firstName_; }
    const std::string& lastName() const { return lastName_; }
    const std::string& middleName() const { return middleName_; }
    const std::string& address() const { return address_; }
    const std::string& email() const { return email_; }
    const std::optional<Date>& birthDate() const { return birthDate_; }
    const std::vector<PhoneNumber>& phones() const { return phones_; }

    void setId(ContactId id) { id_ = id; }
    void setFirstName(const std::string& value) { firstName_ = value; }
    void setLastName(const std::string& value) { lastName_ = value; }
    void setMiddleName(const std::string& value) { middleName_ = value; }
    void setAddress(const std::string& value) { address_ = value; }
    void setEmail(const std::string& value) { email_ = value; }
    void setBirthDate(const std::optional<Date>& value) { birthDate_ = value; }
    void setPhones(const std::vector<PhoneNumber>& value) { phones_ = value; }

private:
    ContactId id_ = 0;
    std::string firstName_;
    std::string lastName_;
    std::string middleName_;
    std::string address_;
    std::string email_;
    std::optional<Date> birthDate_;
    std::vector<PhoneNumber> phones_;
};

}
