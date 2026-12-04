#ifndef DATETIME_H
#define DATETIME_H

#include <string>
#include "Date.h"

class DateTime {
    public:
        DateTime(const Date& date, int hour, int minute, int second);

        const Date& getDate() const;
        int getHour() const;
        int getMinute() const;
        int getSecond() const;

        bool operator>(const DateTime& other) const;
        bool operator==(const DateTime& other) const;

        std::string toString() const;

    private:
        Date date;
        int hour;
        int minute;
        int second;
};

#endif 