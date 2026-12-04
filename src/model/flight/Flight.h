#ifndef FLIGHT_H
#define FLIGHT_H

#include "DateTime.h"
#include "FlightStatus.h"
#include <string>

class Flight {
    public:
        Flight(int flightId, const std::string& flightNumber, const std::string& airline,
               const DateTime& departureDateTime, const DateTime& arrivalDateTime,
               double price, FlightStatus status);

        int getFlightId() const;
        const std::string& getFlightNumber() const;
        const std::string& getAirline() const;
        const DateTime& getDepartureDateTime() const;
        const DateTime& getArrivalDateTime() const;
        double getPrice() const;
        FlightStatus getStatus() const;

        bool isSeatAvailable(const std::string& seat) const;
        void changeSchedule(const DateTime& departure, const DateTime& arrival);

    private:
        int flightId;
        std::string flightNumber;
        std::string airline;
        DateTime departureDateTime;
        DateTime arrivalDateTime;
        double price; 
        FlightStatus status; 
        //availableSeats is derived from the aircraft's capacity  and the active reservations
};

#endif