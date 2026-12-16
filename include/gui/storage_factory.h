#pragma once
#include <QString>
#include <memory>

#include "phonebook/contact_storage.h"

namespace gui {

struct Storage {
    std::unique_ptr<phonebook::IContactStorage> storage;
    QString name;
};

Storage makeStorage(const QString& configPath);

}