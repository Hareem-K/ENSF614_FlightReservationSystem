#ifndef AIRCRAFT_H
#define AIRCRAFT_H

using namespace std;
#include <string>

class Aircraft {
    private:
        int aircraftId;
        string model;
        int capacity;
        string registrationNumber;
    
    public:
        Aircraft(int id, const string& model, int capacity, const string& registrationNumber);
        int getId() const;
        int getCapacity() const;
        const string& getModel() const;
        const string& getRegistrationNumber() const;
};

#endif