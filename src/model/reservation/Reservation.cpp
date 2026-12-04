#include "Reservation.h"

#include <cmath>
#include <stdexcept>

Reservation::Reservation(int reservationId, const DateTime& bookedAt, ReservationStatus status, double totalAmount, const string& seatNumber)
    : reservationId(reservationId), bookedAt(bookedAt), status(status), totalAmount(totalAmount), seatNumber(seatNumber) {
    if (reservationId <= 0) {
        throw invalid_argument("Reservation ID must be positive");
    }
    if (!std::isfinite(totalAmount) || totalAmount < 0) {
        throw invalid_argument("Reservation total must be non-negative");
    }

    const long long parsedSeatNumber = std::stoll(seatNumber);
    if (parsedSeatNumber <= 0 || std::to_string(parsedSeatNumber) != seatNumber) {
        throw invalid_argument("Seat number must be a positive integer");
    }
}

void Reservation::confirm() {
    //TODO
}

void Reservation::cancel() {
    //TODO
}

void Reservation::changeFlightAndSeat(Flight flight, const string& seat, double newTotal) {
    //TODO
}