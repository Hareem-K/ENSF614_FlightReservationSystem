#pragma once
#include <string>
#include <memory>
#include <stdexcept>

enum class UserRole {
    Customer,
    FlightAgent,
    SystemAdmin
};

enum class ReservationStatus {
    Confirmed,
    Modified,
    Cancelled
};

struct Flight {
    int id = 0;
    std::string flightNumber;
    std::string airline;
    std::string origin;
    std::string destination;
    std::string departureDate; // YYYY-MM-DD
    std::string departureTime; // HH:MM
    std::string arrivalTime;   // HH:MM
    std::string aircraft;
    int totalSeats = 0;
    int availableSeats = 0;
    double price = 0.0;
};

struct CustomerProfile {
    int id = 0;
    std::string fullName;
    std::string email;
    std::string phone;
    std::string passportOrId;
};

struct Reservation {
    int id = 0;
    std::string confirmationCode;
    int customerId = 0;
    int flightId = 0;
    std::string flightNumber;
    std::string passengerName;
    int seatsBooked = 1;
    double totalAmount = 0.0;
    ReservationStatus status = ReservationStatus::Confirmed;
    std::string createdAt;
};

struct PaymentRecord {
    int id = 0;
    int reservationId = 0;
    std::string method; // e.g., "Simulated Credit Card"
    std::string maskedAccount;
    double amount = 0.0;
    std::string status; // "Approved"
    std::string timestamp;
};

struct Promotion {
    int id = 0;
    std::string title;
    std::string description;
    double discountPercent = 0.0;
};

class User {
public:
    User(int id, std::string username, UserRole role)
        : id_(id), username_(std::move(username)), role_(role) {}
    virtual ~User() = default;

    int id() const { return id_; }
    const std::string& username() const { return username_; }
    UserRole role() const { return role_; }

    virtual std::string roleName() const = 0;
    virtual bool canManageFlights() const { return false; }
    virtual bool canManageAllBookings() const { return false; }

protected:
    int id_;
    std::string username_;
    UserRole role_;
};

class CustomerUser : public User {
public:
    CustomerUser(int id, std::string username, int profileId)
        : User(id, std::move(username), UserRole::Customer), profileId_(profileId) {}

    int profileId() const { return profileId_; }
    std::string roleName() const override { return "Customer"; }

private:
    int profileId_;
};

class FlightAgentUser : public User {
public:
    FlightAgentUser(int id, std::string username)
        : User(id, std::move(username), UserRole::FlightAgent) {}

    std::string roleName() const override { return "Flight Agent"; }
    bool canManageAllBookings() const override { return true; }
};

class SystemAdminUser : public User {
public:
    SystemAdminUser(int id, std::string username)
        : User(id, std::move(username), UserRole::SystemAdmin) {}

    std::string roleName() const override { return "System Administrator"; }
    bool canManageFlights() const override { return true; }
    bool canManageAllBookings() const override { return true; }
};
