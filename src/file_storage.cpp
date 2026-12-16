#include "phonebook/file_storage.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace phonebook {
namespace {

std::string escape(const std::string& value) {
    std::string result;
    for (char c : value) {
        if (c == '\\' || c == '|') { result += '\\'; result += c; }
        else if (c == '\n') { result += "\\n"; }
        else { result += c; }
    }
    return result;
}

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields(1);
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            ++i;
            fields.back() += line[i] == 'n' ? '\n' : line[i];
        } else if (line[i] == '|') {
            fields.emplace_back();
        } else {
            fields.back() += line[i];
        }
    }
    return fields;
}

char typeCode(PhoneType type) {
    switch (type) {
        case PhoneType::Home: return 'H';
        case PhoneType::Office: return 'O';
        default: return 'W';
    }
}

std::vector<PhoneNumber> parsePhones(const std::string& text) {
    std::vector<PhoneNumber> phones;
    std::size_t start = 0;
    while (start < text.size()) {
        std::size_t end = text.find(',', start);
        if (end == std::string::npos) end = text.size();
        const std::string item = text.substr(start, end - start);
        if (item.size() < 3 || item[1] != ':' || std::string("WHO").find(item[0]) == std::string::npos)
            throw StorageError("неверный формат телефона");
        const PhoneType type = item[0] == 'H' ? PhoneType::Home
                             : item[0] == 'O' ? PhoneType::Office : PhoneType::Work;
        phones.push_back({type, item.substr(2)});
        start = end + 1;
    }
    return phones;
}

Contact parseContact(const std::string& line) {
    const std::vector<std::string> fields = splitFields(line);
    if (fields.size() != 8) throw StorageError("неверное число полей");

    if (fields[0].empty() || fields[0].size() > 18 ||
        fields[0].find_first_not_of("0123456789") != std::string::npos)
        throw StorageError("неверный id");

    Contact contact;
    contact.setId(std::stoll(fields[0]));
    contact.setLastName(fields[1]);
    contact.setFirstName(fields[2]);
    contact.setMiddleName(fields[3]);
    contact.setAddress(fields[4]);
    if (!fields[5].empty()) {
        const auto date = Date::parse(fields[5]);
        if (!date) throw StorageError("неверная дата");
        contact.setBirthDate(date);
    }
    contact.setEmail(fields[6]);
    contact.setPhones(parsePhones(fields[7]));
    return contact;
}

std::string serialize(const Contact& c) {
    std::string phones;
    for (const PhoneNumber& phone : c.phones()) {
        if (!phones.empty()) phones += ',';
        phones += typeCode(phone.type);
        phones += ':' + phone.number;
    }
    return std::to_string(c.id()) + '|' + escape(c.lastName()) + '|' + escape(c.firstName()) + '|' +
           escape(c.middleName()) + '|' + escape(c.address()) + '|' +
           (c.birthDate() ? c.birthDate()->toString() : "") + '|' + escape(c.email()) + '|' +
           escape(phones);
}

std::vector<Contact>::iterator findById(std::vector<Contact>& contacts, ContactId id) {
    const auto it = std::find_if(contacts.begin(), contacts.end(),
                                 [id](const Contact& c) { return c.id() == id; });
    if (it == contacts.end()) throw StorageError("Контакт не найден");
    return it;
}

}

FileStorage::FileStorage(const std::string& path) : path_(path) {}

std::vector<Contact> FileStorage::loadAll() {
    std::vector<Contact> contacts;
    if (!std::filesystem::exists(path_)) return contacts;

    std::ifstream file(path_);
    if (!file) throw StorageError("Не удалось открыть файл " + path_);

    std::string line;
    for (int number = 1; std::getline(file, line); ++number) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        try {
            contacts.push_back(parseContact(line));
        } catch (const StorageError& error) {
            throw StorageError(path_ + ", строка " + std::to_string(number) + ": " + error.what());
        }
    }
    if (file.bad()) throw StorageError("Ошибка чтения файла " + path_);
    return contacts;
}

ContactId FileStorage::add(const Contact& contact) {
    std::vector<Contact> contacts = loadAll();
    ContactId id = 1;
    for (const Contact& c : contacts) id = std::max(id, c.id() + 1);

    contacts.push_back(contact);
    contacts.back().setId(id);
    writeAll(contacts);
    return id;
}

void FileStorage::update(const Contact& contact) {
    std::vector<Contact> contacts = loadAll();
    *findById(contacts, contact.id()) = contact;
    writeAll(contacts);
}

void FileStorage::remove(ContactId id) {
    std::vector<Contact> contacts = loadAll();
    contacts.erase(findById(contacts, id));
    writeAll(contacts);
}

void FileStorage::writeAll(const std::vector<Contact>& contacts) const {
    const std::string temporary = path_ + ".tmp";
    {
        std::ofstream file(temporary, std::ios::trunc);
        for (const Contact& c : contacts) file << serialize(c) << '\n';
        file.flush();
        if (!file) throw StorageError("Не удалось записать файл " + temporary);
    }
    std::error_code error;
    std::filesystem::rename(temporary, path_, error);
    if (error) throw StorageError("Не удалось сохранить файл " + path_ + ": " + error.message());
}

}
