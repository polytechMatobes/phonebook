cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# task0: только интерфейсы. В task1 станет STATIC-библиотекой с src/*.cpp
add_library(phonebook_core INTERFACE)
target_include_directories(phonebook_core INTERFACE include)
