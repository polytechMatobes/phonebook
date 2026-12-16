#include "phonebook/validator.h"

#include <regex>

#include "text_utils.h"

namespace phonebook {

std::string Validator::trim(const std::string& text) {
    const char* spaces = " \t\r\n\f\v";
    const auto begin = text.find_first_not_of(spaces);
    if (begin == std::string::npos) return "";
    const auto end = text.find_last_not_of(spaces);
    return text.substr(begin, end - begin + 1);
}

std::string Validator::normalizeEmail(const std::string& email) {
    static const std::regex aroundAt(R"(\s*@\s*)");
    return std::regex_replace(trim(email), aroundAt, "@");
}

std::string Validator::normalizePhone(const std::string& phone) {
    const std::string value = trim(phone);
    if (!isValidPhone(value)) return value;

    std::string digits;
    for (char c : value) {
        if (c >= '0' && c <= '9') digits += c;
    }
    return "+7" + digits.substr(1);
}

Contact Validator::normalize(const Contact& contact) {
    Contact result = contact;
    result.setFirstName(trim(contact.firstName()));
    result.setLastName(trim(contact.lastName()));
    result.setMiddleName(trim(contact.middleName()));
    result.setAddress(trim(contact.address()));
    result.setEmail(normalizeEmail(contact.email()));

    std::vector<PhoneNumber> phones = contact.phones();
    for (PhoneNumber& phone : phones) phone.number = normalizePhone(phone.number);
    result.setPhones(phones);
    return result;
}

bool Validator::isValidName(const std::string& name) {
    static const std::wregex pattern(
        L"^[A-Za-zА-Яа-яЁё]([A-Za-zА-Яа-яЁё0-9 -]*[A-Za-zА-Яа-яЁё0-9])?$");
    std::wstring wide;
    return text::decode(name, wide) && std::regex_match(wide, pattern);
}

bool Validator::isValidEmail(const std::string& email) {
    static const std::regex pattern(R"(^[A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*$)");
    return std::regex_match(email, pattern);
}

bool Validator::isValidPhone(const std::string& phone) {
    static const std::regex pattern(
        R"(^(\+7|8)([0-9]{10}|\([0-9]{3}\)[0-9]{7}|\([0-9]{3}\)[0-9]{3}-[0-9]{2}-[0-9]{2})$)");
    return std::regex_match(phone, pattern);
}

bool Validator::isValidBirthDate(const Date& date) {
    return date < Date::today();
}

std::vector<ValidationError> Validator::validate(const Contact& contact) {
    std::vector<ValidationError> errors;
    if (!isValidName(contact.firstName()))
        errors.push_back({Field::FirstName, "Некорректное имя"});
    if (!isValidName(contact.lastName()))
        errors.push_back({Field::LastName, "Некорректная фамилия"});
    if (!contact.middleName().empty() && !isValidName(contact.middleName()))
        errors.push_back({Field::MiddleName, "Некорректное отчество"});
    if (!isValidEmail(contact.email()))
        errors.push_back({Field::Email, "Некорректный email"});
    if (contact.birthDate() && !isValidBirthDate(*contact.birthDate()))
        errors.push_back({Field::BirthDate, "Дата рождения должна быть раньше сегодняшней"});
    if (contact.phones().empty())
        errors.push_back({Field::Phone, "Нужен хотя бы один телефон"});
    for (const PhoneNumber& phone : contact.phones()) {
        if (!isValidPhone(phone.number))
            errors.push_back({Field::Phone, "Некорректный телефон: " + phone.number});
    }
    return errors;
}

}
