#include "phonebook/phone_book.h"

#include <algorithm>

#include "text_utils.h"

namespace phonebook {
namespace {

bool contains(const std::string& value, const std::string& part) {
    const std::string needle = Validator::trim(part);
    return needle.empty() || text::fold(value).find(text::fold(needle)) != std::wstring::npos;
}

std::string digitsOf(const std::string& value) {
    std::string digits;
    for (char c : value) {
        if (c >= '0' && c <= '9') digits += c;
    }
    return digits;
}

bool matchesPhone(const Contact& contact, const std::string& query) {
    if (Validator::trim(query).empty()) return true;
    const std::string digits = digitsOf(query);
    if (digits.empty()) return false;

    for (const PhoneNumber& phone : contact.phones()) {
        const std::string stored = digitsOf(phone.number);
        if (stored.find(digits) != std::string::npos) return true;
        if (digits[0] == '8' && stored.rfind("7" + digits.substr(1), 0) == 0) return true;
    }
    return false;
}

std::string textField(const Contact& c, SortField field) {
    switch (field) {
        case SortField::FirstName: return c.firstName();
        case SortField::MiddleName: return c.middleName();
        case SortField::Address: return c.address();
        case SortField::Email: return c.email();
        default: return c.lastName();
    }
}

}

PhoneBook::PhoneBook(std::unique_ptr<IContactStorage> storage) : storage_(std::move(storage)) {}

void PhoneBook::load() {
    contacts_ = storage_->loadAll();
}

std::vector<ValidationError> PhoneBook::add(const Contact& contact) {
    Contact prepared = Validator::normalize(contact);
    auto errors = Validator::validate(prepared);
    if (!errors.empty()) return errors;

    prepared.setId(storage_->add(prepared));
    contacts_.push_back(prepared);
    return errors;
}

std::vector<ValidationError> PhoneBook::update(const Contact& contact) {
    const Contact prepared = Validator::normalize(contact);
    auto errors = Validator::validate(prepared);
    if (!errors.empty()) return errors;

    storage_->update(prepared);
    for (Contact& c : contacts_) {
        if (c.id() == prepared.id()) c = prepared;
    }
    return errors;
}

bool PhoneBook::remove(ContactId id) {
    const auto it = std::find_if(contacts_.begin(), contacts_.end(),
                                 [id](const Contact& c) { return c.id() == id; });
    if (it == contacts_.end()) return false;
    storage_->remove(id);
    contacts_.erase(it);
    return true;
}

std::vector<Contact> PhoneBook::find(const SearchQuery& query) const {
    std::vector<Contact> result;
    for (const Contact& c : contacts_) {
        if (contains(c.firstName(), query.firstName) && contains(c.lastName(), query.lastName) &&
            contains(c.middleName(), query.middleName) && contains(c.address(), query.address) &&
            contains(c.email(), query.email) && matchesPhone(c, query.phone)) {
            result.push_back(c);
        }
    }
    return result;
}

std::vector<Contact> PhoneBook::sorted(SortField field, bool ascending) const {
    std::vector<Contact> result = contacts_;
    std::stable_sort(result.begin(), result.end(), [=](const Contact& a, const Contact& b) {
        const Contact& left = ascending ? a : b;
        const Contact& right = ascending ? b : a;
        if (field == SortField::BirthDate) return left.birthDate() < right.birthDate();
        return text::fold(textField(left, field)) < text::fold(textField(right, field));
    });
    return result;
}

}
