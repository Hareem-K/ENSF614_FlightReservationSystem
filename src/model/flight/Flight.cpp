#include "Flight.h"
#include "Aircraft.h"
#include "Route.h"
#include <stdexcept>

Flight::Flight(int flightId, const std::string& flightNumber, const std::string& airline,
               const DateTime& departureDateTime, const DateTime& arrivalDateTime,
               double price, FlightStatus status): flightId(flightId), flightNumber(flightNumber), airline(airline), departureDateTime(departureDateTime), arrivalDateTime(arrivalDateTime), price(price), status(status) {
    if (departureDateTime.getDate() > arrivalDateTime.getDate() ||
        (departureDateTime.getDate() == arrivalDateTime.getDate() && departureDateTime.getHour() > arrivalDateTime.getHour()) ||
        (departureDateTime.getDate() == arrivalDateTime.getDate() && departureDateTime.getHour() == arrivalDateTime.getHour() && departureDateTime.getMinute() > arrivalDateTime.getMinute()) ||
        (departureDateTime.getDate() == arrivalDateTime.getDate() && departureDateTime.getHour() == arrivalDateTime.getHour() && departureDateTime.getMinute() == arrivalDateTime.getMinute() && departureDateTime.getSecond() > arrivalDateTime.getSecond())) {
        throw std::invalid_argument("Departure time must be before arrival time.");
    }
}

bool Flight::isSeatAvailable(const std::string& seat) const {
    //TODO: Implementation for checking seat availability
    return true; // Placeholder
}

void Flight::changeSchedule(const DateTime& departure, const DateTime& arrival) {
    if (departure.getDate() > arrival.getDate() ||
        (departure.getDate() == arrival.getDate() && departure.getHour() > arrival.getHour()) ||
        (departure.getDate() == arrival.getDate() && departure.getHour() == arrival.getHour() && departure.getMinute() > arrival.getMinute()) ||
        (departure.getDate() == arrival.getDate() && departure.getHour() == arrival.getHour() && departure.getMinute() == arrival.getMinute() && departure.getSecond() > arrival.getSecond())) {
        throw std::invalid_argument("Departure time must be before arrival time.");
    }
    departureDateTime = departure;
    arrivalDateTime = arrival;
}