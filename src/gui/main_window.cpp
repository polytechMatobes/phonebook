#include "gui/main_window.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QSortFilterProxyModel>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

#include "gui/contact_dialog.h"
#include "gui/contact_table_model.h"

namespace gui {
using namespace phonebook;

MainWindow::MainWindow(PhoneBook& book, const QString& storageName, QWidget* parent)
    : QMainWindow(parent), book_(book), storageName_(storageName) {
    setWindowTitle("Телефонный справочник");
    resize(1000, 560);

    auto* toolbar = addToolBar("Действия");
    toolbar->setMovable(false);
    toolbar->addAction("Добавить", this, [this] { addContact(); });
    toolbar->addAction("Изменить", this, [this] { editContact(); });
    toolbar->addAction("Удалить", this, [this] { removeContact(); });

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);

    auto* search = new QGridLayout;
    const char* names[] = {"Фамилия", "Имя", "Отчество", "Адрес", "Email", "Телефон"};
    for (int i = 0; i < 6; ++i) {
        search_[i] = new QLineEdit(central);
        search_[i]->setPlaceholderText(QString("Поиск: ") + names[i]);
        search_[i]->setClearButtonEnabled(true);
        search->addWidget(search_[i], i / 3, i % 3);
        connect(search_[i], &QLineEdit::textChanged, this, [this] { refresh(); });
    }
    layout->addLayout(search);

    model_ = new ContactTableModel(this);
    proxy_ = new QSortFilterProxyModel(this);
    proxy_->setSourceModel(model_);
    proxy_->setSortRole(Qt::UserRole);

    table_ = new QTableView(central);
    table_->setModel(proxy_);
    table_->verticalHeader()->hide();
    table_->setSortingEnabled(true);
    table_->sortByColumn(0, Qt::AscendingOrder);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setStretchLastSection(true);
    connect(table_, &QTableView::doubleClicked, this, [this] { editContact(); });
    layout->addWidget(table_);

    setCentralWidget(central);
    refresh();
}

void MainWindow::refresh() {
    SearchQuery query;
    query.lastName = search_[0]->text().toStdString();
    query.firstName = search_[1]->text().toStdString();
    query.middleName = search_[2]->text().toStdString();
    query.address = search_[3]->text().toStdString();
    query.email = search_[4]->text().toStdString();
    query.phone = search_[5]->text().toStdString();

    model_->setContacts(book_.find(query));
    table_->resizeColumnsToContents();
    statusBar()->showMessage(QString("Хранилище: %1. Показано %2 из %3")
                                 .arg(storageName_)
                                 .arg(model_->rowCount())
                                 .arg(book_.contacts().size()));
}

const Contact* MainWindow::selected() const {
    const QModelIndexList rows = table_->selectionModel()->selectedRows();
    if (rows.isEmpty()) return nullptr;
    return &model_->contactAt(proxy_->mapToSource(rows.first()).row());
}

void MainWindow::addContact() {
    ContactDialog dialog({}, [this](const Contact& c) { return book_.add(c); }, this);
    if (dialog.exec() == QDialog::Accepted) refresh();
}

void MainWindow::editContact() {
    const Contact* current = selected();
    if (!current) return;
    ContactDialog dialog(*current, [this](const Contact& c) { return book_.update(c); }, this);
    if (dialog.exec() == QDialog::Accepted) refresh();
}

void MainWindow::removeContact() {
    const Contact* current = selected();
    if (!current) return;
    const ContactId id = current->id();
    const QString name = QString::fromStdString(current->lastName() + " " + current->firstName());
    if (QMessageBox::question(this, "Удаление", "Удалить контакт " + name + "?") != QMessageBox::Yes)
        return;
    try {
        book_.remove(id);
    } catch (const StorageError& error) {
        QMessageBox::critical(this, "Ошибка хранилища", QString::fromStdString(error.what()));
    }
    refresh();
}

}
