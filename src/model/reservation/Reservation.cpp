#include "Reservation.h"

Reservation::Reservation(int paymentId, const DateTime& paymentDate, double amount, const string& paymentMethod, PaymentStatus status, const string& transactionReference)
    : paymentId(paymentId), paymentDate(paymentDate), amount(amount), paymentMethod(paymentMethod), status(status), transactionReference(transactionReference) {}

void beginRetry(double amount) {
    //TODO
}

void markSuccessful(const string& reference) {
    //TODO
}

void markFailed() {
    //TODO
}