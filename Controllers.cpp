#include "Controllers.h"
#include <ctime>
#include <random>
#include <sstream>
#include <iomanip>

namespace {
std::string nowTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}
} // namespace

AuthController::AuthController(DatabaseManager& db) : db_(db) {}

std::unique_ptr<User> AuthController::login(const std::string& username, const std::string& password) {
    if (username.empty() || password.empty()) {
        return nullptr;
    }
    return db_.authenticate(username, password);
}

std::optional<Promotion> AuthController::checkMonthlyPromotion(const std::string& yearMonth,
                                                               const std::string& date) {
    return db_.checkAndConsumeMonthlyPromo(yearMonth, date);
}

FlightSearchController::FlightSearchController(DatabaseManager& db) : db_(db) {}

std::vector<Flight> FlightSearchController::search(const std::string& origin,
                                                   const std::string& destination,
                                                   const std::string& date,
                                                   const std::string& airline) {
    return db_.searchFlights(origin, destination, date, airline);
}

std::vector<Flight> FlightSearchController::listAll() {
    return db_.getAllFlights();
}

PaymentController::PaymentController(DatabaseManager& db) : db_(db) {}

OperationResult PaymentController::processSimulatedPayment(int reservationId,
                                                           const std::string& method,
                                                           const std::string& accountNumber,
                                                           double amount) {
    if (amount <= 0.0) {
        return {false, "Payment amount must be greater than zero."};
    }
    if (accountNumber.size() < 4) {
        return {false, "Please provide at least 4 characters for the simulated account/card."};
    }

    std::string last4 = accountNumber.substr(accountNumber.size() - 4);
    PaymentRecord rec;
    rec.reservationId = reservationId;
    rec.method = method.empty() ? "Simulated Card" : method;
    rec.maskedAccount = "****" + last4;
    rec.amount = amount;
    rec.status = "Approved";
    rec.timestamp = nowTimestamp();

    int id = db_.recordPayment(rec);
    if (id <= 0) {
        return {false, "Failed to record payment in database."};
    }
    return {true, "Payment approved (" + rec.maskedAccount + ")."};
}

std::vector<PaymentRecord> PaymentController::getPayments(int reservationId) {
    return db_.getPaymentsForReservation(reservationId);
}

BookingController::BookingController(DatabaseManager& db, PaymentController& paymentCtrl)
    : db_(db), paymentCtrl_(paymentCtrl) {}

std::string BookingController::generateConfirmationCode() const {
    static const char chars[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, sizeof(chars) - 2);

    std::string code = "FLT-";
    for (int i = 0; i < 6; ++i) {
        code.push_back(chars[dist(gen)]);
    }
    return code;
}

BookingController::BookingOutcome BookingController::createBooking(int customerId,
                                                                   int flightId,
                                                                   int seats,
                                                                   const std::string& paymentMethod,
                                                                   const std::string& accountNumber) {
    if (customerId <= 0) {
        return {false, "A valid customer profile is required to book a flight.", -1, ""};
    }
    if (seats <= 0) {
        return {false, "Seat count must be at least 1.", -1, ""};
    }

    auto flightOpt = db_.getFlightById(flightId);
    if (!flightOpt.has_value()) {
        return {false, "Selected flight does not exist.", -1, ""};
    }
    const Flight& flight = flightOpt.value();
    if (flight.availableSeats < seats) {
        return {false, "Not enough available seats on flight " + flight.flightNumber + ".", -1, ""};
    }

    if (!db_.adjustAvailableSeats(flightId, -seats)) {
        return {false, "Could not reserve seats due to capacity update.", -1, ""};
    }

    Reservation res;
    res.confirmationCode = generateConfirmationCode();
    res.customerId = customerId;
    res.flightId = flightId;
    res.seatsBooked = seats;
    res.totalAmount = flight.price * seats;
    res.status = ReservationStatus::Confirmed;
    res.createdAt = nowTimestamp();

    int resId = db_.createReservation(res);
    if (resId <= 0) {
        db_.adjustAvailableSeats(flightId, seats);
        return {false, "Failed to save reservation.", -1, ""};
    }

    auto payRes = paymentCtrl_.processSimulatedPayment(resId, paymentMethod, accountNumber, res.totalAmount);
    if (!payRes.success) {
        db_.cancelReservation(resId);
        db_.adjustAvailableSeats(flightId, seats);
        return {false, "Booking rolled back: " + payRes.message, -1, ""};
    }

    return {true, "Booking confirmed! Ref: " + res.confirmationCode, resId, res.confirmationCode};
}

OperationResult BookingController::modifyBookingSeats(int reservationId, int newSeats) {
    if (newSeats <= 0) {
        return {false, "Seat count must be at least 1."};
    }
    auto resOpt = db_.getReservationById(reservationId);
    if (!resOpt.has_value()) {
        return {false, "Reservation not found."};
    }
    const Reservation& res = resOpt.value();
    if (res.status == ReservationStatus::Cancelled) {
        return {false, "Cancelled reservations cannot be modified."};
    }

    auto flightOpt = db_.getFlightById(res.flightId);
    if (!flightOpt.has_value()) {
        return {false, "Associated flight not found."};
    }

    int delta = newSeats - res.seatsBooked;
    if (delta > 0 && !db_.adjustAvailableSeats(res.flightId, -delta)) {
        return {false, "Not enough seats available for this modification."};
    }
    if (delta < 0) {
        db_.adjustAvailableSeats(res.flightId, -delta);
    }

    double newTotal = flightOpt->price * newSeats;
    if (!db_.modifyReservationSeats(reservationId, newSeats, newTotal)) {
        return {false, "Failed to update reservation."};
    }
    return {true, "Reservation updated successfully."};
}

OperationResult BookingController::cancelBooking(int reservationId) {
    auto resOpt = db_.getReservationById(reservationId);
    if (!resOpt.has_value()) {
        return {false, "Reservation not found."};
    }
    const Reservation& res = resOpt.value();
    if (res.status == ReservationStatus::Cancelled) {
        return {false, "Reservation is already cancelled."};
    }

    if (!db_.cancelReservation(reservationId)) {
        return {false, "Failed to cancel reservation."};
    }
    db_.adjustAvailableSeats(res.flightId, res.seatsBooked);
    return {true, "Reservation cancelled and seats released."};
}

std::vector<Reservation> BookingController::viewReservations(const User& currentUser) {
    if (currentUser.canManageAllBookings()) {
        return db_.getReservations(std::nullopt);
    }
    auto custOpt = db_.getCustomerByUserId(currentUser.id());
    if (custOpt.has_value()) {
        return db_.getReservations(custOpt->id);
    }
    return {};
}

CustomerController::CustomerController(DatabaseManager& db) : db_(db) {}

OperationResult CustomerController::registerCustomer(const CustomerProfile& profile,
                                                   const std::string& username,
                                                   const std::string& password) {
    if (profile.fullName.empty() || profile.email.empty() || profile.passportOrId.empty()) {
        return {false, "Name, email, and passport/ID are required."};
    }
    int id = db_.createCustomerProfile(profile, username, password);
    if (id <= 0) {
        return {false, "Could not create customer profile (username or record may already exist)."};
    }
    return {true, "Customer profile created."};
}

OperationResult CustomerController::updateProfile(const CustomerProfile& profile) {
    if (profile.id <= 0 || profile.fullName.empty() || profile.email.empty()) {
        return {false, "Invalid customer profile data."};
    }
    if (!db_.updateCustomerProfile(profile)) {
        return {false, "Failed to update customer profile."};
    }
    return {true, "Customer profile updated."};
}

std::vector<CustomerProfile> CustomerController::listCustomers() {
    return db_.getAllCustomers();
}

std::optional<CustomerProfile> CustomerController::getProfileForUser(const User& user) {
    return db_.getCustomerByUserId(user.id());
}

AdminFlightController::AdminFlightController(DatabaseManager& db) : db_(db) {}

bool AdminFlightController::validateFlight(const Flight& f, std::string& err) const {
    if (f.flightNumber.empty() || f.airline.empty() || f.origin.empty() || f.destination.empty()) {
        err = "Flight number, airline, origin, and destination are required.";
        return false;
    }
    if (f.totalSeats <= 0 || f.availableSeats < 0 || f.availableSeats > f.totalSeats) {
        err = "Seat counts must be valid (0 <= available <= total, total > 0).";
        return false;
    }
    if (f.price <= 0.0) {
        err = "Ticket price must be positive.";
        return false;
    }
    return true;
}

OperationResult AdminFlightController::addFlight(const Flight& flight, const User& actor) {
    if (!actor.canManageFlights()) {
        return {false, "Permission denied: Administrator role required."};
    }
    std::string err;
    if (!validateFlight(flight, err)) {
        return {false, err};
    }
    if (!db_.addFlight(flight)) {
        return {false, "Failed to add flight (check if flight number is duplicate)."};
    }
    return {true, "Flight " + flight.flightNumber + " added."};
}

OperationResult AdminFlightController::updateFlight(const Flight& flight, const User& actor) {
    if (!actor.canManageFlights()) {
        return {false, "Permission denied: Administrator role required."};
    }
    std::string err;
    if (!validateFlight(flight, err)) {
        return {false, err};
    }
    if (!db_.updateFlight(flight)) {
        return {false, "Failed to update flight."};
    }
    return {true, "Flight " + flight.flightNumber + " updated."};
}

OperationResult AdminFlightController::removeFlight(int flightId, const User& actor) {
    if (!actor.canManageFlights()) {
        return {false, "Permission denied: Administrator role required."};
    }
    if (!db_.deleteFlight(flightId)) {
        return {false, "Could not delete flight (it may have existing reservations)."};
    }
    return {true, "Flight removed."};
}
