#pragma once
#include <string>

namespace phonebook {

enum class PhoneType { Work, Home, Office };

struct PhoneNumber {
    PhoneType type = PhoneType::Work;
    std::string number;
};

}
