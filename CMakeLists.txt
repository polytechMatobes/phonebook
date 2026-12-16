cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(phonebook_core STATIC
    src/date.cpp
    src/validator.cpp
    src/file_storage.cpp
    src/phone_book.cpp)
target_include_directories(phonebook_core PUBLIC include)

add_executable(phonebook src/main.cpp src/console_ui.cpp)
target_link_libraries(phonebook PRIVATE phonebook_core)

enable_testing()
add_executable(phonebook_tests tests/tests.cpp)
target_link_libraries(phonebook_tests PRIVATE phonebook_core)
add_test(NAME core COMMAND phonebook_tests)

# task2: Qt-приложение и PostgreSQL. -DBUILD_GUI=OFF собирает только консоль.
option(BUILD_GUI "Build Qt GUI" ON)
if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

    add_library(phonebook_db STATIC src/db/db_storage.cpp)
    target_link_libraries(phonebook_db PUBLIC phonebook_core Qt6::Core Qt6::Sql)

    add_executable(phonebook_gui
        src/gui/main.cpp
        src/gui/main_window.cpp
        src/gui/contact_dialog.cpp
        src/gui/contact_table_model.cpp
        src/gui/storage_factory.cpp
        include/gui/main_window.h
        include/gui/contact_dialog.h
        include/gui/contact_table_model.h)
    set_target_properties(phonebook_gui PROPERTIES AUTOMOC ON)
    target_include_directories(phonebook_gui PRIVATE src)
    target_link_libraries(phonebook_gui PRIVATE phonebook_db Qt6::Widgets)

    add_executable(phonebook_db_tests tests/db_tests.cpp)
    target_link_libraries(phonebook_db_tests PRIVATE phonebook_db)
    add_test(NAME database COMMAND phonebook_db_tests)
    set_tests_properties(database PROPERTIES SKIP_RETURN_CODE 77)
endif()
