#include "gui/contact_table_model.h"

#include <QDate>
#include <QStringList>

#include "text_utils.h"

namespace gui {
using namespace phonebook;

namespace {
enum Column { LastName, FirstName, MiddleName, BirthDate, Email, Address, Phones, Count };
}

void ContactTableModel::setContacts(std::vector<Contact> contacts) {
    beginResetModel();
    contacts_ = std::move(contacts);
    endResetModel();
}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(contacts_.size());
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : Count;
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || (role != Qt::DisplayRole && role != Qt::UserRole)) return {};
    const Contact& c = contacts_.at(index.row());

    std::string value;
    switch (index.column()) {
        case LastName: value = c.lastName(); break;
        case FirstName: value = c.firstName(); break;
        case MiddleName: value = c.middleName(); break;
        case Email: value = c.email(); break;
        case Address: value = c.address(); break;
        case BirthDate: {
            const auto& date = c.birthDate();
            if (role == Qt::DisplayRole)
                return date ? QString::fromStdString(date->toString()) : QString();
            return date ? QDate(date->year(), date->month(), date->day()) : QDate();
        }
        case Phones: {
            QStringList numbers;
            for (const PhoneNumber& phone : c.phones())
                numbers << QString::fromStdString(phone.number);
            return numbers.join(", ");
        }
        default: return {};
    }
    if (role == Qt::UserRole) return QString::fromStdWString(text::fold(value));
    return QString::fromStdString(value);
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QAbstractTableModel::headerData(section, orientation, role);
    static const char* titles[] = {"Фамилия", "Имя", "Отчество", "Дата рождения",
                                   "Email", "Адрес", "Телефоны"};
    return QString::fromUtf8(titles[section]);
}

}
