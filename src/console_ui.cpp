#include "console/console_ui.h"

#include <istream>
#include <ostream>
#include <string>

namespace console {
using namespace phonebook;

namespace {

struct InputClosed {};

std::string ask(std::istream& in, std::ostream& out, const std::string& prompt) {
    out << prompt << ": " << std::flush;
    std::string line;
    if (!std::getline(in, line)) throw InputClosed{};
    return Validator::trim(line);
}

std::string askText(std::istream& in, std::ostream& out, const std::string& label,
                    bool (*valid)(const std::string&), bool optional,
                    const std::string* current = nullptr,
                    std::string (*normalize)(const std::string&) = nullptr) {
    while (true) {
        std::string prompt = label;
        if (current) prompt += " [" + *current + "]";
        if (current && optional) prompt += " ('-' очистить)";
        std::string value = ask(in, out, prompt);
        if (current && value.empty()) return *current;
        if (current && optional && value == "-") return "";
        if (optional && value.empty()) return "";
        if (normalize) value = normalize(value);
        if (!valid || valid(value)) return value;
        out << "  Некорректное значение, попробуйте ещё раз.\n";
    }
}

std::optional<Date> askDate(std::istream& in, std::ostream& out,
                            const std::optional<Date>& current, bool editing) {
    while (true) {
        std::string prompt = "Дата рождения ДД.ММ.ГГГГ";
        if (editing) prompt += " [" + (current ? current->toString() : "") + "] ('-' очистить)";
        const std::string value = ask(in, out, prompt);
        if (value.empty()) return editing ? current : std::nullopt;
        if (editing && value == "-") return std::nullopt;
        const auto date = Date::parse(value);
        if (date && Validator::isValidBirthDate(*date)) return date;
        out << "  Нужна существующая дата раньше сегодняшней.\n";
    }
}

const char* typeName(PhoneType type) {
    switch (type) {
        case PhoneType::Home: return "домашний";
        case PhoneType::Office: return "служебный";
        default: return "рабочий";
    }
}

PhoneType askType(std::istream& in, std::ostream& out) {
    while (true) {
        const std::string value = ask(in, out, "Тип: 1 рабочий, 2 домашний, 3 служебный");
        if (value == "1") return PhoneType::Work;
        if (value == "2") return PhoneType::Home;
        if (value == "3") return PhoneType::Office;
    }
}

std::vector<PhoneNumber> askPhones(std::istream& in, std::ostream& out,
                                   const std::vector<PhoneNumber>& current) {
    std::vector<PhoneNumber> phones;
    for (const PhoneNumber& old : current) {
        while (true) {
            const std::string value = ask(in, out, std::string("Телефон (") + typeName(old.type) +
                                                   ") [" + old.number + "] ('-' удалить)");
            if (value == "-") break;
            if (value.empty()) { phones.push_back(old); break; }
            if (Validator::isValidPhone(value)) { phones.push_back({old.type, value}); break; }
            out << "  Некорректный номер.\n";
        }
    }
    while (true) {
        const std::string value = ask(in, out, "Новый телефон (Enter - закончить)");
        if (value.empty()) {
            if (!phones.empty()) return phones;
            out << "  Нужен хотя бы один телефон.\n";
        } else if (Validator::isValidPhone(value)) {
            phones.push_back({askType(in, out), value});
        } else {
            out << "  Пример: +7(812)123-45-67 или 88121234567\n";
        }
    }
}

void print(std::ostream& out, const std::vector<Contact>& contacts) {
    if (contacts.empty()) out << "Ничего нет.\n";
    for (const Contact& c : contacts) {
        out << "\n#" << c.id() << "  " << c.lastName() << ' ' << c.firstName() << ' '
            << c.middleName() << "\n  email: " << c.email() << '\n';
        if (c.birthDate()) out << "  дата рождения: " << c.birthDate()->toString() << '\n';
        if (!c.address().empty()) out << "  адрес: " << c.address() << '\n';
        for (const PhoneNumber& p : c.phones())
            out << "  " << typeName(p.type) << ": " << p.number << '\n';
    }
}

std::optional<ContactId> askId(std::istream& in, std::ostream& out) {
    const std::string value = ask(in, out, "Номер контакта (#)");
    if (value.empty() || value.size() > 18 ||
        value.find_first_not_of("0123456789") != std::string::npos)
        return std::nullopt;
    return std::stoll(value);
}

void report(std::ostream& out, const std::vector<ValidationError>& errors) {
    if (errors.empty()) out << "Сохранено.\n";
    for (const ValidationError& e : errors) out << "  " << e.message << '\n';
}

Contact askContact(std::istream& in, std::ostream& out, const Contact* old) {
    Contact c = old ? *old : Contact{};
    const auto name = &Validator::isValidName;
    c.setLastName(askText(in, out, "Фамилия", name, false, old ? &old->lastName() : nullptr));
    c.setFirstName(askText(in, out, "Имя", name, false, old ? &old->firstName() : nullptr));
    c.setMiddleName(askText(in, out, "Отчество", name, true, old ? &old->middleName() : nullptr));
    c.setEmail(askText(in, out, "Email", &Validator::isValidEmail, false,
                       old ? &old->email() : nullptr, &Validator::normalizeEmail));
    c.setAddress(askText(in, out, "Адрес", nullptr, true, old ? &old->address() : nullptr));
    c.setBirthDate(askDate(in, out, c.birthDate(), old != nullptr));
    c.setPhones(askPhones(in, out, c.phones()));
    return c;
}

}

ConsoleUI::ConsoleUI(PhoneBook& book, std::istream& in, std::ostream& out)
    : book_(book), in_(in), out_(out) {}

void ConsoleUI::run() {
    try {
        while (true) {
            out_ << "\n1 Список  2 Добавить  3 Изменить  4 Удалить  5 Поиск  6 Сортировка  0 Выход\n";
            const std::string choice = ask(in_, out_, "Выбор");
            try {
                if (choice == "1") showContacts();
                else if (choice == "2") addContact();
                else if (choice == "3") editContact();
                else if (choice == "4") removeContact();
                else if (choice == "5") searchContacts();
                else if (choice == "6") sortContacts();
                else if (choice == "0") return;
                else out_ << "Нет такого пункта.\n";
            } catch (const StorageError& error) {
                out_ << "Ошибка хранилища: " << error.what() << '\n';
            }
        }
    } catch (const InputClosed&) {
        out_ << '\n';
    }
}

void ConsoleUI::showContacts() const { print(out_, book_.contacts()); }

void ConsoleUI::addContact() { report(out_, book_.add(askContact(in_, out_, nullptr))); }

void ConsoleUI::editContact() {
    const auto id = askId(in_, out_);
    for (const Contact& c : book_.contacts()) {
        if (id && c.id() == *id) {
            const Contact old = c;
            report(out_, book_.update(askContact(in_, out_, &old)));
            return;
        }
    }
    out_ << "Контакт не найден.\n";
}

void ConsoleUI::removeContact() {
    const auto id = askId(in_, out_);
    if (!id || ask(in_, out_, "Удалить? (y/n)") != "y") return;
    out_ << (book_.remove(*id) ? "Удалено.\n" : "Контакт не найден.\n");
}

void ConsoleUI::searchContacts() {
    out_ << "Заполните нужные поля, остальные пропустите (Enter).\n";
    SearchQuery query;
    query.lastName = ask(in_, out_, "Фамилия");
    query.firstName = ask(in_, out_, "Имя");
    query.middleName = ask(in_, out_, "Отчество");
    query.address = ask(in_, out_, "Адрес");
    query.email = ask(in_, out_, "Email");
    query.phone = ask(in_, out_, "Телефон");
    print(out_, book_.find(query));
}

void ConsoleUI::sortContacts() {
    const std::string value =
        ask(in_, out_, "1 фамилия, 2 имя, 3 отчество, 4 адрес, 5 дата рождения, 6 email");
    SortField field;
    if (value == "1") field = SortField::LastName;
    else if (value == "2") field = SortField::FirstName;
    else if (value == "3") field = SortField::MiddleName;
    else if (value == "4") field = SortField::Address;
    else if (value == "5") field = SortField::BirthDate;
    else if (value == "6") field = SortField::Email;
    else { out_ << "Нет такого поля.\n"; return; }
    const bool ascending = ask(in_, out_, "По убыванию? (y/n)") != "y";
    print(out_, book_.sorted(field, ascending));
}

}
