#pragma once
#include <QDialog>
#include <functional>
#include <vector>

#include "phonebook/validator.h"

class QCheckBox;
class QDateEdit;
class QLineEdit;
class QTableWidget;

namespace gui {

class ContactDialog : public QDialog {
    Q_OBJECT
public:
    using Save = std::function<std::vector<phonebook::ValidationError>(const phonebook::Contact&)>;

    ContactDialog(const phonebook::Contact& contact, Save save, QWidget* parent = nullptr);
    void accept() override;

private:
    void addPhoneRow(const phonebook::PhoneNumber& phone);
    phonebook::Contact contact() const;

    phonebook::Contact original_;
    Save save_;
    QLineEdit* lastName_;
    QLineEdit* firstName_;
    QLineEdit* middleName_;
    QLineEdit* email_;
    QLineEdit* address_;
    QCheckBox* hasBirthDate_;
    QDateEdit* birthDate_;
    QTableWidget* phones_;
};

}
