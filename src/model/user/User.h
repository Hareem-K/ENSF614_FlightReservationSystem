#ifndef USER_H
#define USER_H

#include <string>
using namespace std;


class User {
public:
    User(int userId, const string& name, const string& email,
         const string& passwordHash);
    virtual ~User() = default;

    int getUserId() const;
    const string& getName() const;
    const string& getEmail() const;
    const string& getPasswordHash() const;

    virtual string getRole() const = 0;
    void updateDetails(const string& name, const string& email);

private:
    int userId;
    string name;
    string email;
    string passwordHash;
};

#endif
