#ifndef CUSTOMER_H
#define CUSTOMER_H

#include "User.h"

using namespace std;

class Customer : public User {
public:
    Customer(int userId, const string& name, const string& email,
             const string& passwordHash);

    string getRole() const override;
};

#endif
