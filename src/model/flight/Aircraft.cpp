#include "Aircraft.h"

using namespace std;

Aircraft::Aircraft(int id, const string& model, int capacity, const string& registrationNumber)
    : aircraftId(id), model(model), capacity(capacity), registrationNumber(registrationNumber) {}

int Aircraft::getId() const {
    return aircraftId;
}

int Aircraft::getCapacity() const {
    return capacity;
}

const string& Aircraft::getModel() const {
    return model;
}

const string& Aircraft::getRegistrationNumber() const {
    return registrationNumber;
}