#include "Date.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {
bool isLeapYear(int year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

int daysInMonth(int year, int month) {
    switch (month) {
    case 2:
        return isLeapYear(year) ? 29 : 28;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    default:
        return 31;
    }
}
}

Date::Date(int year, int month, int day)
    : year(year), month(month), day(day) {
    if (year < 1 || month < 1 || month > 12 ||
        day < 1 || day > daysInMonth(year, month)) {
        throw invalid_argument("Invalid calendar date");
    }
}

int Date::getYear() const {
    return year;
}

int Date::getMonth() const {
    return month;
}

int Date::getDay() const {
    return day;
}

string Date::toString() const {
    ostringstream dateString;
    dateString << setfill('0') << setw(4) << year << '-'
               << setw(2) << month << '-'
               << setw(2) << day;
    return dateString.str();
}

bool Date::operator==(const Date& other) const {
    return year == other.year && month == other.month && day == other.day;
}

bool Date::operator>(const Date& other) const {
    return other < *this;
}

bool Date::operator<(const Date& other) const {
    if (year != other.year) {
        return year < other.year;
    }
    if (month != other.month) {
        return month < other.month;
    }
    return day < other.day;
}

bool Date::operator<=(const Date& other) const {
    return !(other < *this);
}
