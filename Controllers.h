#pragma once
#include "DatabaseManager.h"
#include <string>
#include <vector>
#include <optional>
#include <memory>

struct OperationResult {
    bool success = false;
    std::string message;
};

class AuthController {
public:
    explicit AuthController(DatabaseManager& db);
    std::unique_ptr<User> login(const std::string& username, const std::string& password);
    std::optional<Promotion> checkMonthlyPromotion(const std::string& yearMonth, const std::string& date);

private:
    DatabaseManager& db_;
};

class FlightSearchController {
public:
    explicit FlightSearchController(DatabaseManager& db);
    std::vector<Flight> search(const std::string& origin,
                               const std::string& destination,
                               const std::string& date,
                               const std::string& airline);
    std::vector<Flight> listAll();

private:
    DatabaseManager& db_;
};

class PaymentController {
public:
    explicit PaymentController(DatabaseManager& db);
    OperationResult processSimulatedPayment(int reservationId,
                                            const std::string& method,
                                            const std::string& accountNumber,
                                            double amount);
    std::vector<PaymentRecord> getPayments(int reservationId);

private:
    DatabaseManager& db_;
};

class BookingController {
public:
    BookingController(DatabaseManager& db, PaymentController& paymentCtrl);

    struct BookingOutcome {
        bool success = false;
        std::string message;
        int reservationId = -1;
        std::string confirmationCode;
    };

    BookingOutcome createBooking(int customerId,
                                 int flightId,
                                 int seats,
                                 const std::string& paymentMethod,
                                 const std::string& accountNumber);

    OperationResult modifyBookingSeats(int reservationId, int newSeats);
    OperationResult cancelBooking(int reservationId);
    std::vector<Reservation> viewReservations(const User& currentUser);

private:
    std::string generateConfirmationCode() const;
    DatabaseManager& db_;
    PaymentController& paymentCtrl_;
};

class CustomerController {
public:
    explicit CustomerController(DatabaseManager& db);
    OperationResult registerCustomer(const CustomerProfile& profile,
                                     const std::string& username = "",
                                     const std::string& password = "");
    OperationResult updateProfile(const CustomerProfile& profile);
    std::vector<CustomerProfile> listCustomers();
    std::optional<CustomerProfile> getProfileForUser(const User& user);

private:
    DatabaseManager& db_;
};

class AdminFlightController {
public:
    explicit AdminFlightController(DatabaseManager& db);
    OperationResult addFlight(const Flight& flight, const User& actor);
    OperationResult updateFlight(const Flight& flight, const User& actor);
    OperationResult removeFlight(int flightId, const User& actor);

private:
    bool validateFlight(const Flight& f, std::string& err) const;
    DatabaseManager& db_;
};
