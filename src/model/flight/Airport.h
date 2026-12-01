#ifndef AIRPORT_H
#define AIRPORT_H

#include <string>

class Airport {
    private:
        int airportId;
        std::string airportCode;
        std::string airportName;
        std::string city;
        std::string country;
    
    public:
        Airport(int airportId, const std::string& airportCode, const std::string& airportName,
                const std::string& city, const std::string& country);
        
        int getAirportId() const;
        const std::string& getAirportCode() const;
        const std::string& getAirportName() const;
        const std::string& getCity() const;
        const std::string& getCountry() const;
};

#endif