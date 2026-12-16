#pragma once
#include <QMainWindow>

#include "phonebook/phone_book.h"

class QLineEdit;
class QSortFilterProxyModel;
class QTableView;

namespace gui {

class ContactTableModel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(phonebook::PhoneBook& book, const QString& storageName, QWidget* parent = nullptr);

private:
    void refresh();
    void addContact();
    void editContact();
    void removeContact();
    const phonebook::Contact* selected() const;

    phonebook::PhoneBook& book_;
    QString storageName_;
    ContactTableModel* model_;
    QSortFilterProxyModel* proxy_;
    QTableView* table_;
    QLineEdit* search_[6];
};

}
