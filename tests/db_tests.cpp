#include <QCoreApplication>
#include <cstdlib>
#include <iostream>

#include "db/db_storage.h"
#include "phonebook/phone_book.h"

using namespace phonebook;

static int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << '\n'; ++failures; } } while (0)

int main(int argc, char* argv[]) {
    if (!std::getenv("PHONEBOOK_TEST_DB")) return 77;

    QCoreApplication app(argc, argv);
    db::DbSettings settings;
    settings.password = "phonebook";
    db::DbStorage storage(settings);

    Contact c;
    c.setFirstName("Тест");
    c.setLastName("O'Brien");
    c.setEmail("t@mail.ru");
    c.setPhones({{PhoneType::Home, "+78121234567"}, {PhoneType::Office, "+78127654321"}});
    c.setId(storage.add(c));

    const auto find = [&]() -> Contact {
        for (const Contact& item : storage.loadAll())
            if (item.id() == c.id()) return item;
        return {};
    };
    CHECK(find().lastName() == "O'Brien");
    CHECK(find().phones().size() == 2);
    CHECK(!find().birthDate().has_value());

    c.setBirthDate(Date::parse("29.02.2000"));
    c.setPhones({{PhoneType::Work, "+78120000000"}});
    storage.update(c);
    CHECK(find().birthDate() == c.birthDate());
    CHECK(find().phones().size() == 1);

    storage.remove(c.id());
    CHECK(find().id() == 0);

    std::cout << (failures ? "Есть ошибки\n" : "Все проверки пройдены\n");
    return failures ? 1 : 0;
}
