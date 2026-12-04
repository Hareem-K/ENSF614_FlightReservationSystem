#ifndef PAYMENT_H
#define PAYMENT_H

#include "DateTime.h"
#include "PaymentStatus.h"

#include <string>
using namespace std;

class Payment {
public:
    Payment(int paymentId, const DateTime& paymentDate, double amount, const string& paymentMethod, PaymentStatus status, const string& transactionReference);

    void beginRetry(double amount); 
    void markSuccessful(const string& reference);
    void markFailed();

private:
    int paymentId;
    const DateTime paymentDate;
    double amount;
    const string paymentMethod;
    PaymentStatus status;
    const string transactionReference;
};

#endif
