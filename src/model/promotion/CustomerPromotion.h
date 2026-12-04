#ifndef CUSTOMER_PROMOTION_H
#define CUSTOMER_PROMOTION_H

#include "DateTime.h"
#include "YearMonth.h"

class CustomerPromotion {
public:
    CustomerPromotion(int customerPromotionId, int customerId, int promotionId,
                      const YearMonth& displayMonth, const DateTime& shownAt);

    int getCustomerPromotionId() const;
    int getCustomerId() const;
    int getPromotionId() const;
    const YearMonth& getDisplayMonth() const;
    const DateTime& getShownAt() const;

private:
    int customerPromotionId;
    int customerId;
    int promotionId;
    YearMonth displayMonth;
    DateTime shownAt;
};

#endif
