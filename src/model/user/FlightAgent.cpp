#include "FlightAgent.h"

FlightAgent::FlightAgent(int userId, const string& name,
                         const string& email,
                         const string& passwordHash)
    : User(userId, name, email, passwordHash) {}

string FlightAgent::getRole() const {
    return "FLIGHT_AGENT";
}