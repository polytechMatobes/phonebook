#include <cstdio>
#include <iostream>
#include <memory>

#include "phonebook/file_storage.h"
#include "phonebook/phone_book.h"

using namespace phonebook;

static int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << '\n'; ++failures; } } while (0)

int main() {
    CHECK(Validator::isValidName("Анна-Мария"));
    CHECK(Validator::isValidName("Ёж 2"));
    CHECK(!Validator::isValidName("-Анна"));
    CHECK(!Validator::isValidName("Анна-"));
    CHECK(!Validator::isValidName("1Анна"));
    CHECK(!Validator::isValidName("Анна!"));
    for (const char* phone : {"+78121234567", "88121234567", "+7(812)1234567",
                              "8(812)1234567", "+7(812)123-45-67", "8(812)123-45-67"}) {
        CHECK(Validator::normalizePhone(phone) == "+78121234567");
    }
    CHECK(!Validator::isValidPhone("+7(812)123-4567"));
    CHECK(Validator::normalizeEmail("  ivan @ mail.ru ") == "ivan@mail.ru");
    CHECK(!Validator::isValidEmail("ivan@@mail.ru"));
    CHECK(Date::parse("29.02.2024").has_value());
    CHECK(Date::parse("29.02.2000").has_value());
    CHECK(!Date::parse("29.02.1900").has_value());
    CHECK(!Date::parse("31.04.2000").has_value());
    CHECK(!Validator::isValidBirthDate(Date::today()));

    const char* path = "test_contacts.txt";
    std::remove(path);
    PhoneBook book(std::make_unique<FileStorage>(path));
    book.load();
    Contact c;
    c.setFirstName("  Пётр ");
    c.setLastName("Иванов");
    c.setEmail("p@mail.ru");
    c.setAddress("дом 1 | кв. \\2");
    c.setBirthDate(Date::parse("01.02.2000"));
    c.setPhones({{PhoneType::Home, "8(812)123-45-67"}});
    CHECK(book.add(c).empty());
    CHECK(!book.add(Contact{}).empty());

    PhoneBook reloaded(std::make_unique<FileStorage>(path));
    reloaded.load();
    CHECK(reloaded.contacts().size() == 1);
    CHECK(reloaded.contacts()[0].firstName() == "Пётр");
    CHECK(reloaded.contacts()[0].address() == "дом 1 | кв. \\2");
    SearchQuery query;
    query.firstName = "петр";
    query.phone = "8812";
    CHECK(reloaded.find(query).size() == 1);
    CHECK(reloaded.remove(reloaded.contacts()[0].id()));
    CHECK(reloaded.contacts().empty());
    std::remove(path);

    std::cout << (failures ? "Есть ошибки\n" : "Все проверки пройдены\n");
    return failures ? 1 : 0;
}
