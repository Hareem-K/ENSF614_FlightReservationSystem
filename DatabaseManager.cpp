#include "DatabaseManager.h"
#include <random>
#include <chrono>
#include <iostream>

DatabaseManager::DatabaseManager(const std::string& dbPath) : dbPath_(dbPath) {}

DatabaseManager::~DatabaseManager() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool DatabaseManager::executeSql(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQLite error: " << (errMsg ? errMsg : "unknown") << "\n";
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool DatabaseManager::initialize() {
    if (sqlite3_open(dbPath_.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "Failed to open SQLite database.\n";
        return false;
    }

    executeSql("PRAGMA foreign_keys = ON;");

    const char* schema = R"(
        CREATE TABLE IF NOT EXISTS customers (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            full_name TEXT NOT NULL,
            email TEXT NOT NULL,
            phone TEXT NOT NULL,
            passport_or_id TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            password TEXT NOT NULL,
            role TEXT NOT NULL,
            customer_id INTEGER,
            FOREIGN KEY (customer_id) REFERENCES customers(id) ON DELETE SET NULL
        );

        CREATE TABLE IF NOT EXISTS flights (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            flight_number TEXT UNIQUE NOT NULL,
            airline TEXT NOT NULL,
            origin TEXT NOT NULL,
            destination TEXT NOT NULL,
            departure_date TEXT NOT NULL,
            departure_time TEXT NOT NULL,
            arrival_time TEXT NOT NULL,
            aircraft TEXT NOT NULL,
            total_seats INTEGER NOT NULL,
            available_seats INTEGER NOT NULL,
            price REAL NOT NULL
        );

        CREATE TABLE IF NOT EXISTS reservations (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            confirmation_code TEXT UNIQUE NOT NULL,
            customer_id INTEGER NOT NULL,
            flight_id INTEGER NOT NULL,
            seats_booked INTEGER NOT NULL,
            total_amount REAL NOT NULL,
            status TEXT NOT NULL,
            created_at TEXT NOT NULL,
            FOREIGN KEY (customer_id) REFERENCES customers(id),
            FOREIGN KEY (flight_id) REFERENCES flights(id)
        );

        CREATE TABLE IF NOT EXISTS payments (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            reservation_id INTEGER NOT NULL,
            method TEXT NOT NULL,
            masked_account TEXT NOT NULL,
            amount REAL NOT NULL,
            status TEXT NOT NULL,
            timestamp TEXT NOT NULL,
            FOREIGN KEY (reservation_id) REFERENCES reservations(id)
        );

        CREATE TABLE IF NOT EXISTS promotions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            title TEXT NOT NULL,
            description TEXT NOT NULL,
            discount_percent REAL NOT NULL
        );

        CREATE TABLE IF NOT EXISTS monthly_promo_log (
            year_month TEXT PRIMARY KEY,
            promotion_id INTEGER NOT NULL,
            shown_on_date TEXT NOT NULL,
            FOREIGN KEY (promotion_id) REFERENCES promotions(id)
        );
    )";

    if (!executeSql(schema)) {
        return false;
    }

    seedDefaultData();
    return true;
}

void DatabaseManager::seedDefaultData() {
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, "SELECT COUNT(*) FROM users;", -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW && sqlite3_column_int(stmt, 0) > 0) {
            sqlite3_finalize(stmt);
            return;
        }
        sqlite3_finalize(stmt);
    }

    CustomerProfile sampleCust{0, "Alex Rivera", "alex.rivera@example.com", "403-555-0148", "CA882910"};
    int custId = createCustomerProfile(sampleCust, "customer", "pass123");

    executeSql("INSERT OR IGNORE INTO users (username, password, role, customer_id) VALUES "
               "('agent', 'pass123', 'FlightAgent', NULL), "
               "('admin', 'pass123', 'SystemAdmin', NULL);");
    if (custId <= 0) {
        executeSql("INSERT OR IGNORE INTO users (username, password, role, customer_id) VALUES "
                   "('customer', 'pass123', 'Customer', 1);");
    }

    executeSql(R"(
        INSERT OR IGNORE INTO flights
        (flight_number, airline, origin, destination, departure_date, departure_time, arrival_time, aircraft, total_seats, available_seats, price)
        VALUES
        ('AC104', 'Air Canada', 'YYC', 'YYZ', '2026-12-15', '08:30', '14:15', 'Boeing 737 MAX', 160, 42, 485.00),
        ('WS212', 'WestJet', 'YYC', 'YVR', '2026-12-18', '11:00', '11:45', 'Boeing 737-800', 150, 28, 210.00),
        ('BA098', 'British Airways', 'YYC', 'LHR', '2026-12-20', '17:20', '09:10', 'Airbus A350-1000', 290, 65, 1120.00),
        ('AF045', 'Air France', 'YVR', 'CDG', '2026-12-22', '15:40', '10:30', 'Boeing 777-300ER', 310, 50, 995.00);
    )");

    executeSql(R"(
        INSERT INTO promotions (title, description, discount_percent) VALUES
        ('Winter Escape Deal', 'Enjoy 15% off select round-trip domestic and transborder flights this month.', 15.0),
        ('Early Bird Flyer Perk', 'Save 10% on advance bookings made at least 14 days prior to departure.', 10.0),
        ('Weekend Getaway Special', 'Get 20% off flights departing Friday through Sunday.', 20.0);
    )");
}

std::unique_ptr<User> DatabaseManager::authenticate(const std::string& username, const std::string& password) {
    const char* sql = "SELECT id, username, role, customer_id FROM users WHERE username = ? AND password = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return nullptr;

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);

    std::unique_ptr<User> user;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        std::string uname = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        std::string roleStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        int custId = sqlite3_column_type(stmt, 3) != SQLITE_NULL ? sqlite3_column_int(stmt, 3) : 0;

        if (roleStr == "Customer") {
            user = std::make_unique<CustomerUser>(id, uname, custId);
        } else if (roleStr == "FlightAgent") {
            user = std::make_unique<FlightAgentUser>(id, uname);
        } else if (roleStr == "SystemAdmin") {
            user = std::make_unique<SystemAdminUser>(id, uname);
        }
    }
    sqlite3_finalize(stmt);
    return user;
}

int DatabaseManager::createCustomerProfile(const CustomerProfile& profile,
                                           const std::string& username,
                                           const std::string& password) {
    const char* sql = "INSERT INTO customers (full_name, email, phone, passport_or_id) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return -1;

    sqlite3_bind_text(stmt, 1, profile.fullName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, profile.email.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, profile.phone.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, profile.passportOrId.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return -1;
    }
    sqlite3_finalize(stmt);

    int newCustId = static_cast<int>(sqlite3_last_insert_rowid(db_));
    if (!username.empty() && !password.empty()) {
        const char* userSql = "INSERT OR IGNORE INTO users (username, password, role, customer_id) VALUES (?, ?, 'Customer', ?);";
        sqlite3_stmt* uStmt = nullptr;
        if (sqlite3_prepare_v2(db_, userSql, -1, &uStmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(uStmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(uStmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(uStmt, 3, newCustId);
            sqlite3_step(uStmt);
            sqlite3_finalize(uStmt);
        }
    }
    return newCustId;
}

bool DatabaseManager::updateCustomerProfile(const CustomerProfile& profile) {
    const char* sql = "UPDATE customers SET full_name = ?, email = ?, phone = ?, passport_or_id = ? WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, profile.fullName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, profile.email.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, profile.phone.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, profile.passportOrId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, profile.id);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<CustomerProfile> DatabaseManager::getAllCustomers() {
    std::vector<CustomerProfile> list;
    const char* sql = "SELECT id, full_name, email, phone, passport_or_id FROM customers ORDER BY full_name;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return list;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        CustomerProfile c;
        c.id = sqlite3_column_int(stmt, 0);
        c.fullName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        c.email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        c.phone = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        c.passportOrId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        list.push_back(c);
    }
    sqlite3_finalize(stmt);
    return list;
}

std::optional<CustomerProfile> DatabaseManager::getCustomerById(int id) {
    const char* sql = "SELECT id, full_name, email, phone, passport_or_id FROM customers WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;
    sqlite3_bind_int(stmt, 1, id);

    std::optional<CustomerProfile> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        CustomerProfile c;
        c.id = sqlite3_column_int(stmt, 0);
        c.fullName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        c.email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        c.phone = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        c.passportOrId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        result = c;
    }
    sqlite3_finalize(stmt);
    return result;
}

std::optional<CustomerProfile> DatabaseManager::getCustomerByUserId(int userId) {
    const char* sql = "SELECT c.id, c.full_name, c.email, c.phone, c.passport_or_id "
                      "FROM customers c JOIN users u ON c.id = u.customer_id WHERE u.id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;
    sqlite3_bind_int(stmt, 1, userId);

    std::optional<CustomerProfile> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        CustomerProfile c;
        c.id = sqlite3_column_int(stmt, 0);
        c.fullName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        c.email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        c.phone = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        c.passportOrId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        result = c;
    }
    sqlite3_finalize(stmt);
    return result;
}

std::vector<Flight> DatabaseManager::searchFlights(const std::string& origin,
                                                   const std::string& destination,
                                                   const std::string& date,
                                                   const std::string& airline) {
    std::vector<Flight> flights;
    std::string sql =
        "SELECT id, flight_number, airline, origin, destination, departure_date, "
        "departure_time, arrival_time, aircraft, total_seats, available_seats, price "
        "FROM flights WHERE 1=1 ";

    if (!origin.empty()) sql += "AND UPPER(origin) LIKE UPPER(?) ";
    if (!destination.empty()) sql += "AND UPPER(destination) LIKE UPPER(?) ";
    if (!date.empty()) sql += "AND departure_date = ? ";
    if (!airline.empty()) sql += "AND LOWER(airline) LIKE LOWER(?) ";
    sql += "ORDER BY departure_date, departure_time;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return flights;

    int idx = 1;
    std::string oWild = "%" + origin + "%";
    std::string dWild = "%" + destination + "%";
    std::string aWild = "%" + airline + "%";

    if (!origin.empty()) sqlite3_bind_text(stmt, idx++, oWild.c_str(), -1, SQLITE_TRANSIENT);
    if (!destination.empty()) sqlite3_bind_text(stmt, idx++, dWild.c_str(), -1, SQLITE_TRANSIENT);
    if (!date.empty()) sqlite3_bind_text(stmt, idx++, date.c_str(), -1, SQLITE_TRANSIENT);
    if (!airline.empty()) sqlite3_bind_text(stmt, idx++, aWild.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Flight f;
        f.id = sqlite3_column_int(stmt, 0);
        f.flightNumber = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        f.airline = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        f.origin = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        f.destination = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        f.departureDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        f.departureTime = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        f.arrivalTime = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        f.aircraft = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
        f.totalSeats = sqlite3_column_int(stmt, 9);
        f.availableSeats = sqlite3_column_int(stmt, 10);
        f.price = sqlite3_column_double(stmt, 11);
        flights.push_back(f);
    }
    sqlite3_finalize(stmt);
    return flights;
}

std::vector<Flight> DatabaseManager::getAllFlights() {
    return searchFlights("", "", "", "");
}

std::optional<Flight> DatabaseManager::getFlightById(int flightId) {
    const char* sql =
        "SELECT id, flight_number, airline, origin, destination, departure_date, "
        "departure_time, arrival_time, aircraft, total_seats, available_seats, price "
        "FROM flights WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;
    sqlite3_bind_int(stmt, 1, flightId);

    std::optional<Flight> fOpt;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        Flight f;
        f.id = sqlite3_column_int(stmt, 0);
        f.flightNumber = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        f.airline = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        f.origin = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        f.destination = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        f.departureDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        f.departureTime = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        f.arrivalTime = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        f.aircraft = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
        f.totalSeats = sqlite3_column_int(stmt, 9);
        f.availableSeats = sqlite3_column_int(stmt, 10);
        f.price = sqlite3_column_double(stmt, 11);
        fOpt = f;
    }
    sqlite3_finalize(stmt);
    return fOpt;
}

bool DatabaseManager::addFlight(const Flight& flight) {
    const char* sql =
        "INSERT INTO flights (flight_number, airline, origin, destination, departure_date, "
        "departure_time, arrival_time, aircraft, total_seats, available_seats, price) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, flight.flightNumber.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, flight.airline.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, flight.origin.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, flight.destination.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, flight.departureDate.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, flight.departureTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, flight.arrivalTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, flight.aircraft.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 9, flight.totalSeats);
    sqlite3_bind_int(stmt, 10, flight.availableSeats);
    sqlite3_bind_double(stmt, 11, flight.price);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool DatabaseManager::updateFlight(const Flight& flight) {
    const char* sql =
        "UPDATE flights SET flight_number = ?, airline = ?, origin = ?, destination = ?, "
        "departure_date = ?, departure_time = ?, arrival_time = ?, aircraft = ?, "
        "total_seats = ?, available_seats = ?, price = ? WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, flight.flightNumber.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, flight.airline.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, flight.origin.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, flight.destination.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, flight.departureDate.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, flight.departureTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, flight.arrivalTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, flight.aircraft.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 9, flight.totalSeats);
    sqlite3_bind_int(stmt, 10, flight.availableSeats);
    sqlite3_bind_double(stmt, 11, flight.price);
    sqlite3_bind_int(stmt, 12, flight.id);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool DatabaseManager::deleteFlight(int flightId) {
    const char* sql = "DELETE FROM flights WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(stmt, 1, flightId);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool DatabaseManager::adjustAvailableSeats(int flightId, int deltaSeats) {
    const char* sql =
        "UPDATE flights SET available_seats = available_seats + ? "
        "WHERE id = ? AND (available_seats + ?) >= 0 AND (available_seats + ?) <= total_seats;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(stmt, 1, deltaSeats);
    sqlite3_bind_int(stmt, 2, flightId);
    sqlite3_bind_int(stmt, 3, deltaSeats);
    sqlite3_bind_int(stmt, 4, deltaSeats);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db_) > 0);
    sqlite3_finalize(stmt);
    return ok;
}

int DatabaseManager::createReservation(const Reservation& res) {
    const char* sql =
        "INSERT INTO reservations (confirmation_code, customer_id, flight_id, seats_booked, "
        "total_amount, status, created_at) VALUES (?, ?, ?, ?, ?, 'Confirmed', ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return -1;

    sqlite3_bind_text(stmt, 1, res.confirmationCode.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, res.customerId);
    sqlite3_bind_int(stmt, 3, res.flightId);
    sqlite3_bind_int(stmt, 4, res.seatsBooked);
    sqlite3_bind_double(stmt, 5, res.totalAmount);
    sqlite3_bind_text(stmt, 6, res.createdAt.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return -1;
    }
    sqlite3_finalize(stmt);
    return static_cast<int>(sqlite3_last_insert_rowid(db_));
}

bool DatabaseManager::modifyReservationSeats(int reservationId, int newSeats, double newTotal) {
    const char* sql =
        "UPDATE reservations SET seats_booked = ?, total_amount = ?, status = 'Modified' WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(stmt, 1, newSeats);
    sqlite3_bind_double(stmt, 2, newTotal);
    sqlite3_bind_int(stmt, 3, reservationId);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool DatabaseManager::cancelReservation(int reservationId) {
    const char* sql = "UPDATE reservations SET status = 'Cancelled' WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(stmt, 1, reservationId);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<Reservation> DatabaseManager::getReservations(std::optional<int> customerId) {
    std::vector<Reservation> list;
    std::string sql =
        "SELECT r.id, r.confirmation_code, r.customer_id, r.flight_id, f.flight_number, "
        "c.full_name, r.seats_booked, r.total_amount, r.status, r.created_at "
        "FROM reservations r "
        "JOIN flights f ON r.flight_id = f.id "
        "JOIN customers c ON r.customer_id = c.id ";
    if (customerId.has_value()) {
        sql += "WHERE r.customer_id = ? ";
    }
    sql += "ORDER BY r.id DESC;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return list;
    if (customerId.has_value()) {
        sqlite3_bind_int(stmt, 1, customerId.value());
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Reservation r;
        r.id = sqlite3_column_int(stmt, 0);
        r.confirmationCode = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        r.customerId = sqlite3_column_int(stmt, 2);
        r.flightId = sqlite3_column_int(stmt, 3);
        r.flightNumber = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        r.passengerName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        r.seatsBooked = sqlite3_column_int(stmt, 6);
        r.totalAmount = sqlite3_column_double(stmt, 7);
        std::string st = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
        if (st == "Modified") r.status = ReservationStatus::Modified;
        else if (st == "Cancelled") r.status = ReservationStatus::Cancelled;
        else r.status = ReservationStatus::Confirmed;
        r.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
        list.push_back(r);
    }
    sqlite3_finalize(stmt);
    return list;
}

std::optional<Reservation> DatabaseManager::getReservationById(int reservationId) {
    const char* sql =
        "SELECT r.id, r.confirmation_code, r.customer_id, r.flight_id, f.flight_number, "
        "c.full_name, r.seats_booked, r.total_amount, r.status, r.created_at "
        "FROM reservations r "
        "JOIN flights f ON r.flight_id = f.id "
        "JOIN customers c ON r.customer_id = c.id WHERE r.id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;
    sqlite3_bind_int(stmt, 1, reservationId);

    std::optional<Reservation> out;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        Reservation r;
        r.id = sqlite3_column_int(stmt, 0);
        r.confirmationCode = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        r.customerId = sqlite3_column_int(stmt, 2);
        r.flightId = sqlite3_column_int(stmt, 3);
        r.flightNumber = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        r.passengerName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        r.seatsBooked = sqlite3_column_int(stmt, 6);
        r.totalAmount = sqlite3_column_double(stmt, 7);
        std::string st = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
        if (st == "Modified") r.status = ReservationStatus::Modified;
        else if (st == "Cancelled") r.status = ReservationStatus::Cancelled;
        else r.status = ReservationStatus::Confirmed;
        r.createdAt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
        out = r;
    }
    sqlite3_finalize(stmt);
    return out;
}

int DatabaseManager::recordPayment(const PaymentRecord& payment) {
    const char* sql =
        "INSERT INTO payments (reservation_id, method, masked_account, amount, status, timestamp) "
        "VALUES (?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return -1;

    sqlite3_bind_int(stmt, 1, payment.reservationId);
    sqlite3_bind_text(stmt, 2, payment.method.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, payment.maskedAccount.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 4, payment.amount);
    sqlite3_bind_text(stmt, 5, payment.status.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, payment.timestamp.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return -1;
    }
    sqlite3_finalize(stmt);
    return static_cast<int>(sqlite3_last_insert_rowid(db_));
}

std::vector<PaymentRecord> DatabaseManager::getPaymentsForReservation(int reservationId) {
    std::vector<PaymentRecord> list;
    const char* sql =
        "SELECT id, reservation_id, method, masked_account, amount, status, timestamp "
        "FROM payments WHERE reservation_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return list;
    sqlite3_bind_int(stmt, 1, reservationId);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        PaymentRecord p;
        p.id = sqlite3_column_int(stmt, 0);
        p.reservationId = sqlite3_column_int(stmt, 1);
        p.method = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        p.maskedAccount = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        p.amount = sqlite3_column_double(stmt, 4);
        p.status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        p.timestamp = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        list.push_back(p);
    }
    sqlite3_finalize(stmt);
    return list;
}

std::optional<Promotion> DatabaseManager::checkAndConsumeMonthlyPromo(const std::string& currentYearMonth,
                                                                      const std::string& currentDate) {
    if (currentDate.size() < 10 || currentDate.substr(8, 2) != "01") {
        return std::nullopt;
    }

    const char* checkSql = "SELECT promotion_id FROM monthly_promo_log WHERE year_month = ?;";
    sqlite3_stmt* checkStmt = nullptr;
    if (sqlite3_prepare_v2(db_, checkSql, -1, &checkStmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(checkStmt, 1, currentYearMonth.c_str(), -1, SQLITE_TRANSIENT);
        bool alreadyShown = (sqlite3_step(checkStmt) == SQLITE_ROW);
        sqlite3_finalize(checkStmt);
        if (alreadyShown) {
            return std::nullopt;
        }
    }

    std::vector<Promotion> promos;
    sqlite3_stmt* pStmt = nullptr;
    if (sqlite3_prepare_v2(db_, "SELECT id, title, description, discount_percent FROM promotions;", -1, &pStmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(pStmt) == SQLITE_ROW) {
            Promotion pr;
            pr.id = sqlite3_column_int(pStmt, 0);
            pr.title = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 1));
            pr.description = reinterpret_cast<const char*>(sqlite3_column_text(pStmt, 2));
            pr.discountPercent = sqlite3_column_double(pStmt, 3);
            promos.push_back(pr);
        }
        sqlite3_finalize(pStmt);
    }

    if (promos.empty()) return std::nullopt;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, promos.size() - 1);
    const Promotion& chosen = promos[dist(gen)];

    const char* insSql = "INSERT INTO monthly_promo_log (year_month, promotion_id, shown_on_date) VALUES (?, ?, ?);";
    sqlite3_stmt* insStmt = nullptr;
    if (sqlite3_prepare_v2(db_, insSql, -1, &insStmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(insStmt, 1, currentYearMonth.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(insStmt, 2, chosen.id);
        sqlite3_bind_text(insStmt, 3, currentDate.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(insStmt);
        sqlite3_finalize(insStmt);
    }

    return chosen;
}
