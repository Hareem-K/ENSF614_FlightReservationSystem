#include "YearMonth.h"

#include "Date.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

YearMonth::YearMonth(int year, int month)
    : year(year), month(month) {
    if (year < 1 || month < 1 || month > 12) {
        throw std::invalid_argument("Invalid year and month");
    }
}

YearMonth::YearMonth(const Date& date)
    : YearMonth(date.getYear(), date.getMonth()) {}

int YearMonth::getYear() const {
    return year;
}

int YearMonth::getMonth() const {
    return month;
}

std::string YearMonth::toString() const {
    std::ostringstream yearMonthString;
    yearMonthString << std::setfill('0') << std::setw(4) << year << '-'
                    << std::setw(2) << month;
    return yearMonthString.str();
}

bool YearMonth::operator==(const YearMonth& other) const {
    return year == other.year && month == other.month;
}

bool YearMonth::operator>(const YearMonth& other) const {
    if (year != other.year) {
        return year > other.year;
    }
    return month > other.month;
}