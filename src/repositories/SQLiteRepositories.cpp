#include "frs/repositories/SQLiteRepositories.h"
#include <limits>
#include <utility>

namespace frs {
namespace {
const std::string userColumns = "user_id,name,email,password_hash,role";
const std::string flightColumns =
    "f.flight_id,f.flight_number,f.airline,f.route_id,f.aircraft_id,"
    "f.departure_at,f.arrival_at,f.price_cents,f.status,"
    "av.available_seats,av.capacity,av.origin_code,av.destination_code";
const std::string flightFrom =
    " FROM flights f JOIN flight_availability av ON av.flight_id=f.flight_id";
const std::string reservationColumns =
    "r.reservation_id,r.customer_id,r.flight_id,r.seat_number,r.status,r.total_amount_cents,r.booked_at";
const std::string paymentColumns =
    "p.payment_id,p.reservation_id,p.payment_date,p.amount_cents,p.payment_method,p.status,p.transaction_reference";
const std::string routeColumns =
    "r.route_id,r.origin_airport_id,r.destination_airport_id,r.distance_km,"
    "r.estimated_duration_minutes,o.airport_code,d.airport_code";
const std::string routeFrom =
    " FROM routes r JOIN airports o ON o.airport_id=r.origin_airport_id"
    " JOIN airports d ON d.airport_id=r.destination_airport_id";

int asInt(Id value, const char* field) {
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw AppError(std::string("Database value is outside the supported range: ") + field);
    return static_cast<int>(value);
}
void requireOneChange(Database& db, const char* entity) {
    if (db.changes() != 1)
        throw AppError(std::string(entity) + " no longer exists. Refresh the screen and try again.");
}
void requireNonnegativeId(Id id) {
    if (id < 0) throw AppError("Entity IDs cannot be negative");
}

std::shared_ptr<User> readUser(Statement& row, int at = 0) {
    UserData data{row.integer(at), row.text(at + 1), row.text(at + 2), row.text(at + 3)};
    switch (roleFromString(row.text(at + 4))) {
    case Role::Customer: return std::make_shared<Customer>(std::move(data));
    case Role::FlightAgent: return std::make_shared<FlightAgent>(std::move(data));
    case Role::Admin: return std::make_shared<Admin>(std::move(data));
    }
    throw AppError("Unsupported user role stored in the database");
}
Flight readFlight(Statement& row, int at = 0) {
    FlightData data;
    data.flightId = row.integer(at);
    data.flightNumber = row.text(at + 1);
    data.airline = row.text(at + 2);
    data.routeId = row.integer(at + 3);
    data.aircraftId = row.integer(at + 4);
    data.departureDateTime = row.text(at + 5);
    data.arrivalDateTime = row.text(at + 6);
    data.price = Money(row.integer(at + 7));
    data.status = flightStatusFromString(row.text(at + 8));
    data.availableSeats = asInt(row.integer(at + 9), "available seats");
    data.capacity = asInt(row.integer(at + 10), "aircraft capacity");
    data.originCode = row.text(at + 11);
    data.destinationCode = row.text(at + 12);
    return Flight(std::move(data));
}
Reservation readReservation(Statement& row, int at = 0) {
    ReservationData data;
    data.reservationId = row.integer(at);
    data.customerId = row.integer(at + 1);
    data.flightId = row.integer(at + 2);
    data.seatNumber = row.text(at + 3);
    data.status = reservationStatusFromString(row.text(at + 4));
    data.totalAmount = Money(row.integer(at + 5));
    data.bookedAt = row.text(at + 6);
    return Reservation(std::move(data));
}
Payment readPayment(Statement& row, int at = 0) {
    PaymentData data;
    data.paymentId = row.integer(at);
    data.reservationId = row.integer(at + 1);
    data.paymentDate = row.optionalText(at + 2);
    data.amount = Money(row.integer(at + 3));
    data.paymentMethod = row.text(at + 4);
    data.status = paymentStatusFromString(row.text(at + 5));
    data.transactionReference = row.optionalText(at + 6);
    return Payment(std::move(data));
}
Route readRoute(Statement& row) {
    Route route;
    route.routeId = row.integer(0);
    route.originAirportId = row.integer(1);
    route.destinationAirportId = row.integer(2);
    route.distanceKm = row.real(3);
    route.estimatedDurationMinutes = asInt(row.integer(4), "estimated flight duration");
    route.originCode = row.text(5);
    route.destinationCode = row.text(6);
    return route;
}
Aircraft readAircraft(Statement& row) {
    return Aircraft{row.integer(0), row.text(1), asInt(row.integer(2), "aircraft capacity"), row.text(3)};
}
CustomerPromotion readDisplay(Statement& row) {
    return CustomerPromotion{row.integer(0), row.integer(1), row.integer(2), row.text(3), row.text(4)};
}
} // namespace

std::shared_ptr<User> SQLiteUserRepository::findByEmail(const std::string& email) {
    auto query = db_.prepare("SELECT " + userColumns + " FROM users WHERE email=? COLLATE NOCASE");
    query.bind(1, email);
    return query.step() ? readUser(query) : nullptr;
}
std::shared_ptr<User> SQLiteUserRepository::findById(Id id) {
    auto query = db_.prepare("SELECT " + userColumns + " FROM users WHERE user_id=?");
    query.bind(1, id);
    return query.step() ? readUser(query) : nullptr;
}
std::shared_ptr<Customer> SQLiteUserRepository::findCustomerById(Id id) {
    return std::dynamic_pointer_cast<Customer>(findById(id));
}
std::vector<Customer> SQLiteUserRepository::listCustomers() {
    auto query = db_.prepare("SELECT " + userColumns + " FROM users WHERE role='CUSTOMER' ORDER BY name COLLATE NOCASE,user_id");
    std::vector<Customer> result;
    while (query.step()) {
        auto customer = std::dynamic_pointer_cast<Customer>(readUser(query));
        if (!customer) throw AppError("Customer query returned an unexpected user role");
        result.push_back(*customer);
    }
    return result;
}
std::shared_ptr<User> SQLiteUserRepository::save(const User& user) {
    const auto& data = user.data();
    requireNonnegativeId(data.userId);
    Id id = data.userId;
    if (id == 0) {
        auto command = db_.prepare("INSERT INTO users(name,email,password_hash,role) VALUES(?,?,?,?)");
        command.bind(1, data.name).bind(2, data.email).bind(3, data.passwordHash).bind(4, toString(user.getRole())).run();
        id = db_.lastInsertId();
    } else {
        auto command = db_.prepare("UPDATE users SET name=?,email=?,password_hash=?,role=? WHERE user_id=?");
        command.bind(1, data.name).bind(2, data.email).bind(3, data.passwordHash).bind(4, toString(user.getRole())).bind(5, id).run();
        requireOneChange(db_, "User");
    }
    auto saved = findById(id);
    if (!saved) throw AppError("Saved user could not be read back");
    return saved;
}

std::vector<Flight> SQLiteFlightRepository::search(const FlightSearch& filters) {
    auto query = db_.prepare("SELECT " + flightColumns + flightFrom +
        " WHERE (?1='' OR av.origin_code=?1 COLLATE NOCASE)"
        " AND (?2='' OR av.destination_code=?2 COLLATE NOCASE)"
        " AND (?3='' OR substr(f.departure_at,1,10)=?3)"
        " AND (?4='' OR instr(lower(f.airline),lower(?4))>0)"
        " AND (?5=0 OR (f.status='SCHEDULED' AND av.available_seats>0))"
        " ORDER BY f.departure_at,f.flight_number,f.flight_id");
    query.bind(1, filters.origin).bind(2, filters.destination).bind(3, filters.date)
        .bind(4, filters.airline).bind(5, filters.availableOnly ? 1 : 0);
    std::vector<Flight> result;
    while (query.step()) result.push_back(readFlight(query));
    return result;
}
std::optional<Flight> SQLiteFlightRepository::findById(Id id) {
    auto query = db_.prepare("SELECT " + flightColumns + flightFrom + " WHERE f.flight_id=?");
    query.bind(1, id);
    return query.step() ? std::optional<Flight>(readFlight(query)) : std::nullopt;
}
std::vector<Flight> SQLiteFlightRepository::findSchedules(const std::string& date) {
    auto query = db_.prepare("SELECT " + flightColumns + flightFrom +
        " WHERE (?1='' OR substr(f.departure_at,1,10)=?1) ORDER BY f.departure_at,f.flight_number,f.flight_id");
    query.bind(1, date);
    std::vector<Flight> result;
    while (query.step()) result.push_back(readFlight(query));
    return result;
}
std::vector<Flight> SQLiteFlightRepository::listAll() {
    auto query = db_.prepare("SELECT " + flightColumns + flightFrom + " ORDER BY f.departure_at,f.flight_id");
    std::vector<Flight> result;
    while (query.step()) result.push_back(readFlight(query));
    return result;
}
Flight SQLiteFlightRepository::save(const Flight& flight) {
    const auto& data = flight.data();
    requireNonnegativeId(data.flightId);
    Id id = data.flightId;
    const std::string sql = id == 0
        ? "INSERT INTO flights(flight_number,airline,route_id,aircraft_id,departure_at,arrival_at,price_cents,status) VALUES(?,?,?,?,?,?,?,?)"
        : "UPDATE flights SET flight_number=?,airline=?,route_id=?,aircraft_id=?,departure_at=?,arrival_at=?,price_cents=?,status=? WHERE flight_id=?";
    auto command = db_.prepare(sql);
    command.bind(1, data.flightNumber).bind(2, data.airline).bind(3, data.routeId).bind(4, data.aircraftId)
        .bind(5, data.departureDateTime).bind(6, data.arrivalDateTime).bind(7, data.price.cents())
        .bind(8, toString(data.status));
    if (id != 0) command.bind(9, id);
    command.run();
    if (id == 0) id = db_.lastInsertId();
    else requireOneChange(db_, "Flight");
    auto saved = findById(id);
    if (!saved) throw AppError("Saved flight could not be read back");
    return *saved;
}
void SQLiteFlightRepository::deleteUnreferenced(Id id) {
    auto references = db_.prepare("SELECT 1 FROM reservations WHERE flight_id=? LIMIT 1");
    references.bind(1, id);
    if (references.step()) throw AppError("This flight has booking history and must be archived instead of deleted");
    auto command = db_.prepare("DELETE FROM flights WHERE flight_id=?");
    command.bind(1, id).run();
    requireOneChange(db_, "Flight");
}
std::vector<std::string> SQLiteFlightRepository::occupiedSeats(Id flightId, Id excludingReservation) {
    auto query = db_.prepare("SELECT seat_number FROM reservations WHERE flight_id=?"
        " AND status IN ('PENDING','CONFIRMED') AND reservation_id<>?"
        " ORDER BY CAST(seat_number AS INTEGER)");
    query.bind(1, flightId).bind(2, excludingReservation);
    std::vector<std::string> result;
    while (query.step()) result.push_back(query.text(0));
    return result;
}

std::optional<Reservation> SQLiteReservationRepository::findById(Id id) {
    auto query = db_.prepare("SELECT " + reservationColumns + " FROM reservations r WHERE r.reservation_id=?");
    query.bind(1, id);
    return query.step() ? std::optional<Reservation>(readReservation(query)) : std::nullopt;
}
std::vector<Reservation> SQLiteReservationRepository::findByCustomer(Id id) {
    auto query = db_.prepare("SELECT " + reservationColumns +
        " FROM reservations r WHERE r.customer_id=? ORDER BY r.booked_at DESC,r.reservation_id DESC");
    query.bind(1, id);
    std::vector<Reservation> result;
    while (query.step()) result.push_back(readReservation(query));
    return result;
}
std::vector<Reservation> SQLiteReservationRepository::findActiveByFlight(Id id) {
    auto query = db_.prepare("SELECT " + reservationColumns +
        " FROM reservations r WHERE r.flight_id=? AND r.status IN ('PENDING','CONFIRMED')"
        " ORDER BY CAST(r.seat_number AS INTEGER)");
    query.bind(1, id);
    std::vector<Reservation> result;
    while (query.step()) result.push_back(readReservation(query));
    return result;
}
bool SQLiteReservationRepository::existsForFlight(Id id) {
    auto query = db_.prepare("SELECT 1 FROM reservations WHERE flight_id=? LIMIT 1");
    query.bind(1, id);
    return query.step();
}
Reservation SQLiteReservationRepository::save(const Reservation& reservation) {
    const auto& data = reservation.data();
    requireNonnegativeId(data.reservationId);
    Id id = data.reservationId;
    const std::string sql = id == 0
        ? "INSERT INTO reservations(customer_id,flight_id,seat_number,status,total_amount_cents,booked_at) VALUES(?,?,?,?,?,COALESCE(NULLIF(?,''),CURRENT_TIMESTAMP))"
        : "UPDATE reservations SET customer_id=?,flight_id=?,seat_number=?,status=?,total_amount_cents=?,booked_at=? WHERE reservation_id=?";
    auto command = db_.prepare(sql);
    command.bind(1, data.customerId).bind(2, data.flightId).bind(3, data.seatNumber)
        .bind(4, toString(data.status)).bind(5, data.totalAmount.cents()).bind(6, data.bookedAt);
    if (id != 0) command.bind(7, id);
    command.run();
    if (id == 0) id = db_.lastInsertId();
    else requireOneChange(db_, "Reservation");
    auto saved = findById(id);
    if (!saved) throw AppError("Saved reservation could not be read back");
    return *saved;
}
std::vector<ReservationHistory> SQLiteReservationRepository::history(std::optional<Id> customerId) {
    // One hydrated query avoids per-row queries and preserves optional payments.
    auto query = db_.prepare("SELECT " + reservationColumns + ",u.name,u.email," + flightColumns + "," + paymentColumns +
        " FROM reservations r JOIN users u ON u.user_id=r.customer_id"
        " JOIN flights f ON f.flight_id=r.flight_id"
        " JOIN flight_availability av ON av.flight_id=f.flight_id"
        " LEFT JOIN payments p ON p.reservation_id=r.reservation_id"
        " WHERE (?1 IS NULL OR r.customer_id=?1) ORDER BY r.booked_at DESC,r.reservation_id DESC");
    if (customerId) query.bind(1, *customerId);
    else query.bindNull(1);
    std::vector<ReservationHistory> result;
    while (query.step()) {
        ReservationHistory row{readReservation(query), query.text(7), query.text(8), readFlight(query, 9), std::nullopt};
        if (!query.isNull(22)) row.payment = readPayment(query, 22);
        result.push_back(std::move(row));
    }
    return result;
}

std::optional<Payment> SQLitePaymentRepository::findByReservation(Id reservationId) {
    auto query = db_.prepare("SELECT " + paymentColumns + " FROM payments p WHERE p.reservation_id=?");
    query.bind(1, reservationId);
    return query.step() ? std::optional<Payment>(readPayment(query)) : std::nullopt;
}
Payment SQLitePaymentRepository::save(const Payment& payment) {
    const auto& data = payment.data();
    requireNonnegativeId(data.paymentId);
    const bool inserting = data.paymentId == 0;
    const std::string sql = inserting
        ? "INSERT INTO payments(reservation_id,payment_date,amount_cents,payment_method,status,transaction_reference) VALUES(?,?,?,?,?,?)"
        : "UPDATE payments SET reservation_id=?,payment_date=?,amount_cents=?,payment_method=?,status=?,transaction_reference=? WHERE payment_id=?";
    auto command = db_.prepare(sql);
    command.bind(1, data.reservationId).bind(2, data.paymentDate).bind(3, data.amount.cents())
        .bind(4, data.paymentMethod).bind(5, toString(data.status)).bind(6, data.transactionReference);
    if (!inserting) command.bind(7, data.paymentId);
    command.run();
    if (!inserting) requireOneChange(db_, "Payment");
    // SUCCESSFUL update invokes the schema's atomic reservation-confirm trigger.
    auto saved = findByReservation(data.reservationId);
    if (!saved) throw AppError("Saved payment could not be read back");
    return *saved;
}

std::vector<Airport> SQLiteFlightCatalogRepository::listAirports() {
    auto query = db_.prepare("SELECT airport_id,airport_code,airport_name,city,country FROM airports ORDER BY airport_code");
    std::vector<Airport> result;
    while (query.step()) result.push_back(Airport{query.integer(0), query.text(1), query.text(2), query.text(3), query.text(4)});
    return result;
}
std::vector<Route> SQLiteFlightCatalogRepository::listRoutes() {
    auto query = db_.prepare("SELECT " + routeColumns + routeFrom + " ORDER BY o.airport_code,d.airport_code,r.route_id");
    std::vector<Route> result;
    while (query.step()) result.push_back(readRoute(query));
    return result;
}
std::vector<Aircraft> SQLiteFlightCatalogRepository::listAircraft() {
    auto query = db_.prepare("SELECT aircraft_id,model,capacity,registration_number FROM aircraft ORDER BY registration_number");
    std::vector<Aircraft> result;
    while (query.step()) result.push_back(readAircraft(query));
    return result;
}
Route SQLiteFlightCatalogRepository::saveRoute(const Route& route) {
    requireNonnegativeId(route.routeId);
    Id id = route.routeId;
    auto command = db_.prepare(id == 0
        ? "INSERT INTO routes(origin_airport_id,destination_airport_id,distance_km,estimated_duration_minutes) VALUES(?,?,?,?)"
        : "UPDATE routes SET origin_airport_id=?,destination_airport_id=?,distance_km=?,estimated_duration_minutes=? WHERE route_id=?");
    command.bind(1, route.originAirportId).bind(2, route.destinationAirportId)
        .bind(3, route.distanceKm).bind(4, route.estimatedDurationMinutes);
    if (id != 0) command.bind(5, id);
    command.run();
    if (id == 0) id = db_.lastInsertId();
    else requireOneChange(db_, "Route");
    auto query = db_.prepare("SELECT " + routeColumns + routeFrom + " WHERE r.route_id=?");
    query.bind(1, id);
    if (!query.step()) throw AppError("Saved route could not be read back");
    return readRoute(query);
}
Aircraft SQLiteFlightCatalogRepository::saveAircraft(const Aircraft& aircraft) {
    requireNonnegativeId(aircraft.aircraftId);
    Id id = aircraft.aircraftId;
    auto command = db_.prepare(id == 0
        ? "INSERT INTO aircraft(model,capacity,registration_number) VALUES(?,?,?)"
        : "UPDATE aircraft SET model=?,capacity=?,registration_number=? WHERE aircraft_id=?");
    command.bind(1, aircraft.model).bind(2, aircraft.capacity).bind(3, aircraft.registrationNumber);
    if (id != 0) command.bind(4, id);
    command.run();
    if (id == 0) id = db_.lastInsertId();
    else requireOneChange(db_, "Aircraft");
    auto query = db_.prepare("SELECT aircraft_id,model,capacity,registration_number FROM aircraft WHERE aircraft_id=?");
    query.bind(1, id);
    if (!query.step()) throw AppError("Saved aircraft could not be read back");
    return readAircraft(query);
}
void SQLiteFlightCatalogRepository::removeUnreferencedRoute(Id id) {
    auto references = db_.prepare("SELECT 1 FROM flights WHERE route_id=? LIMIT 1");
    references.bind(1, id);
    if (references.step()) throw AppError("This route is used by flights and cannot be deleted");
    auto command = db_.prepare("DELETE FROM routes WHERE route_id=?");
    command.bind(1, id).run();
    requireOneChange(db_, "Route");
}
void SQLiteFlightCatalogRepository::removeUnreferencedAircraft(Id id) {
    auto references = db_.prepare("SELECT 1 FROM flights WHERE aircraft_id=? LIMIT 1");
    references.bind(1, id);
    if (references.step()) throw AppError("This aircraft is used by flights and cannot be deleted");
    auto command = db_.prepare("DELETE FROM aircraft WHERE aircraft_id=?");
    command.bind(1, id).run();
    requireOneChange(db_, "Aircraft");
}

std::vector<Promotion> SQLitePromotionRepository::findActive(const std::string& date) {
    auto query = db_.prepare("SELECT promotion_id,title,description,discount_basis_points,start_date,end_date"
        " FROM promotions WHERE start_date<=?1 AND end_date>=?1 ORDER BY promotion_id");
    query.bind(1, date);
    std::vector<Promotion> result;
    while (query.step()) result.push_back(Promotion{query.integer(0), query.text(1), query.text(2),
        asInt(query.integer(3), "promotion discount"), query.text(4), query.text(5)});
    return result;
}
std::optional<CustomerPromotion> SQLitePromotionRepository::findDisplay(Id customerId, const std::string& month) {
    auto query = db_.prepare("SELECT customer_promotion_id,customer_id,promotion_id,display_month,shown_at"
        " FROM customer_promotions WHERE customer_id=? AND display_month=?");
    query.bind(1, customerId).bind(2, month);
    return query.step() ? std::optional<CustomerPromotion>(readDisplay(query)) : std::nullopt;
}
CustomerPromotion SQLitePromotionRepository::saveDisplay(const CustomerPromotion& display) {
    if (display.customerPromotionId != 0) throw AppError("Existing promotion display history cannot be modified");
    auto command = db_.prepare("INSERT INTO customer_promotions(customer_id,promotion_id,display_month,shown_at)"
        " VALUES(?,?,?,COALESCE(NULLIF(?,''),CURRENT_TIMESTAMP))");
    command.bind(1, display.customerId).bind(2, display.promotionId).bind(3, display.displayMonth)
        .bind(4, display.shownAt).run();
    auto saved = findDisplay(display.customerId, display.displayMonth);
    if (!saved) throw AppError("Saved promotion display could not be read back");
    return *saved;
}
} // namespace frs
