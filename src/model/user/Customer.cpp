#include "Customer.h"

Customer::Customer(int userId, const string& name, const string& email,
                   const string& passwordHash)
    : User(userId, name, email, passwordHash) {}

string Customer::getRole() const {
    return "CUSTOMER";
}
