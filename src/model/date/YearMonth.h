#ifndef YEAR_MONTH_H
#define YEAR_MONTH_H

#include <string>

class Date;

class YearMonth {
public:
    YearMonth(int year, int month);
    explicit YearMonth(const Date& date);

    int getYear() const;
    int getMonth() const;
    std::string toString() const;

    bool operator==(const YearMonth& other) const;
    bool operator>(const YearMonth& other) const;

private:
    int year;
    int month;
};

#endif