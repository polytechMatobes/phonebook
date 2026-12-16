#pragma once
#include <string>
#include <vector>

#include "phonebook/contact.h"

namespace phonebook {

enum class Field { FirstName, LastName, MiddleName, Email, BirthDate, Phone };

struct ValidationError {
    Field field;
    std::string message;
};

class Validator {
public:
    static std::string trim(const std::string& text);
    static std::string normalizeEmail(const std::string& email);
    static std::string normalizePhone(const std::string& phone);
    static Contact normalize(const Contact& contact);

    static bool isValidName(const std::string& name);
    static bool isValidEmail(const std::string& email);
    static bool isValidPhone(const std::string& phone);
    static bool isValidBirthDate(const Date& date);

    static std::vector<ValidationError> validate(const Contact& contact);
};

}
