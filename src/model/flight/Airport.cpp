#include "Airport.h"

Airport::Airport(int airportId, const std::string& airportCode, const std::string& airportName,
                 const std::string& city, const std::string& country)
    : airportId(airportId), airportCode(airportCode), airportName(airportName), city(city), country(country) {}

int Airport::getAirportId() const {
    return airportId;
}

const std::string& Airport::getAirportCode() const {
    return airportCode;
}

const std::string& Airport::getAirportName() const {
    return airportName;
}

const std::string& Airport::getCity() const {
    return city;
}

const std::string& Airport::getCountry() const {
    return country;
}
