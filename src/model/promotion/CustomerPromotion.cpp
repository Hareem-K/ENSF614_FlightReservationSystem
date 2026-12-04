#include "CustomerPromotion.h"

#include <stdexcept>

CustomerPromotion::CustomerPromotion(int customerPromotionId, int customerId,
                                     int promotionId, const YearMonth& displayMonth,
                                     const DateTime& shownAt)
    : customerPromotionId(customerPromotionId),
      customerId(customerId),
      promotionId(promotionId),
      displayMonth(displayMonth),
      shownAt(shownAt) {
    if (customerPromotionId <= 0 || customerId <= 0 || promotionId <= 0) {
        throw std::invalid_argument("Customer promotion IDs must be positive");
    }

    if (!(displayMonth == YearMonth(shownAt.getDate()))) {
        throw std::invalid_argument(
            "Display month must match the shown-at date");
    }
}

int CustomerPromotion::getCustomerPromotionId() const {
    return customerPromotionId;
}

int CustomerPromotion::getCustomerId() const {
    return customerId;
}

int CustomerPromotion::getPromotionId() const {
    return promotionId;
}

const YearMonth& CustomerPromotion::getDisplayMonth() const {
    return displayMonth;
}

const DateTime& CustomerPromotion::getShownAt() const {
    return shownAt;
}
