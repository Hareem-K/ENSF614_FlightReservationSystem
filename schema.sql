-- ENSF 614 Flight Reservation System - final class-diagram-aligned schema.
-- SQLite 3.37.0 or newer is required because these tables use STRICT mode.
-- Run once against an empty database. The setup program owns the transaction.
-- Every application connection must enable foreign_keys and recursive_triggers
-- BEFORE starting a transaction. Do not use INSERT OR REPLACE for these entities.
--
-- Representation choices:
--   * User/Customer/FlightAgent/Admin use single-table inheritance via users.role.
--   * Money is stored as integer cents; percentages as integer basis points.
--   * One reservation owns one canonical numeric seat label, e.g. '1' or '42'.
--   * DateTime values are UTC text in YYYY-MM-DD HH:MM:SS format.
--   * Promotion dates use YYYY-MM-DD; display_month uses YYYY-MM.
--   * No wall-clock future-date checks: the GUI filters out past departures.
--
-- Payment lifecycle:
--   Insert a PENDING reservation, then at most one PENDING payment record.
--   PENDING -> FAILED or SUCCESSFUL; FAILED -> PENDING retries the same record.
--   A retry clears payment_date and transaction_reference. SUCCESSFUL is immutable.
--   The payment-success trigger confirms the reservation in the same transaction;
--   controllers must not separately implement a second confirmation update.
--   Cancelling a reservation retains payment/history. Refunds are outside scope.
--
-- Modification policy:
--   Confirmed bookings retain their paid total. Moving to another flight requires
--   that flight's current price to equal the paid total. A seat-only change on the
--   same flight does not reprice the booking if the advertised price has changed.
--   Pending bookings retain their quote unless explicitly repriced or moved to
--   another flight; a new quoted total must equal the current target flight price.
--   Repricing a pending booking synchronizes an existing PENDING/FAILED payment.

CREATE TABLE users (
    user_id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL CHECK (length(trim(name)) > 0),
    email TEXT NOT NULL COLLATE NOCASE UNIQUE
        CHECK (length(trim(email)) > 0),
    password_hash TEXT NOT NULL CHECK (length(password_hash) > 0),
    role TEXT NOT NULL CHECK (role IN ('CUSTOMER', 'FLIGHT_AGENT', 'ADMIN'))
) STRICT;

CREATE TABLE airports (
    airport_id INTEGER PRIMARY KEY AUTOINCREMENT,
    airport_code TEXT NOT NULL COLLATE NOCASE UNIQUE
        CHECK (length(trim(airport_code)) > 0),
    airport_name TEXT NOT NULL CHECK (length(trim(airport_name)) > 0),
    city TEXT NOT NULL CHECK (length(trim(city)) > 0),
    country TEXT NOT NULL CHECK (length(trim(country)) > 0)
) STRICT;

CREATE TABLE aircraft (
    aircraft_id INTEGER PRIMARY KEY AUTOINCREMENT,
    model TEXT NOT NULL CHECK (length(trim(model)) > 0),
    capacity INTEGER NOT NULL CHECK (capacity > 0),
    registration_number TEXT NOT NULL COLLATE NOCASE UNIQUE
        CHECK (length(trim(registration_number)) > 0)
) STRICT;

CREATE TABLE routes (
    route_id INTEGER PRIMARY KEY AUTOINCREMENT,
    origin_airport_id INTEGER NOT NULL,
    destination_airport_id INTEGER NOT NULL,
    distance_km REAL NOT NULL CHECK (distance_km > 0),
    estimated_duration_minutes INTEGER NOT NULL
        CHECK (estimated_duration_minutes > 0),
    CHECK (origin_airport_id <> destination_airport_id),
    UNIQUE (origin_airport_id, destination_airport_id),
    FOREIGN KEY (origin_airport_id) REFERENCES airports(airport_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT,
    FOREIGN KEY (destination_airport_id) REFERENCES airports(airport_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT
) STRICT;

CREATE TABLE flights (
    flight_id INTEGER PRIMARY KEY AUTOINCREMENT,
    flight_number TEXT NOT NULL CHECK (length(trim(flight_number)) > 0),
    airline TEXT NOT NULL CHECK (length(trim(airline)) > 0),
    route_id INTEGER NOT NULL,
    aircraft_id INTEGER NOT NULL,
    departure_at TEXT NOT NULL
        CHECK (length(departure_at) = 19
            AND datetime(departure_at, '+0 seconds') IS NOT NULL
            AND datetime(departure_at, '+0 seconds') = departure_at),
    arrival_at TEXT NOT NULL
        CHECK (length(arrival_at) = 19
            AND datetime(arrival_at, '+0 seconds') IS NOT NULL
            AND datetime(arrival_at, '+0 seconds') = arrival_at),
    price_cents INTEGER NOT NULL CHECK (price_cents >= 0),
    status TEXT NOT NULL DEFAULT 'SCHEDULED'
        CHECK (status IN ('SCHEDULED', 'DEPARTED', 'COMPLETED',
                          'CANCELLED', 'ARCHIVED')),
    CHECK (arrival_at > departure_at),
    FOREIGN KEY (route_id) REFERENCES routes(route_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT,
    FOREIGN KEY (aircraft_id) REFERENCES aircraft(aircraft_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT
) STRICT;

CREATE TABLE reservations (
    reservation_id INTEGER PRIMARY KEY AUTOINCREMENT,
    customer_id INTEGER NOT NULL,
    flight_id INTEGER NOT NULL,
    seat_number TEXT NOT NULL
        CHECK (CAST(seat_number AS INTEGER) > 0
            AND CAST(CAST(seat_number AS INTEGER) AS TEXT) = seat_number),
    status TEXT NOT NULL DEFAULT 'PENDING'
        CHECK (status IN ('PENDING', 'CONFIRMED', 'CANCELLED')),
    total_amount_cents INTEGER NOT NULL CHECK (total_amount_cents >= 0),
    booked_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        CHECK (length(booked_at) = 19
            AND datetime(booked_at, '+0 seconds') IS NOT NULL
            AND datetime(booked_at, '+0 seconds') = booked_at),
    FOREIGN KEY (customer_id) REFERENCES users(user_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT,
    FOREIGN KEY (flight_id) REFERENCES flights(flight_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT
) STRICT;

-- Cancelled history does not prevent a new reservation using the released seat.
CREATE UNIQUE INDEX reservations_active_seat
    ON reservations(flight_id, seat_number)
    WHERE status IN ('PENDING', 'CONFIRMED');
CREATE INDEX reservations_customer_history
    ON reservations(customer_id, booked_at);
CREATE INDEX flights_search
    ON flights(route_id, departure_at, airline, status);
CREATE INDEX flights_aircraft ON flights(aircraft_id);

CREATE TABLE payments (
    payment_id INTEGER PRIMARY KEY AUTOINCREMENT,
    reservation_id INTEGER NOT NULL UNIQUE,
    payment_date TEXT
        CHECK (payment_date IS NULL OR
            (length(payment_date) = 19
                AND datetime(payment_date, '+0 seconds') IS NOT NULL
                AND datetime(payment_date, '+0 seconds') = payment_date)),
    amount_cents INTEGER NOT NULL CHECK (amount_cents >= 0),
    payment_method TEXT NOT NULL CHECK (length(trim(payment_method)) > 0),
    status TEXT NOT NULL DEFAULT 'PENDING'
        CHECK (status IN ('PENDING', 'SUCCESSFUL', 'FAILED')),
    transaction_reference TEXT UNIQUE
        CHECK (transaction_reference IS NULL
            OR length(trim(transaction_reference)) > 0),
    CHECK (
        (status = 'PENDING'
            AND payment_date IS NULL AND transaction_reference IS NULL)
        OR (status = 'FAILED'
            AND payment_date IS NOT NULL AND transaction_reference IS NULL)
        OR (status = 'SUCCESSFUL'
            AND payment_date IS NOT NULL AND transaction_reference IS NOT NULL)
    ),
    FOREIGN KEY (reservation_id) REFERENCES reservations(reservation_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT
) STRICT;

CREATE TABLE promotions (
    promotion_id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL CHECK (length(trim(title)) > 0),
    description TEXT NOT NULL CHECK (length(trim(description)) > 0),
    discount_basis_points INTEGER NOT NULL
        CHECK (discount_basis_points BETWEEN 0 AND 10000),
    start_date TEXT NOT NULL
        CHECK (length(start_date) = 10
            AND date(start_date, '+0 days') IS NOT NULL
            AND date(start_date, '+0 days') = start_date),
    end_date TEXT NOT NULL
        CHECK (length(end_date) = 10
            AND date(end_date, '+0 days') IS NOT NULL
            AND date(end_date, '+0 days') = end_date),
    CHECK (end_date >= start_date)
) STRICT;

CREATE TABLE customer_promotions (
    customer_promotion_id INTEGER PRIMARY KEY AUTOINCREMENT,
    customer_id INTEGER NOT NULL,
    promotion_id INTEGER NOT NULL,
    display_month TEXT NOT NULL,
    shown_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        CHECK (length(shown_at) = 19
            AND datetime(shown_at, '+0 seconds') IS NOT NULL
            AND datetime(shown_at, '+0 seconds') = shown_at),
    CHECK (length(display_month) = 7
        AND display_month = substr(shown_at, 1, 7)),
    UNIQUE (customer_id, display_month),
    FOREIGN KEY (customer_id) REFERENCES users(user_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT,
    FOREIGN KEY (promotion_id) REFERENCES promotions(promotion_id)
        ON UPDATE RESTRICT ON DELETE RESTRICT
) STRICT;

-- A referenced CUSTOMER cannot be changed into a different User subtype.
CREATE TRIGGER users_customer_role_guard
BEFORE UPDATE OF role ON users
WHEN NEW.role <> 'CUSTOMER'
    AND (EXISTS (SELECT 1 FROM reservations WHERE customer_id = OLD.user_id)
        OR EXISTS (SELECT 1 FROM customer_promotions
                   WHERE customer_id = OLD.user_id))
BEGIN
    SELECT RAISE(ABORT, 'A customer with booking or promotion history must retain the CUSTOMER role');
END;

CREATE TRIGGER reservations_insert_guard
BEFORE INSERT ON reservations
BEGIN
    SELECT CASE WHEN NEW.status <> 'PENDING'
        THEN RAISE(ABORT, 'New reservations must start as PENDING') END;
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM users WHERE user_id = NEW.customer_id AND role = 'CUSTOMER'
    ) THEN RAISE(ABORT, 'Reservation owner must be a CUSTOMER') END;
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM flights WHERE flight_id = NEW.flight_id AND status = 'SCHEDULED'
    ) THEN RAISE(ABORT, 'New reservations require a SCHEDULED flight') END;
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM flights f JOIN aircraft a ON a.aircraft_id = f.aircraft_id
        WHERE f.flight_id = NEW.flight_id
            AND CAST(NEW.seat_number AS INTEGER) BETWEEN 1 AND a.capacity
    ) THEN RAISE(ABORT, 'Seat number must be within the assigned aircraft capacity') END;
    SELECT CASE WHEN NEW.total_amount_cents <> (
        SELECT price_cents FROM flights WHERE flight_id = NEW.flight_id
    ) THEN RAISE(ABORT, 'A new reservation total must equal the flight price') END;
END;

CREATE TRIGGER reservations_update_guard
BEFORE UPDATE ON reservations
BEGIN
    SELECT CASE WHEN NEW.reservation_id IS NOT OLD.reservation_id
        OR NEW.customer_id IS NOT OLD.customer_id
        OR NEW.booked_at IS NOT OLD.booked_at
        THEN RAISE(ABORT, 'Reservation identity, owner and booked_at are immutable') END;
    SELECT CASE WHEN OLD.status = 'CANCELLED'
        AND (NEW.flight_id IS NOT OLD.flight_id
            OR NEW.seat_number IS NOT OLD.seat_number
            OR NEW.status IS NOT OLD.status
            OR NEW.total_amount_cents IS NOT OLD.total_amount_cents)
        THEN RAISE(ABORT, 'Cancelled reservations are terminal and immutable') END;
    SELECT CASE WHEN OLD.status = 'CONFIRMED' AND NEW.status = 'PENDING'
        THEN RAISE(ABORT, 'A confirmed reservation cannot return to PENDING') END;
    SELECT CASE WHEN NEW.status = 'CANCELLED'
        AND (NEW.flight_id IS NOT OLD.flight_id
            OR NEW.seat_number IS NOT OLD.seat_number
            OR NEW.total_amount_cents IS NOT OLD.total_amount_cents)
        THEN RAISE(ABORT, 'Cancellation must retain the booking details and total') END;
    SELECT CASE WHEN OLD.status = 'PENDING' AND NEW.status = 'CONFIRMED'
        AND (NEW.flight_id IS NOT OLD.flight_id
            OR NEW.seat_number IS NOT OLD.seat_number
            OR NEW.total_amount_cents IS NOT OLD.total_amount_cents)
        THEN RAISE(ABORT, 'Confirmation cannot also modify the booking') END;
    SELECT CASE WHEN OLD.status = 'PENDING' AND NEW.status = 'CONFIRMED'
        AND NOT EXISTS (
            SELECT 1 FROM payments
            WHERE reservation_id = OLD.reservation_id AND status = 'SUCCESSFUL'
                AND amount_cents = NEW.total_amount_cents
        ) THEN RAISE(ABORT, 'Confirmation requires a successful payment for the full total') END;
    SELECT CASE WHEN OLD.status = 'CONFIRMED'
        AND NEW.total_amount_cents <> OLD.total_amount_cents
        THEN RAISE(ABORT, 'A confirmed reservation retains its original paid total') END;
    SELECT CASE WHEN OLD.status = 'CONFIRMED' AND NEW.flight_id <> OLD.flight_id
        AND NEW.total_amount_cents <> (
            SELECT price_cents FROM flights WHERE flight_id = NEW.flight_id
        ) THEN RAISE(ABORT, 'Confirmed flight changes require the same fare') END;
    SELECT CASE WHEN NEW.status = 'PENDING'
        AND (NEW.flight_id <> OLD.flight_id
            OR NEW.total_amount_cents <> OLD.total_amount_cents)
        AND NEW.total_amount_cents <> (
            SELECT price_cents FROM flights WHERE flight_id = NEW.flight_id
        ) THEN RAISE(ABORT, 'A pending reprice must equal the target flight price') END;
    SELECT CASE WHEN NEW.status IN ('PENDING', 'CONFIRMED')
        AND (NEW.flight_id <> OLD.flight_id OR NEW.seat_number <> OLD.seat_number)
        AND NOT EXISTS (
            SELECT 1 FROM flights WHERE flight_id = NEW.flight_id AND status = 'SCHEDULED'
        ) THEN RAISE(ABORT, 'Booking moves require a SCHEDULED flight') END;
    SELECT CASE WHEN NEW.status IN ('PENDING', 'CONFIRMED')
        AND NOT EXISTS (
            SELECT 1 FROM flights f JOIN aircraft a ON a.aircraft_id = f.aircraft_id
            WHERE f.flight_id = NEW.flight_id
                AND CAST(NEW.seat_number AS INTEGER) BETWEEN 1 AND a.capacity
        ) THEN RAISE(ABORT, 'Seat number must be within the assigned aircraft capacity') END;
END;

CREATE TRIGGER reservations_sync_pending_payment_amount
AFTER UPDATE OF total_amount_cents ON reservations
WHEN OLD.status = 'PENDING' AND NEW.status = 'PENDING'
    AND NEW.total_amount_cents <> OLD.total_amount_cents
BEGIN
    UPDATE payments SET amount_cents = NEW.total_amount_cents
    WHERE reservation_id = NEW.reservation_id AND status IN ('PENDING', 'FAILED');
END;

CREATE TRIGGER reservations_keep_history
BEFORE DELETE ON reservations
BEGIN
    SELECT RAISE(ABORT, 'Reservation history cannot be deleted; cancel the reservation instead');
END;

CREATE TRIGGER payments_insert_guard
BEFORE INSERT ON payments
BEGIN
    SELECT CASE WHEN NEW.status <> 'PENDING'
        THEN RAISE(ABORT, 'New payment records must start as PENDING') END;
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM reservations r JOIN flights f ON f.flight_id = r.flight_id
        WHERE r.reservation_id = NEW.reservation_id AND r.status = 'PENDING'
            AND f.status = 'SCHEDULED' AND r.total_amount_cents = NEW.amount_cents
    ) THEN RAISE(ABORT, 'Payment requires a pending booking, scheduled flight and matching amount') END;
END;

CREATE TRIGGER payments_update_guard
BEFORE UPDATE ON payments
BEGIN
    SELECT CASE WHEN OLD.status = 'SUCCESSFUL'
        THEN RAISE(ABORT, 'Successful payment records are immutable') END;
    SELECT CASE WHEN NEW.payment_id IS NOT OLD.payment_id
        OR NEW.reservation_id IS NOT OLD.reservation_id
        THEN RAISE(ABORT, 'Payment identity and reservation are immutable') END;
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM reservations
        WHERE reservation_id = NEW.reservation_id AND status = 'PENDING'
            AND total_amount_cents = NEW.amount_cents
    ) THEN RAISE(ABORT, 'Payment updates require a pending reservation and matching amount') END;
    SELECT CASE WHEN OLD.status = 'FAILED' AND NEW.status = 'SUCCESSFUL'
        THEN RAISE(ABORT, 'Retry a failed payment by resetting it to PENDING first') END;
    SELECT CASE WHEN (NEW.status = 'SUCCESSFUL'
            OR (OLD.status = 'FAILED' AND NEW.status = 'PENDING'))
        AND NOT EXISTS (
            SELECT 1 FROM reservations r JOIN flights f ON f.flight_id = r.flight_id
            WHERE r.reservation_id = NEW.reservation_id AND f.status = 'SCHEDULED'
        ) THEN RAISE(ABORT, 'Payment success or retry requires a SCHEDULED flight') END;
END;

CREATE TRIGGER payments_confirm_reservation
AFTER UPDATE OF status ON payments
WHEN NEW.status = 'SUCCESSFUL' AND OLD.status <> 'SUCCESSFUL'
BEGIN
    UPDATE reservations SET status = 'CONFIRMED'
    WHERE reservation_id = NEW.reservation_id AND status = 'PENDING';
END;

CREATE TRIGGER payments_keep_history
BEFORE DELETE ON payments
BEGIN
    SELECT RAISE(ABORT, 'Payment history cannot be deleted; retry the existing failed record');
END;

-- An aircraft/capacity change must not strand existing active seat allocations.
CREATE TRIGGER aircraft_capacity_guard
BEFORE UPDATE OF capacity ON aircraft
WHEN EXISTS (
    SELECT 1 FROM flights f JOIN reservations r ON r.flight_id = f.flight_id
    WHERE f.aircraft_id = OLD.aircraft_id AND r.status IN ('PENDING', 'CONFIRMED')
        AND CAST(r.seat_number AS INTEGER) > NEW.capacity
)
BEGIN
    SELECT RAISE(ABORT, 'New aircraft capacity would invalidate an allocated seat');
END;

CREATE TRIGGER flights_aircraft_guard
BEFORE UPDATE OF aircraft_id ON flights
WHEN NEW.aircraft_id <> OLD.aircraft_id AND EXISTS (
    SELECT 1 FROM reservations r
    WHERE r.flight_id = OLD.flight_id AND r.status IN ('PENDING', 'CONFIRMED')
        AND CAST(r.seat_number AS INTEGER) > (
            SELECT capacity FROM aircraft WHERE aircraft_id = NEW.aircraft_id
        )
)
BEGIN
    SELECT RAISE(ABORT, 'Replacement aircraft is too small for allocated seat labels');
END;

-- Cancel all reservations first when cancelling a flight. Completed flights may
-- be archived with their CONFIRMED historical bookings; pending holds must first
-- be resolved. Other flights can be archived only without active bookings.
CREATE TRIGGER flights_status_guard
BEFORE UPDATE OF status ON flights
BEGIN
    SELECT CASE WHEN NEW.status = 'CANCELLED' AND EXISTS (
        SELECT 1 FROM reservations
        WHERE flight_id = OLD.flight_id AND status IN ('PENDING', 'CONFIRMED')
    ) THEN RAISE(ABORT, 'Cancel the flight reservations before cancelling the flight') END;
    SELECT CASE WHEN NEW.status = 'ARCHIVED'
        AND EXISTS (
            SELECT 1 FROM reservations
            WHERE flight_id = OLD.flight_id AND status IN ('PENDING', 'CONFIRMED')
        )
        AND (OLD.status NOT IN ('COMPLETED', 'ARCHIVED')
            OR EXISTS (SELECT 1 FROM reservations
                       WHERE flight_id = OLD.flight_id AND status = 'PENDING'))
        THEN RAISE(ABORT, 'Archive completed flights only after resolving pending bookings') END;
END;

CREATE TRIGGER customer_promotions_insert_guard
BEFORE INSERT ON customer_promotions
BEGIN
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM users WHERE user_id = NEW.customer_id AND role = 'CUSTOMER'
    ) THEN RAISE(ABORT, 'Promotion display history requires a CUSTOMER') END;
    SELECT CASE WHEN NOT EXISTS (
        SELECT 1 FROM promotions
        WHERE promotion_id = NEW.promotion_id
            AND substr(NEW.shown_at, 1, 10) BETWEEN start_date AND end_date
    ) THEN RAISE(ABORT, 'Promotion must be valid on the display date') END;
END;

CREATE TRIGGER customer_promotions_immutable
BEFORE UPDATE ON customer_promotions
BEGIN
    SELECT RAISE(ABORT, 'Promotion display history is immutable');
END;

CREATE TRIGGER customer_promotions_keep_history
BEFORE DELETE ON customer_promotions
BEGIN
    SELECT RAISE(ABORT, 'Promotion display history cannot be deleted');
END;

CREATE TRIGGER promotions_validity_guard
BEFORE UPDATE OF start_date, end_date ON promotions
WHEN EXISTS (
    SELECT 1 FROM customer_promotions
    WHERE promotion_id = OLD.promotion_id
        AND substr(shown_at, 1, 10) NOT BETWEEN NEW.start_date AND NEW.end_date
)
BEGIN
    SELECT RAISE(ABORT, 'Promotion validity changes cannot invalidate display history');
END;

-- A query view, not a second stored seat counter. Count one seat per active row.
CREATE VIEW flight_availability AS
SELECT
    f.flight_id,
    f.flight_number,
    f.airline,
    o.airport_code AS origin_code,
    d.airport_code AS destination_code,
    f.departure_at,
    f.arrival_at,
    f.price_cents,
    f.status,
    f.aircraft_id,
    a.capacity,
    COALESCE(alloc.allocated_seats, 0) AS allocated_seats,
    a.capacity - COALESCE(alloc.allocated_seats, 0) AS available_seats
FROM flights f
JOIN routes rt ON rt.route_id = f.route_id
JOIN airports o ON o.airport_id = rt.origin_airport_id
JOIN airports d ON d.airport_id = rt.destination_airport_id
JOIN aircraft a ON a.aircraft_id = f.aircraft_id
LEFT JOIN (
    SELECT flight_id, COUNT(*) AS allocated_seats
    FROM reservations
    WHERE status IN ('PENDING', 'CONFIRMED')
    GROUP BY flight_id
) alloc ON alloc.flight_id = f.flight_id;

CREATE VIEW reservation_history AS
SELECT
    r.reservation_id,
    r.customer_id,
    u.name AS customer_name,
    u.email AS customer_email,
    r.flight_id,
    f.flight_number,
    f.airline,
    o.airport_code AS origin_code,
    d.airport_code AS destination_code,
    f.departure_at,
    f.arrival_at,
    r.seat_number,
    r.status AS reservation_status,
    r.total_amount_cents,
    r.booked_at,
    p.payment_id,
    p.status AS payment_status,
    p.amount_cents AS payment_amount_cents,
    p.payment_date,
    p.transaction_reference
FROM reservations r
JOIN users u ON u.user_id = r.customer_id
JOIN flights f ON f.flight_id = r.flight_id
JOIN routes rt ON rt.route_id = f.route_id
JOIN airports o ON o.airport_id = rt.origin_airport_id
JOIN airports d ON d.airport_id = rt.destination_airport_id
LEFT JOIN payments p ON p.reservation_id = r.reservation_id;

PRAGMA user_version = 1;
