#pragma once
#include <QAbstractTableModel>
#include <vector>

#include "phonebook/contact.h"

namespace gui {

class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;

    void setContacts(std::vector<phonebook::Contact> contacts);
    const phonebook::Contact& contactAt(int row) const { return contacts_.at(row); }

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    std::vector<phonebook::Contact> contacts_;
};

}
