PRAGMA foreign_keys = ON;

CREATE TABLE users (
    user_id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL UNIQUE COLLATE NOCASE,
    password_hash TEXT NOT NULL,
    role TEXT NOT NULL CHECK(role IN ('CUSTOMER','FLIGHT_AGENT','ADMIN')),
    is_active INTEGER NOT NULL DEFAULT 1 CHECK(is_active IN (0,1)),
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE customers (
    customer_id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER UNIQUE,
    first_name TEXT NOT NULL,
    last_name TEXT NOT NULL,
    email TEXT NOT NULL UNIQUE COLLATE NOCASE,
    phone TEXT,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(user_id) REFERENCES users(user_id) ON DELETE SET NULL
);

CREATE TABLE airports (
    airport_code TEXT PRIMARY KEY,
    name TEXT NOT NULL,
    city TEXT NOT NULL,
    country TEXT NOT NULL
);

CREATE TABLE aircraft (
    aircraft_id INTEGER PRIMARY KEY AUTOINCREMENT,
    model TEXT NOT NULL,
    registration TEXT NOT NULL UNIQUE,
    capacity INTEGER NOT NULL CHECK(capacity > 0),
    is_active INTEGER NOT NULL DEFAULT 1
);

CREATE TABLE routes (
    route_id INTEGER PRIMARY KEY AUTOINCREMENT,
    origin_code TEXT NOT NULL,
    destination_code TEXT NOT NULL,
    distance_km INTEGER,
    UNIQUE(origin_code,destination_code),
    CHECK(origin_code <> destination_code),
    FOREIGN KEY(origin_code) REFERENCES airports(airport_code),
    FOREIGN KEY(destination_code) REFERENCES airports(airport_code)
);

CREATE TABLE flights (
    flight_id INTEGER PRIMARY KEY AUTOINCREMENT,
    flight_number TEXT NOT NULL,
    route_id INTEGER NOT NULL,
    aircraft_id INTEGER NOT NULL,
    airline TEXT NOT NULL,
    departure_time TEXT NOT NULL,
    arrival_time TEXT NOT NULL,
    price_cents INTEGER NOT NULL CHECK(price_cents >= 0),
    status TEXT NOT NULL DEFAULT 'SCHEDULED'
      CHECK(status IN ('SCHEDULED','DELAYED','CANCELLED','COMPLETED')),
    FOREIGN KEY(route_id) REFERENCES routes(route_id),
    FOREIGN KEY(aircraft_id) REFERENCES aircraft(aircraft_id)
);

CREATE TABLE reservations (
    reservation_id INTEGER PRIMARY KEY AUTOINCREMENT,
    booking_reference TEXT NOT NULL UNIQUE,
    customer_id INTEGER NOT NULL,
    flight_id INTEGER NOT NULL,
    seats INTEGER NOT NULL DEFAULT 1 CHECK(seats > 0),
    total_amount_cents INTEGER NOT NULL CHECK(total_amount_cents >= 0),
    status TEXT NOT NULL DEFAULT 'PENDING_PAYMENT'
      CHECK(status IN ('PENDING_PAYMENT','CONFIRMED','CANCELLED')),
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(customer_id) REFERENCES customers(customer_id),
    FOREIGN KEY(flight_id) REFERENCES flights(flight_id)
);

CREATE TABLE payments (
    payment_id INTEGER PRIMARY KEY AUTOINCREMENT,
    reservation_id INTEGER NOT NULL,
    amount_cents INTEGER NOT NULL CHECK(amount_cents >= 0),
    payment_method TEXT NOT NULL,
    transaction_reference TEXT NOT NULL UNIQUE,
    status TEXT NOT NULL CHECK(status IN ('SUCCESSFUL','FAILED')),
    failure_reason TEXT,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(reservation_id) REFERENCES reservations(reservation_id)
);

CREATE TABLE promotions (
    promotion_id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    description TEXT NOT NULL,
    discount_percent INTEGER NOT NULL CHECK(discount_percent BETWEEN 1 AND 100),
    valid_from TEXT NOT NULL,
    valid_until TEXT NOT NULL,
    is_active INTEGER NOT NULL DEFAULT 1
);

CREATE TABLE monthly_promotion_display (
    display_id INTEGER PRIMARY KEY AUTOINCREMENT,
    year_month TEXT NOT NULL UNIQUE,
    promotion_id INTEGER NOT NULL,
    displayed_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY(promotion_id) REFERENCES promotions(promotion_id)
);
