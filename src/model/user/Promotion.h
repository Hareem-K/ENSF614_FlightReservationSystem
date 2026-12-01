#ifndef PROMOTION_H
#define PROMOTION_H

#include "Date.h"

#include <string>
using namespace std;

class Promotion {
public:
    Promotion(int promotionId, const string& title, const string& description,
              double discountPercentage, const Date& startDate,
              const Date& endDate);

    int getPromotionId() const;
    const string& getTitle() const;
    const string& getDescription() const;
    double getDiscountPercentage() const;
    const Date& getStartDate() const;
    const Date& getEndDate() const;

    bool isActive(Date onDate) const;

private:
    int promotionId;
    string title;
    string description;
    double discountPercentage;
    Date startDate;
    Date endDate;
};

#endif
