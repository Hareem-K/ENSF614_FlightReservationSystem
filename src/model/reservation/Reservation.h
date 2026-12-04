#ifndef RESERVATION_H
#define RESERVATION_H

#include "DateTime.h"
#include "Flight.h"
#include "ReservationStatus.h"

#include <string>
using namespace std;

class Reservation {
public:
    Reservation(int reservationId, const DateTime& bookedAt, ReservationStatus status, double totalAmount, const string& seatNumber);

    void confirm();
    void cancel();
    void changeFlightAndSeat(Flight flight, const string& seat, double newTotal);

private:
    int reservationId;
    const DateTime bookedAt;
    ReservationStatus status;
    double totalAmount;
    string seatNumber;
};

#endif
