#pragma once
#include "Domain.h"
#include <sqlite3.h>
#include <vector>
#include <optional>
#include <string>
#include <memory>

class DatabaseManager {
public:
    explicit DatabaseManager(const std::string& dbPath = "flight_reservation.db");
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool initialize();

    // Users & Customers
    std::unique_ptr<User> authenticate(const std::string& username, const std::string& password);
    int createCustomerProfile(const CustomerProfile& profile, const std::string& username = "", const std::string& password = "");
    bool updateCustomerProfile(const CustomerProfile& profile);
    std::vector<CustomerProfile> getAllCustomers();
    std::optional<CustomerProfile> getCustomerById(int id);
    std::optional<CustomerProfile> getCustomerByUserId(int userId);

    // Flights
    std::vector<Flight> searchFlights(const std::string& origin,
                                      const std::string& destination,
                                      const std::string& date,
                                      const std::string& airline);
    std::vector<Flight> getAllFlights();
    std::optional<Flight> getFlightById(int flightId);
    bool addFlight(const Flight& flight);
    bool updateFlight(const Flight& flight);
    bool deleteFlight(int flightId);
    bool adjustAvailableSeats(int flightId, int deltaSeats);

    // Reservations & Payments
    int createReservation(const Reservation& res);
    bool modifyReservationSeats(int reservationId, int newSeats, double newTotal);
    bool cancelReservation(int reservationId);
    std::vector<Reservation> getReservations(std::optional<int> customerId = std::nullopt);
    std::optional<Reservation> getReservationById(int reservationId);
    int recordPayment(const PaymentRecord& payment);
    std::vector<PaymentRecord> getPaymentsForReservation(int reservationId);

    // Monthly Promotions (shown once per calendar month on first open that month)
    std::optional<Promotion> checkAndConsumeMonthlyPromo(const std::string& currentYearMonth,
                                                        const std::string& currentDate);

private:
    bool executeSql(const std::string& sql);
    void seedDefaultData();

    sqlite3* db_ = nullptr;
    std::string dbPath_;
};
