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
