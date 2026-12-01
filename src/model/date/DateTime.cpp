#include "DateTime.h"
#include "Date.h"

#include <stdexcept>


DateTime::DateTime(const Date& date, int hour, int minute, int second)
    : date(date), hour(hour), minute(minute), second(second) {
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) {
        throw invalid_argument("Invalid time");
    }
}

const Date& DateTime::getDate() const {
    return date;
}

int DateTime::getHour() const {
    return hour;
}

int DateTime::getMinute() const {
    return minute;
}

int DateTime::getSecond() const {
    return second;
}

