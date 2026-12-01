#include "User.h"

User::User(int userId, const string& name, const string& email,
           const string& passwordHash)
    : userId(userId),
      name(name),
      email(email),
      passwordHash(passwordHash) {}

int User::getUserId() const {
    return userId;
}

const string& User::getName() const {
    return name;
}

const string& User::getEmail() const {
    return email;
}

const string& User::getPasswordHash() const {
    return passwordHash;
}

void User::updateDetails(const string& name, const string& email) {
    this->name = name;
    this->email = email;
}