#pragma once
#include <string>
#include <vector>

#include "phonebook/contact_storage.h"

namespace phonebook {

class FileStorage : public IContactStorage {
public:
    explicit FileStorage(const std::string& path);

    std::vector<Contact> loadAll() override;
    ContactId add(const Contact& contact) override;
    void update(const Contact& contact) override;
    void remove(ContactId id) override;

private:
    void writeAll(const std::vector<Contact>& contacts) const;

    std::string path_;
};

}
