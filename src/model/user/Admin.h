#ifndef ADMIN_H
#define ADMIN_H

#include "User.h"

using namespace std;

class Admin : public User {
public:
    Admin(int userId, const string& name, const string& email,
          const string& passwordHash);

    string getRole() const override;
};

#endif
