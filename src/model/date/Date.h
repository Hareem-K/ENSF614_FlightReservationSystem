#ifndef DATE_H
#define DATE_H

#include <string>

using namespace std;

class Date {
public:
    Date(int year, int month, int day);

    int getYear() const;
    int getMonth() const;
    int getDay() const;
    string toString() const;

    bool operator==(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;

private:
    int year;
    int month;
    int day;
};

#endif
