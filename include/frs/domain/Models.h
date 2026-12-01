#pragma once
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace frs {
using Id = std::int64_t;
class AppError : public std::runtime_error { public: using std::runtime_error::runtime_error; };
enum class Role { Customer, FlightAgent, Admin };
enum class FlightStatus { Scheduled, Departed, Completed, Cancelled, Archived };
enum class ReservationStatus { Pending, Confirmed, Cancelled };
enum class PaymentStatus { Pending, Successful, Failed };
std::string toString(Role);
std::string toString(FlightStatus);
std::string toString(ReservationStatus);
std::string toString(PaymentStatus);
Role roleFromString(const std::string&);
FlightStatus flightStatusFromString(const std::string&);
ReservationStatus reservationStatusFromString(const std::string&);
PaymentStatus paymentStatusFromString(const std::string&);

class Money {
    std::int64_t cents_ = 0;
public:
    Money() = default;
    explicit Money(std::int64_t cents);
    static Money parse(const std::string& decimal);
    std::int64_t cents() const { return cents_; }
    std::string decimal() const;
    std::string format() const { return "CAD " + decimal(); }
    bool operator==(Money other) const { return cents_ == other.cents_; }
    bool operator!=(Money other) const { return !(*this == other); }
};

struct UserData { Id userId=0; std::string name, email, passwordHash; };
class User {
    UserData data_;
public:
    explicit User(UserData data): data_(std::move(data)) {}
    virtual ~User()=default;
    virtual Role getRole() const=0;
    const UserData& data() const { return data_; }
    void updateDetails(const std::string& name,const std::string& email);
};
class Customer final : public User { public: using User::User; Role getRole() const override { return Role::Customer; } };
class FlightAgent final : public User { public: using User::User; Role getRole() const override { return Role::FlightAgent; } };
class Admin final : public User { public: using User::User; Role getRole() const override { return Role::Admin; } };

struct Airport { Id airportId=0; std::string airportCode,airportName,city,country; };
struct Aircraft { Id aircraftId=0; std::string model; int capacity=0; std::string registrationNumber; };
struct Route { Id routeId=0,originAirportId=0,destinationAirportId=0; double distanceKm=0; int estimatedDurationMinutes=0; std::string originCode,destinationCode; };

struct FlightData {
    Id flightId=0; std::string flightNumber,airline; Id routeId=0,aircraftId=0;
    std::string departureDateTime,arrivalDateTime; Money price;
    FlightStatus status=FlightStatus::Scheduled;
    // Derived/read-only joined values. Repositories never persist these counters.
    int availableSeats=0,capacity=0; std::string originCode,destinationCode;
};
class Flight {
    FlightData data_;
public:
    explicit Flight(FlightData data={}): data_(std::move(data)) {}
    const FlightData& data() const { return data_; }
    void changeSchedule(const std::string& departure,const std::string& arrival);
    bool isSeatAvailable(const std::string& seat,const std::vector<std::string>& occupied) const;
};
struct ReservationData {
    Id reservationId=0,customerId=0,flightId=0; std::string seatNumber;
    ReservationStatus status=ReservationStatus::Pending; Money totalAmount; std::string bookedAt;
};
class Reservation {
    ReservationData data_;
public:
    explicit Reservation(ReservationData data={}): data_(std::move(data)) {}
    const ReservationData& data() const { return data_; }
    void confirm();
    void cancel();
    void changeFlightAndSeat(const Flight& flight,const std::string& seat,Money newTotal);
};
struct PaymentData {
    Id paymentId=0,reservationId=0; std::optional<std::string> paymentDate;
    Money amount; std::string paymentMethod; PaymentStatus status=PaymentStatus::Pending;
    std::optional<std::string> transactionReference;
};
class Payment {
    PaymentData data_;
public:
    explicit Payment(PaymentData data={}): data_(std::move(data)) {}
    const PaymentData& data() const { return data_; }
    void beginRetry(Money amount,const std::string& method);
    void markSuccessful(const std::string& reference,const std::string& at);
    void markFailed(const std::string& at);
};
struct Promotion {
    Id promotionId=0; std::string title,description; int discountBasisPoints=0;
    std::string startDate,endDate;
    bool isActive(const std::string& date) const { return date>=startDate && date<=endDate; }
};
struct CustomerPromotion { Id customerPromotionId=0,customerId=0,promotionId=0; std::string displayMonth,shownAt; };
struct FlightSearch { std::string origin,destination,date,airline; bool availableOnly=true; };
struct ReservationHistory { Reservation reservation; std::string customerName,customerEmail; Flight flight; std::optional<Payment> payment; };

std::string trim(std::string);
std::string upper(std::string);
std::string utcNow();
bool validDate(const std::string&);
bool validDateTime(const std::string&);
bool validEmail(const std::string&);
bool validSeat(const std::string&,int capacity);
} // namespace frs
