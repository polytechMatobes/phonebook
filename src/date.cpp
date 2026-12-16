#include "phonebook/date.h"

#include <cstdio>
#include <ctime>
#include <regex>
#include <tuple>

namespace phonebook {

std::optional<Date> Date::parse(const std::string& text) {
    static const std::regex format(R"(^([0-9]{2})\.([0-9]{2})\.([0-9]{4})$)");
    std::smatch match;
    if (!std::regex_match(text, match, format)) return std::nullopt;

    const int day = std::stoi(match[1].str());
    const int month = std::stoi(match[2].str());
    const int year = std::stoi(match[3].str());
    if (year < 1 || month < 1 || month > 12) return std::nullopt;
    if (day < 1 || day > daysInMonth(year, month)) return std::nullopt;
    return Date(day, month, year);
}

Date Date::today() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    return Date(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int Date::daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}

std::string Date::toString() const {
    char buffer[40];
    std::snprintf(buffer, sizeof(buffer), "%02d.%02d.%04d", day_, month_, year_);
    return buffer;
}

bool Date::operator<(const Date& other) const {
    return std::tie(year_, month_, day_) < std::tie(other.year_, other.month_, other.day_);
}

bool Date::operator==(const Date& other) const {
    return std::tie(year_, month_, day_) == std::tie(other.year_, other.month_, other.day_);
}

}
