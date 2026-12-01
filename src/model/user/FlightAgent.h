#ifndef FLIGHTAGENT_H
#define FLIGHTAGENT_H

#include "User.h"

using namespace std;


class FlightAgent : public User {
public:
    FlightAgent(int userId, const string& name, const string& email,
                const string& passwordHash);

    string getRole() const override;
};
#endif