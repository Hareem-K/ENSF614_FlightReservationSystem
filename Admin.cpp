#include "Admin.h"

Admin::Admin(int userId, const string& name, const string& email,
             const string& passwordHash)
    : User(userId, name, email, passwordHash) {}

string Admin::getRole() const {
    return "ADMIN";
}
