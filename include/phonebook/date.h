#pragma once
#include <optional>
#include <string>

namespace phonebook {

class Date {
public:
    static std::optional<Date> parse(const std::string& text);
    static Date today();
    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);

    int day() const { return day_; }
    int month() const { return month_; }
    int year() const { return year_; }

    std::string toString() const;
    bool operator<(const Date& other) const;
    bool operator==(const Date& other) const;

private:
    Date(int day, int month, int year) : day_(day), month_(month), year_(year) {}

    int day_;
    int month_;
    int year_;
};

}
