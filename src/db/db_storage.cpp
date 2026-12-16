#include "db/db_storage.h"

#include <QDate>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <map>

namespace db {
using namespace phonebook;

namespace {

[[noreturn]] void fail(const QString& what, const QSqlError& error) {
    throw StorageError((what + ": " + error.text()).toStdString());
}

QString qs(const std::string& value) { return QString::fromStdString(value); }

void exec(QSqlQuery& query) {
    if (!query.exec()) fail("Ошибка запроса", query.lastError());
}

void run(QSqlQuery& query, const QString& sql) {
    if (!query.exec(sql)) fail("Ошибка запроса", query.lastError());
}

class Transaction {
public:
    explicit Transaction(QSqlDatabase database) : database_(database) {
        if (!database_.transaction()) fail("Не удалось начать транзакцию", database_.lastError());
    }
    ~Transaction() {
        if (!done_) database_.rollback();
    }
    void commit() {
        if (!database_.commit()) fail("Не удалось сохранить", database_.lastError());
        done_ = true;
    }

private:
    QSqlDatabase database_;
    bool done_ = false;
};

void bindContact(QSqlQuery& query, const Contact& c) {
    query.bindValue(":first", qs(c.firstName()));
    query.bindValue(":last", qs(c.lastName()));
    query.bindValue(":middle", qs(c.middleName()));
    query.bindValue(":address", qs(c.address()));
    query.bindValue(":email", qs(c.email()));
    QVariant birth;
    if (const auto& date = c.birthDate())
        birth = QDate(date->year(), date->month(), date->day());
    query.bindValue(":birth", birth);
}

void insertPhones(QSqlDatabase database, ContactId id, const std::vector<PhoneNumber>& phones) {
    QSqlQuery query(database);
    query.prepare("INSERT INTO phones (contact_id, type, number) VALUES (:id, :type, :number)");
    for (const PhoneNumber& phone : phones) {
        query.bindValue(":id", static_cast<qlonglong>(id));
        query.bindValue(":type", static_cast<int>(phone.type));
        query.bindValue(":number", qs(phone.number));
        exec(query);
    }
}

}

DbStorage::DbStorage(const DbSettings& settings)
    : connection_(QUuid::createUuid().toString()) {
    QString problem;
    {
        QSqlDatabase database = QSqlDatabase::addDatabase("QPSQL", connection_);
        database.setHostName(settings.host);
        database.setPort(settings.port);
        database.setDatabaseName(settings.name);
        database.setUserName(settings.user);
        database.setPassword(settings.password);
        database.setConnectOptions("connect_timeout=5");
        if (!database.open()) problem = database.lastError().text();
    }
    try {
        if (!problem.isEmpty())
            throw StorageError(("Нет подключения к БД: " + problem).toStdString());
        createTables();
    } catch (...) {
        QSqlDatabase::removeDatabase(connection_);
        throw;
    }
}

DbStorage::~DbStorage() {
    QSqlDatabase::removeDatabase(connection_);
}

void DbStorage::createTables() {
    QSqlQuery query(QSqlDatabase::database(connection_));
    run(query, "SET client_min_messages TO warning");
    run(query,
        "CREATE TABLE IF NOT EXISTS contacts ("
        " id BIGSERIAL PRIMARY KEY,"
        " first_name TEXT NOT NULL,"
        " last_name TEXT NOT NULL,"
        " middle_name TEXT NOT NULL DEFAULT '',"
        " address TEXT NOT NULL DEFAULT '',"
        " birth_date DATE,"
        " email TEXT NOT NULL)");
    run(query,
        "CREATE TABLE IF NOT EXISTS phones ("
        " id BIGSERIAL PRIMARY KEY,"
        " contact_id BIGINT NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
        " type SMALLINT NOT NULL CHECK (type BETWEEN 0 AND 2),"
        " number TEXT NOT NULL)");
}

std::vector<Contact> DbStorage::loadAll() {
    QSqlDatabase database = QSqlDatabase::database(connection_);

    std::map<ContactId, std::vector<PhoneNumber>> phones;
    QSqlQuery query(database);
    run(query, "SELECT contact_id, type, number FROM phones ORDER BY id");
    while (query.next()) {
        phones[query.value(0).toLongLong()].push_back(
            {static_cast<PhoneType>(query.value(1).toInt()), query.value(2).toString().toStdString()});
    }

    std::vector<Contact> contacts;
    run(query, "SELECT id, first_name, last_name, middle_name, address, email, birth_date "
               "FROM contacts ORDER BY id");
    while (query.next()) {
        Contact c;
        c.setId(query.value(0).toLongLong());
        c.setFirstName(query.value(1).toString().toStdString());
        c.setLastName(query.value(2).toString().toStdString());
        c.setMiddleName(query.value(3).toString().toStdString());
        c.setAddress(query.value(4).toString().toStdString());
        c.setEmail(query.value(5).toString().toStdString());
        if (!query.value(6).isNull())
            c.setBirthDate(Date::parse(query.value(6).toDate().toString("dd.MM.yyyy").toStdString()));
        c.setPhones(phones[c.id()]);
        contacts.push_back(c);
    }
    return contacts;
}

ContactId DbStorage::add(const Contact& contact) {
    QSqlDatabase database = QSqlDatabase::database(connection_);
    Transaction transaction(database);

    QSqlQuery query(database);
    query.prepare("INSERT INTO contacts (first_name, last_name, middle_name, address, email, birth_date) "
                  "VALUES (:first, :last, :middle, :address, :email, :birth) RETURNING id");
    bindContact(query, contact);
    exec(query);
    if (!query.next()) fail("Не получен id контакта", query.lastError());
    const ContactId id = query.value(0).toLongLong();

    insertPhones(database, id, contact.phones());
    transaction.commit();
    return id;
}

void DbStorage::update(const Contact& contact) {
    QSqlDatabase database = QSqlDatabase::database(connection_);
    Transaction transaction(database);

    QSqlQuery query(database);
    query.prepare("UPDATE contacts SET first_name = :first, last_name = :last, middle_name = :middle, "
                  "address = :address, email = :email, birth_date = :birth WHERE id = :id");
    bindContact(query, contact);
    query.bindValue(":id", static_cast<qlonglong>(contact.id()));
    exec(query);
    if (query.numRowsAffected() == 0) throw StorageError("Контакт не найден");

    query.prepare("DELETE FROM phones WHERE contact_id = :id");
    query.bindValue(":id", static_cast<qlonglong>(contact.id()));
    exec(query);
    insertPhones(database, contact.id(), contact.phones());
    transaction.commit();
}

void DbStorage::remove(ContactId id) {
    QSqlQuery query(QSqlDatabase::database(connection_));
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", static_cast<qlonglong>(id));
    exec(query);
    if (query.numRowsAffected() == 0) throw StorageError("Контакт не найден");
}

}
