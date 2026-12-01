#include "frs/controllers/Controllers.h"
#include "frs/infrastructure/PasswordHasher.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <random>
#include <sstream>
#include <unordered_set>

namespace frs {
namespace {

const User& authenticated(const Session& session) {
    if (!session.activeUser || session.activeUser->data().userId <= 0)
        throw AppError("Please sign in before using this feature.");
    return *session.activeUser;
}

const User& bookingUser(const Session& session) {
    const auto& user = authenticated(session);
    if (user.getRole() != Role::Customer && user.getRole() != Role::FlightAgent)
        throw AppError("This feature is available to customers and flight agents.");
    return user;
}

void administrator(const Session& session) {
    if (authenticated(session).getRole() != Role::Admin)
        throw AppError("Only an administrator can manage the flight catalogue.");
}

void agent(const Session& session) {
    if (authenticated(session).getRole() != Role::FlightAgent)
        throw AppError("Only a flight agent can perform this customer-management action.");
}

void positiveId(Id id, const char* name) {
    if (id <= 0) throw AppError(std::string("Choose a valid ") + name + ".");
}

void customerAccess(const User& user, Id customerId) {
    positiveId(customerId, "customer");
    if (user.getRole() != Role::FlightAgent &&
        (user.getRole() != Role::Customer || user.data().userId != customerId))
        throw AppError("You can access only your own customer and booking records.");
}

void promotionCustomer(const Session& session, Id customerId) {
    const auto& user = authenticated(session);
    if (user.getRole() != Role::Customer || user.data().userId != customerId)
        throw AppError("Monthly promotions are available only for the signed-in customer.");
}

std::string currentTime(const Clock& clock) {
    if (!clock) throw AppError("The application clock is unavailable.");
    auto now = clock();
    if (!validDateTime(now)) throw AppError("The application clock returned an invalid UTC timestamp.");
    return now;
}

Flight requireFlight(FlightRepository& flights, Id flightId) {
    positiveId(flightId, "flight");
    auto result = flights.findById(flightId);
    if (!result) throw AppError("The requested flight was not found.");
    return *result;
}

Reservation requireReservation(ReservationRepository& reservations, Id id, const User& user) {
    positiveId(id, "reservation");
    auto result = reservations.findById(id);
    if (!result) throw AppError("The requested reservation was not found.");
    customerAccess(user, result->data().customerId);
    return *result;
}

void futureScheduled(const Flight& flight, const std::string& now) {
    if (flight.data().status != FlightStatus::Scheduled ||
        flight.data().departureDateTime <= now)
        throw AppError("This action requires a scheduled flight whose departure is still in the future.");
}

void freeSeat(FlightRepository& flights, const Flight& flight,
              const std::string& seat, Id excludingReservation = 0) {
    if (!validSeat(seat, flight.data().capacity))
        throw AppError("Choose a numeric seat from 1 through the aircraft capacity, without leading zeros.");
    const auto occupied = flights.occupiedSeats(flight.data().flightId, excludingReservation);
    if (!flight.isSeatAvailable(seat, occupied))
        throw AppError("That seat has already been reserved. Please choose another seat.");
}

void customerDetails(const std::string& name, const std::string& email) {
    if (trim(name).empty()) throw AppError("A customer name is required.");
    if (!validEmail(trim(email))) throw AppError("Enter a valid email address.");
}

std::string paymentReference(Id paymentId) {
    std::random_device random;
    std::ostringstream out;
    out << "SIM-" << paymentId << '-' << std::hex << std::setfill('0');
    for (int i = 0; i < 4; ++i)
        out << std::setw(8) << static_cast<std::uint32_t>(random());
    return out.str();
}

Aircraft cleanAircraft(const Aircraft& value) {
    auto result = value;
    result.model = trim(result.model);
    result.registrationNumber = upper(trim(result.registrationNumber));
    if (result.model.empty()) throw AppError("An aircraft model is required.");
    if (result.registrationNumber.empty()) throw AppError("An aircraft registration number is required.");
    if (result.capacity <= 0) throw AppError("Aircraft capacity must be a positive whole number.");
    return result;
}

void aircraftRegistrationAvailable(const std::vector<Aircraft>& aircraft, const Aircraft& candidate) {
    for (const auto& other : aircraft)
        if (other.aircraftId != candidate.aircraftId &&
            upper(other.registrationNumber) == upper(candidate.registrationNumber))
            throw AppError("Another aircraft already uses that registration number.");
}

Route checkedRoute(const Route& value, FlightCatalogRepository& catalog) {
    positiveId(value.originAirportId, "origin airport");
    positiveId(value.destinationAirportId, "destination airport");
    if (value.originAirportId == value.destinationAirportId)
        throw AppError("The origin and destination airports must be different.");
    if (!std::isfinite(value.distanceKm) || value.distanceKm <= 0)
        throw AppError("Route distance must be a positive finite number.");
    if (value.estimatedDurationMinutes <= 0)
        throw AppError("Estimated duration must be a positive number of minutes.");
    const auto airports = catalog.listAirports();
    const auto exists = [&](Id id) {
        return std::any_of(airports.begin(), airports.end(),
                           [id](const Airport& a) { return a.airportId == id; });
    };
    if (!exists(value.originAirportId) || !exists(value.destinationAirportId))
        throw AppError("Both route airports must exist in the catalogue.");
    for (const auto& other : catalog.listRoutes())
        if (other.routeId != value.routeId &&
            other.originAirportId == value.originAirportId &&
            other.destinationAirportId == value.destinationAirportId)
            throw AppError("A route already exists for those origin and destination airports.");
    return value;
}

Flight checkedFlight(const Flight& value, FlightCatalogRepository& catalog) {
    auto data = value.data();
    data.flightNumber = upper(trim(data.flightNumber));
    data.airline = trim(data.airline);
    if (data.flightNumber.empty()) throw AppError("A flight number is required.");
    if (data.airline.empty()) throw AppError("An airline name is required.");
    if (!validDateTime(data.departureDateTime) || !validDateTime(data.arrivalDateTime) ||
        data.arrivalDateTime <= data.departureDateTime)
        throw AppError("Enter valid UTC departure and arrival times, with arrival after departure.");
    positiveId(data.routeId, "route");
    positiveId(data.aircraftId, "aircraft");
    const auto routes = catalog.listRoutes();
    if (std::none_of(routes.begin(), routes.end(),
                     [&](const Route& route) { return route.routeId == data.routeId; }))
        throw AppError("The selected route does not exist.");
    const auto aircraft = catalog.listAircraft();
    auto plane = std::find_if(aircraft.begin(), aircraft.end(),
                              [&](const Aircraft& item) { return item.aircraftId == data.aircraftId; });
    if (plane == aircraft.end()) throw AppError("The selected aircraft does not exist.");
    data.capacity = plane->capacity;
    // These values are populated again by the repository's joined read.
    data.availableSeats = 0;
    data.originCode.clear();
    data.destinationCode.clear();
    switch (data.status) {
        case FlightStatus::Scheduled:
        case FlightStatus::Departed:
        case FlightStatus::Completed:
        case FlightStatus::Cancelled:
        case FlightStatus::Archived: break;
        default: throw AppError("Choose a valid flight status.");
    }
    return Flight(std::move(data));
}

void statusTiming(const Flight& flight, const std::string& now) {
    const auto& data = flight.data();
    if (data.status == FlightStatus::Scheduled && data.departureDateTime <= now)
        throw AppError("A scheduled flight must depart in the future.");
    if (data.status == FlightStatus::Departed && data.departureDateTime > now)
        throw AppError("A future flight cannot be marked as departed.");
    if (data.status == FlightStatus::Completed && data.arrivalDateTime > now)
        throw AppError("A flight cannot be marked completed before its arrival time.");
    if (data.status == FlightStatus::Archived && data.arrivalDateTime > now)
        throw AppError("Only outdated flights can be archived.");
}

void archiveAllowed(const Flight& existing, const std::vector<Reservation>& active, bool referenced) {
    if (referenced && existing.data().status != FlightStatus::Completed &&
        existing.data().status != FlightStatus::Cancelled &&
        existing.data().status != FlightStatus::Archived)
        throw AppError("A flight with booking history must be completed or cancelled before archiving.");
    for (const auto& reservation : active) {
        if (reservation.data().status == ReservationStatus::Pending)
            throw AppError("Resolve pending reservations before archiving this flight.");
        if (existing.data().status != FlightStatus::Completed &&
            existing.data().status != FlightStatus::Archived)
            throw AppError("This flight still has active reservations and cannot be archived.");
    }
}

} // namespace

std::shared_ptr<User> LoginController::login(const std::string& email, const std::string& password) {
    session_.activeUser.reset();
    try {
        const auto normalized = trim(email);
        if (!validEmail(normalized) || password.empty())
            throw AppError("Invalid credentials.");
        auto user = users_.findByEmail(normalized);
        if (!user || user->data().userId <= 0 ||
            !PasswordHasher::verify(password, user->data().passwordHash))
            throw AppError("Invalid credentials.");
        session_.activeUser = user;
        return user;
    } catch (const std::exception&) {
        session_.activeUser.reset();
        throw AppError("Unable to sign in. Check your email and password.");
    }
}

void LoginController::logout() { session_.activeUser.reset(); }

std::vector<Flight> FlightSearchController::searchFlights(const FlightSearch& input) {
    bookingUser(session_);
    FlightSearch criteria = input;
    criteria.origin = upper(trim(criteria.origin));
    criteria.destination = upper(trim(criteria.destination));
    criteria.date = trim(criteria.date);
    criteria.airline = trim(criteria.airline);
    if (!criteria.date.empty() && !validDate(criteria.date))
        throw AppError("Enter the search date as YYYY-MM-DD.");
    if (!criteria.origin.empty() && criteria.origin == criteria.destination)
        throw AppError("Choose different origin and destination airports.");
    // Historical and sold-out schedules are available through viewSchedules().
    criteria.availableOnly = true;
    const auto now = currentTime(clock_);
    auto results = flights_.search(criteria);
    results.erase(std::remove_if(results.begin(), results.end(), [&](const Flight& flight) {
        const auto& data = flight.data();
        return data.status != FlightStatus::Scheduled || data.departureDateTime <= now ||
               data.availableSeats <= 0 ||
               (!criteria.origin.empty() && upper(data.originCode) != criteria.origin) ||
               (!criteria.destination.empty() && upper(data.destinationCode) != criteria.destination) ||
               (!criteria.date.empty() && data.departureDateTime.substr(0, 10) != criteria.date) ||
               (!criteria.airline.empty() && upper(data.airline).find(upper(criteria.airline)) == std::string::npos);
    }), results.end());
    return results;
}

Flight FlightSearchController::viewFlightDetails(Id id) {
    bookingUser(session_);
    return requireFlight(flights_, id);
}

std::vector<Flight> FlightSearchController::viewSchedules(const std::string& input) {
    bookingUser(session_);
    auto date = trim(input);
    if (!validDate(date)) throw AppError("Enter the schedule date as YYYY-MM-DD.");
    return flights_.findSchedules(date);
}

std::vector<Airport> FlightSearchController::listAirports() {
    bookingUser(session_);
    return catalog_.listAirports();
}

std::vector<std::string> FlightSearchController::availableSeats(Id flightId, Id excludingReservation) {
    const auto& user = bookingUser(session_);
    if (excludingReservation < 0) throw AppError("Choose a valid reservation.");
    if (excludingReservation != 0) {
        const auto reservation = requireReservation(reservations_, excludingReservation, user);
        if (reservation.data().status == ReservationStatus::Cancelled)
            throw AppError("A cancelled reservation cannot be modified.");
    }
    const auto flight = requireFlight(flights_, flightId);
    futureScheduled(flight, currentTime(clock_));
    const auto occupied = flights_.occupiedSeats(flightId, excludingReservation);
    const std::unordered_set<std::string> allocated(occupied.begin(), occupied.end());
    std::vector<std::string> result;
    for (std::int64_t seat = 1; seat <= flight.data().capacity; ++seat) {
        auto label = std::to_string(seat);
        if (allocated.find(label) == allocated.end()) result.push_back(std::move(label));
    }
    return result;
}

Reservation ReservationManagementController::createReservation(Id customerId, Id flightId,
                                                               const std::string& seat) {
    const auto& user = bookingUser(session_);
    customerAccess(user, customerId);
    Transaction transaction(transactions_);
    if (!users_.findCustomerById(customerId)) throw AppError("The customer account was not found.");
    const auto now = currentTime(clock_);
    const auto flight = requireFlight(flights_, flightId);
    futureScheduled(flight, now);
    freeSeat(flights_, flight, seat);
    ReservationData data;
    data.customerId = customerId;
    data.flightId = flightId;
    data.seatNumber = seat;
    data.status = ReservationStatus::Pending;
    data.totalAmount = flight.data().price;
    data.bookedAt = now;
    auto result = reservations_.save(Reservation(std::move(data)));
    transaction.commit();
    return result;
}

Reservation ReservationManagementController::modifyReservation(Id reservationId, Id newFlightId,
                                                               const std::string& newSeat) {
    const auto& user = bookingUser(session_);
    Transaction transaction(transactions_);
    auto reservation = requireReservation(reservations_, reservationId, user);
    if (reservation.data().status == ReservationStatus::Cancelled)
        throw AppError("A cancelled reservation cannot be modified.");
    const auto now = currentTime(clock_);
    futureScheduled(requireFlight(flights_, reservation.data().flightId), now);
    const auto flight = requireFlight(flights_, newFlightId);
    futureScheduled(flight, now);
    freeSeat(flights_, flight, newSeat, reservationId);
    const bool changedFlight = newFlightId != reservation.data().flightId;
    auto total = reservation.data().totalAmount;
    if (reservation.data().status == ReservationStatus::Confirmed) {
        if (changedFlight && flight.data().price != total)
            throw AppError("A paid booking can move only to a flight with the same fare.");
    } else if (changedFlight) {
        total = flight.data().price;
    }
    reservation.changeFlightAndSeat(flight, newSeat, total);
    auto result = reservations_.save(reservation);
    transaction.commit();
    return result;
}

void ReservationManagementController::cancelReservation(Id reservationId) {
    const auto& user = bookingUser(session_);
    Transaction transaction(transactions_);
    auto reservation = requireReservation(reservations_, reservationId, user);
    if (reservation.data().status != ReservationStatus::Cancelled) {
        // Unpaid holds remain cancellable after departure so they cannot block archiving.
        // Paid historical bookings keep their confirmation and payment history intact.
        if (reservation.data().status == ReservationStatus::Confirmed)
            futureScheduled(requireFlight(flights_, reservation.data().flightId), currentTime(clock_));
        reservation.cancel();
        reservations_.save(reservation);
    }
    transaction.commit();
}

std::vector<ReservationHistory> ReservationManagementController::getBookingHistory(std::optional<Id> customerId) {
    const auto& user = bookingUser(session_);
    if (user.getRole() == Role::Customer) {
        if (customerId) customerAccess(user, *customerId);
        customerId = user.data().userId;
    }
    if (customerId) {
        positiveId(*customerId, "customer");
        if (!users_.findCustomerById(*customerId)) throw AppError("The customer account was not found.");
    }
    auto results = reservations_.history(customerId);
    if (customerId) {
        results.erase(std::remove_if(results.begin(), results.end(), [&](const ReservationHistory& row) {
            return row.reservation.data().customerId != *customerId;
        }), results.end());
    }
    return results;
}

std::string ReservationManagementController::generateConfirmation(Id reservationId) {
    const auto& user = bookingUser(session_);
    const auto reservation = requireReservation(reservations_, reservationId, user);
    if (reservation.data().status != ReservationStatus::Confirmed)
        throw AppError("A booking confirmation is available after successful payment.");
    auto customer = users_.findCustomerById(reservation.data().customerId);
    if (!customer) throw AppError("The customer account was not found.");
    const auto flight = requireFlight(flights_, reservation.data().flightId);
    std::ostringstream out;
    out << "Booking confirmation #" << reservation.data().reservationId
        << "\nCustomer: " << customer->data().name
        << "\nEmail: " << customer->data().email
        << "\nFlight: " << flight.data().flightNumber << " (" << flight.data().airline << ')'
        << "\nRoute: " << flight.data().originCode << " to " << flight.data().destinationCode
        << "\nDeparture (UTC): " << flight.data().departureDateTime
        << "\nArrival (UTC): " << flight.data().arrivalDateTime
        << "\nSeat: " << reservation.data().seatNumber
        << "\nPaid: " << reservation.data().totalAmount.format()
        << "\nStatus: CONFIRMED";
    return out.str();
}

Payment PaymentController::simulatePayment(Id reservationId, const std::string& inputMethod, bool succeeds) {
    const auto& user = bookingUser(session_);
    const auto method = trim(inputMethod);
    if (method.empty()) throw AppError("Choose a payment method.");
    Transaction transaction(transactions_);
    const auto reservation = requireReservation(reservations_, reservationId, user);
    if (reservation.data().status != ReservationStatus::Pending)
        throw AppError("Only a pending reservation can be paid.");
    const auto now = currentTime(clock_);
    futureScheduled(requireFlight(flights_, reservation.data().flightId), now);
    auto existing = payments_.findByReservation(reservationId);
    Payment payment;
    if (existing) {
        if (existing->data().status == PaymentStatus::Successful)
            throw AppError("This reservation already has a successful payment.");
        payment = *existing;
        if (payment.data().status == PaymentStatus::Failed) {
            payment.beginRetry(reservation.data().totalAmount, method);
        } else {
            auto data = payment.data();
            data.amount = reservation.data().totalAmount;
            data.paymentMethod = method;
            data.paymentDate.reset();
            data.transactionReference.reset();
            payment = Payment(std::move(data));
        }
        // Persist FAILED -> PENDING before an outcome: the same row is reused.
        payment = payments_.save(payment);
    } else {
        PaymentData data;
        data.reservationId = reservationId;
        data.amount = reservation.data().totalAmount;
        data.paymentMethod = method;
        payment = payments_.save(Payment(std::move(data)));
    }
    if (succeeds) payment.markSuccessful(paymentReference(payment.data().paymentId), now);
    else payment.markFailed(now);
    payment = payments_.save(payment);
    const auto refreshed = reservations_.findById(reservationId);
    const auto expected = succeeds ? ReservationStatus::Confirmed : ReservationStatus::Pending;
    if (!refreshed || refreshed->data().status != expected)
        throw AppError("The payment and reservation states did not agree; the payment was rolled back.");
    // The successful-payment trigger owns confirmation. There is no second write.
    transaction.commit();
    return payment;
}

std::optional<Payment> PaymentController::viewPayment(Id reservationId) {
    const auto& user = bookingUser(session_);
    requireReservation(reservations_, reservationId, user);
    return payments_.findByReservation(reservationId);
}

Customer CustomerManagementController::createCustomer(const std::string& name, const std::string& email,
                                                     const std::string& password) {
    agent(session_);
    customerDetails(name, email);
    if (password.empty()) throw AppError("A password is required for the customer account.");
    const auto normalizedEmail = trim(email);
    if (users_.findByEmail(normalizedEmail)) throw AppError("That email address is already registered.");
    UserData data;
    data.name = trim(name);
    data.email = normalizedEmail;
    data.passwordHash = PasswordHasher::hash(password);
    const auto saved = users_.save(Customer(std::move(data)));
    if (!saved || saved->getRole() != Role::Customer)
        throw AppError("The customer account could not be saved.");
    return Customer(saved->data());
}

Customer CustomerManagementController::viewCustomer(Id customerId) {
    const auto& user = bookingUser(session_);
    customerAccess(user, customerId);
    auto customer = users_.findCustomerById(customerId);
    if (!customer) throw AppError("The customer account was not found.");
    return *customer;
}

Customer CustomerManagementController::updateCustomer(Id customerId, const std::string& name,
                                                     const std::string& email) {
    const auto& user = bookingUser(session_);
    customerAccess(user, customerId);
    customerDetails(name, email);
    auto customer = users_.findCustomerById(customerId);
    if (!customer) throw AppError("The customer account was not found.");
    const auto duplicate = users_.findByEmail(trim(email));
    if (duplicate && duplicate->data().userId != customerId)
        throw AppError("That email address is already registered.");
    Customer updated(customer->data());
    updated.updateDetails(trim(name), trim(email));
    auto saved = users_.save(updated);
    if (!saved || saved->getRole() != Role::Customer)
        throw AppError("The customer account could not be saved.");
    if (session_.activeUser->data().userId == customerId) session_.activeUser = saved;
    return Customer(saved->data());
}

std::vector<Customer> CustomerManagementController::listCustomers() {
    agent(session_);
    return users_.listCustomers();
}

Flight FlightManagementController::addFlight(const Flight& input) {
    administrator(session_);
    if (input.data().flightId != 0) throw AppError("A new flight must not already have an identifier.");
    Transaction transaction(transactions_);
    auto flight = checkedFlight(input, catalog_);
    if (flight.data().status != FlightStatus::Scheduled)
        throw AppError("A new flight must start as scheduled.");
    futureScheduled(flight, currentTime(clock_));
    auto result = flights_.save(flight);
    transaction.commit();
    return result;
}

Flight FlightManagementController::updateFlight(const Flight& input) {
    administrator(session_);
    Transaction transaction(transactions_);
    const auto existing = requireFlight(flights_, input.data().flightId);
    if (existing.data().status == FlightStatus::Archived)
        throw AppError("Archived flights preserve history and cannot be edited.");
    auto flight = checkedFlight(input, catalog_);
    statusTiming(flight, currentTime(clock_));
    const auto active = reservations_.findActiveByFlight(existing.data().flightId);
    if (flight.data().status == FlightStatus::Cancelled && !active.empty())
        throw AppError("Ask a flight agent to cancel this flight's active reservations before cancelling the flight.");
    if (flight.data().status == FlightStatus::Archived)
        archiveAllowed(existing, active, reservations_.existsForFlight(existing.data().flightId));
    for (const auto& reservation : active)
        if (!validSeat(reservation.data().seatNumber, flight.data().capacity))
            throw AppError("The selected aircraft is too small for an existing reserved seat.");
    auto result = flights_.save(flight);
    transaction.commit();
    return result;
}

void FlightManagementController::removeFlight(Id flightId) {
    administrator(session_);
    Transaction transaction(transactions_);
    const auto flight = requireFlight(flights_, flightId);
    if (flight.data().arrivalDateTime > currentTime(clock_))
        throw AppError("Only outdated flights, whose arrival time has passed, can be removed.");
    const bool referenced = reservations_.existsForFlight(flightId);
    if (!referenced) {
        flights_.deleteUnreferenced(flightId);
    } else if (flight.data().status != FlightStatus::Archived) {
        archiveAllowed(flight, reservations_.findActiveByFlight(flightId), true);
        auto data = flight.data();
        data.status = FlightStatus::Archived;
        flights_.save(Flight(std::move(data)));
    }
    transaction.commit();
}

std::vector<Flight> FlightManagementController::listFlights() {
    administrator(session_);
    return flights_.listAll();
}

std::vector<Airport> FlightManagementController::listAirports() {
    administrator(session_);
    return catalog_.listAirports();
}

std::vector<Aircraft> FlightManagementController::listAircraft() {
    administrator(session_);
    return catalog_.listAircraft();
}

std::vector<Route> FlightManagementController::listRoutes() {
    administrator(session_);
    return catalog_.listRoutes();
}

Aircraft FlightManagementController::addAircraft(const Aircraft& input) {
    administrator(session_);
    if (input.aircraftId != 0) throw AppError("A new aircraft must not already have an identifier.");
    const auto aircraft = cleanAircraft(input);
    Transaction transaction(transactions_);
    aircraftRegistrationAvailable(catalog_.listAircraft(), aircraft);
    auto result = catalog_.saveAircraft(aircraft);
    transaction.commit();
    return result;
}

Aircraft FlightManagementController::updateAircraft(const Aircraft& input) {
    administrator(session_);
    positiveId(input.aircraftId, "aircraft");
    const auto aircraft = cleanAircraft(input);
    Transaction transaction(transactions_);
    const auto existing = catalog_.listAircraft();
    if (std::none_of(existing.begin(), existing.end(),
                     [&](const Aircraft& item) { return item.aircraftId == input.aircraftId; }))
        throw AppError("The requested aircraft was not found.");
    aircraftRegistrationAvailable(existing, aircraft);
    for (const auto& flight : flights_.listAll()) {
        if (flight.data().aircraftId != input.aircraftId) continue;
        for (const auto& reservation : reservations_.findActiveByFlight(flight.data().flightId))
            if (!validSeat(reservation.data().seatNumber, aircraft.capacity))
                throw AppError("The smaller capacity would invalidate an existing reserved seat.");
    }
    auto result = catalog_.saveAircraft(aircraft);
    transaction.commit();
    return result;
}

void FlightManagementController::removeAircraft(Id aircraftId) {
    administrator(session_);
    positiveId(aircraftId, "aircraft");
    Transaction transaction(transactions_);
    const auto aircraft = catalog_.listAircraft();
    if (std::none_of(aircraft.begin(), aircraft.end(),
                     [&](const Aircraft& item) { return item.aircraftId == aircraftId; }))
        throw AppError("The requested aircraft was not found.");
    for (const auto& flight : flights_.listAll())
        if (flight.data().aircraftId == aircraftId)
            throw AppError("This aircraft is referenced by a flight and cannot be removed.");
    catalog_.removeUnreferencedAircraft(aircraftId);
    transaction.commit();
}

Route FlightManagementController::addRoute(const Route& input) {
    administrator(session_);
    if (input.routeId != 0) throw AppError("A new route must not already have an identifier.");
    Transaction transaction(transactions_);
    auto route = checkedRoute(input, catalog_);
    auto result = catalog_.saveRoute(route);
    transaction.commit();
    return result;
}

Route FlightManagementController::updateRoute(const Route& input) {
    administrator(session_);
    positiveId(input.routeId, "route");
    Transaction transaction(transactions_);
    const auto routes = catalog_.listRoutes();
    if (std::none_of(routes.begin(), routes.end(),
                     [&](const Route& route) { return route.routeId == input.routeId; }))
        throw AppError("The requested route was not found.");
    auto route = checkedRoute(input, catalog_);
    auto result = catalog_.saveRoute(route);
    transaction.commit();
    return result;
}

void FlightManagementController::removeRoute(Id routeId) {
    administrator(session_);
    positiveId(routeId, "route");
    Transaction transaction(transactions_);
    const auto routes = catalog_.listRoutes();
    if (std::none_of(routes.begin(), routes.end(),
                     [&](const Route& route) { return route.routeId == routeId; }))
        throw AppError("The requested route was not found.");
    for (const auto& flight : flights_.listAll())
        if (flight.data().routeId == routeId)
            throw AppError("This route is referenced by a flight and cannot be removed.");
    catalog_.removeUnreferencedRoute(routeId);
    transaction.commit();
}

PromotionController::PromotionController(PromotionRepository& promotions, Session& session,
                                         Clock clock, std::function<std::size_t(std::size_t)> choose)
    : promotions_(promotions), session_(session), clock_(std::move(clock)), choose_(std::move(choose)) {
    if (!choose_) {
        choose_ = [engine = std::mt19937_64(std::random_device{}())](std::size_t size) mutable {
            if (size == 0) throw AppError("No eligible promotion is available.");
            return std::uniform_int_distribution<std::size_t>(0, size - 1)(engine);
        };
    }
}

std::optional<Promotion> PromotionController::getMonthlyPromotion(Id customerId) {
    promotionCustomer(session_, customerId);
    const auto now = currentTime(clock_);
    const auto date = now.substr(0, 10);
    if (promotions_.findDisplay(customerId, now.substr(0, 7))) return std::nullopt;
    auto eligible = promotions_.findActive(date);
    eligible.erase(std::remove_if(eligible.begin(), eligible.end(), [&](const Promotion& promotion) {
        return !promotion.isActive(date);
    }), eligible.end());
    if (eligible.empty()) return std::nullopt;
    const auto index = choose_(eligible.size());
    if (index >= eligible.size()) throw AppError("The promotion selector returned an invalid result.");
    // Selection does not write history: the boundary calls recordShown after display.
    return eligible[index];
}

void PromotionController::recordShown(Id customerId, Id promotionId) {
    promotionCustomer(session_, customerId);
    positiveId(promotionId, "promotion");
    const auto now = currentTime(clock_);
    const auto month = now.substr(0, 7);
    auto existing = promotions_.findDisplay(customerId, month);
    if (existing) {
        if (existing->promotionId == promotionId) return;
        throw AppError("A promotion has already been displayed to this customer this UTC month.");
    }
    const auto date = now.substr(0, 10);
    const auto eligible = promotions_.findActive(date);
    if (std::none_of(eligible.begin(), eligible.end(), [&](const Promotion& promotion) {
            return promotion.promotionId == promotionId && promotion.isActive(date);
        }))
        throw AppError("The displayed promotion is no longer eligible on the current UTC date.");
    CustomerPromotion display;
    display.customerId = customerId;
    display.promotionId = promotionId;
    display.displayMonth = month;
    display.shownAt = now;
    promotions_.saveDisplay(display);
}

} // namespace frs
