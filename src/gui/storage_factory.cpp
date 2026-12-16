#include "gui/storage_factory.h"

#include <QSettings>

#include "db/db_storage.h"
#include "phonebook/file_storage.h"

namespace gui {
using namespace phonebook;

Storage makeStorage(const QString& configPath) {
    QSettings config(configPath, QSettings::IniFormat);
    const QString type = config.value("storage/type", "file").toString();

    if (type == "file") {
        const QString path = config.value("file/path", "contacts.txt").toString();
        return {std::make_unique<FileStorage>(path.toStdString()), "файл " + path};
    }
    if (type == "postgres") {
        db::DbSettings s;
        s.host = config.value("database/host", s.host).toString();
        s.port = config.value("database/port", s.port).toInt();
        s.name = config.value("database/name", s.name).toString();
        s.user = config.value("database/user", s.user).toString();
        s.password = config.value("database/password").toString();
        return {std::make_unique<db::DbStorage>(s), "PostgreSQL " + s.host + "/" + s.name};
    }
    throw StorageError(("Неизвестный тип хранилища: " + type).toStdString());
}

}
