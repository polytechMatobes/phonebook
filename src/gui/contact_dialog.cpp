#include "gui/contact_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>

#include "phonebook/contact_storage.h"

namespace gui {
using namespace phonebook;

ContactDialog::ContactDialog(const Contact& contact, Save save, QWidget* parent)
    : QDialog(parent), original_(contact), save_(std::move(save)) {
    setWindowTitle(contact.id() ? "Изменить контакт" : "Новый контакт");
    resize(480, 460);

    const auto edit = [this](const std::string& value) {
        return new QLineEdit(QString::fromStdString(value), this);
    };
    lastName_ = edit(contact.lastName());
    firstName_ = edit(contact.firstName());
    middleName_ = edit(contact.middleName());
    email_ = edit(contact.email());
    address_ = edit(contact.address());

    hasBirthDate_ = new QCheckBox("Указана", this);
    birthDate_ = new QDateEdit(this);
    birthDate_->setDisplayFormat("dd.MM.yyyy");
    birthDate_->setCalendarPopup(true);
    birthDate_->setDateRange(QDate(100, 1, 1), QDate::currentDate().addDays(-1));
    birthDate_->setDate(QDate(2000, 1, 1));
    if (const auto& date = contact.birthDate()) {
        birthDate_->setDate(QDate(date->year(), date->month(), date->day()));
        hasBirthDate_->setChecked(true);
    }
    birthDate_->setEnabled(hasBirthDate_->isChecked());
    connect(hasBirthDate_, &QCheckBox::toggled, birthDate_, &QWidget::setEnabled);

    phones_ = new QTableWidget(0, 2, this);
    phones_->setHorizontalHeaderLabels({"Тип", "Номер"});
    phones_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    for (const PhoneNumber& phone : contact.phones()) addPhoneRow(phone);
    if (contact.phones().empty()) addPhoneRow({});

    auto* addPhone = new QPushButton("Добавить номер", this);
    auto* removePhone = new QPushButton("Удалить номер", this);
    addPhone->setAutoDefault(false);
    removePhone->setAutoDefault(false);
    connect(addPhone, &QPushButton::clicked, this, [this] { addPhoneRow({}); });
    connect(removePhone, &QPushButton::clicked, this, [this] {
        if (phones_->currentRow() >= 0) phones_->removeRow(phones_->currentRow());
    });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* phoneButtons = new QHBoxLayout;
    phoneButtons->addWidget(addPhone);
    phoneButtons->addWidget(removePhone);

    auto* birth = new QHBoxLayout;
    birth->addWidget(hasBirthDate_);
    birth->addWidget(birthDate_, 1);

    auto* form = new QFormLayout(this);
    form->addRow("Фамилия *", lastName_);
    form->addRow("Имя *", firstName_);
    form->addRow("Отчество", middleName_);
    form->addRow("Email *", email_);
    form->addRow("Адрес", address_);
    form->addRow("Дата рождения", birth);
    form->addRow("Телефоны *", phones_);
    form->addRow("", phoneButtons);
    form->addRow(buttons);
}

void ContactDialog::addPhoneRow(const PhoneNumber& phone) {
    const int row = phones_->rowCount();
    phones_->insertRow(row);

    auto* type = new QComboBox;
    type->addItems({"рабочий", "домашний", "служебный"});
    type->setCurrentIndex(static_cast<int>(phone.type));
    phones_->setCellWidget(row, 0, type);

    auto* number = new QLineEdit(QString::fromStdString(phone.number));
    number->setPlaceholderText("+7(812)123-45-67");
    phones_->setCellWidget(row, 1, number);
    phones_->setCurrentCell(row, 1);
}

Contact ContactDialog::contact() const {
    Contact c = original_;
    c.setLastName(lastName_->text().toStdString());
    c.setFirstName(firstName_->text().toStdString());
    c.setMiddleName(middleName_->text().toStdString());
    c.setEmail(email_->text().toStdString());
    c.setAddress(address_->text().toStdString());

    std::optional<Date> birth;
    if (hasBirthDate_->isChecked())
        birth = Date::parse(birthDate_->date().toString("dd.MM.yyyy").toStdString());
    c.setBirthDate(birth);

    std::vector<PhoneNumber> phones;
    for (int row = 0; row < phones_->rowCount(); ++row) {
        const auto* type = qobject_cast<QComboBox*>(phones_->cellWidget(row, 0));
        const auto* number = qobject_cast<QLineEdit*>(phones_->cellWidget(row, 1));
        const std::string value = Validator::trim(number->text().toStdString());
        if (!value.empty())
            phones.push_back({static_cast<PhoneType>(type->currentIndex()), value});
    }
    c.setPhones(phones);
    return c;
}

void ContactDialog::accept() {
    try {
        const auto errors = save_(contact());
        if (errors.empty()) {
            QDialog::accept();
            return;
        }
        QStringList messages;
        for (const ValidationError& error : errors)
            messages << QString::fromStdString(error.message);
        QMessageBox::warning(this, "Проверьте данные", messages.join('\n'));
    } catch (const StorageError& error) {
        QMessageBox::critical(this, "Ошибка хранилища", QString::fromStdString(error.what()));
    }
}

}
