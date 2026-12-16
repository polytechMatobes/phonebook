#include <iostream>
#include <memory>

#include "console/console_ui.h"
#include "phonebook/file_storage.h"

int main(int argc, char* argv[]) {
    const std::string path = argc > 1 ? argv[1] : "contacts.txt";
    phonebook::PhoneBook book(std::make_unique<phonebook::FileStorage>(path));
    try {
        book.load();
    } catch (const std::exception& error) {
        std::cerr << "Не удалось загрузить справочник: " << error.what() << '\n';
        return 1;
    }
    console::ConsoleUI(book, std::cin, std::cout).run();
    return 0;
}
