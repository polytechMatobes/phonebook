#pragma once
#include <QString>
#include <vector>

#include "phonebook/contact_storage.h"

namespace db {

struct DbSettings {
    QString host = "localhost";
    int port = 5432;
    QString name = "phonebook";
    QString user = "phonebook";
    QString password;
};

class DbStorage : public phonebook::IContactStorage {
public:
    explicit DbStorage(const DbSettings& settings);
    ~DbStorage() override;
    DbStorage(const DbStorage&) = delete;
    DbStorage& operator=(const DbStorage&) = delete;

    std::vector<phonebook::Contact> loadAll() override;
    phonebook::ContactId add(const phonebook::Contact& contact) override;
    void update(const phonebook::Contact& contact) override;
    void remove(phonebook::ContactId id) override;

private:
    void createTables();

    QString connection_;
};

}
