#include <QApplication>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QMessageBox>
#include <QTranslator>

#include "gui/main_window.h"
#include "gui/storage_factory.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QTranslator translator;
    if (translator.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&translator);

    const QStringList args = app.arguments();
    const QString config = args.size() > 1 ? args[1] : "phonebook.ini";

    try {
        if (args.size() > 1 && !QFileInfo::exists(config))
            throw phonebook::StorageError(("Нет файла настроек " + config).toStdString());

        gui::Storage storage = gui::makeStorage(config);
        phonebook::PhoneBook book(std::move(storage.storage));
        book.load();

        gui::MainWindow window(book, storage.name);
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Ошибка запуска", QString::fromUtf8(error.what()));
        return 1;
    }
}
