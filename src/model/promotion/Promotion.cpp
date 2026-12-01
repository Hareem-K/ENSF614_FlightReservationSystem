#include "Promotion.h"

Promotion::Promotion(int promotionId, const string& title,
                     const string& description, double discountPercentage,
                     const Date& startDate, const Date& endDate)
    : promotionId(promotionId),
      title(title),
      description(description),
      discountPercentage(discountPercentage),
      startDate(startDate),
      endDate(endDate) {}

int Promotion::getPromotionId() const {
    return promotionId;
}

const string& Promotion::getTitle() const {
    return title;
}

const string& Promotion::getDescription() const {
    return description;
}

double Promotion::getDiscountPercentage() const {
    return discountPercentage;
}

const Date& Promotion::getStartDate() const {
    return startDate;
}

const Date& Promotion::getEndDate() const {
    return endDate;
}

bool Promotion::isActive(Date onDate) const {
    return startDate <= onDate && onDate <= endDate;
}
