PRAGMA foreign_keys = ON;

-- Users
INSERT INTO users (username, password_hash, role, is_active, created_at) VALUES
    ('customer1', 'HASH_customer1_demo', 'CUSTOMER', 1, '2026-09-01 10:00:00'),
    ('customer2', 'HASH_customer2_demo', 'CUSTOMER', 1, '2026-09-05 14:30:00'),
    ('customer3', 'HASH_customer3_demo', 'CUSTOMER', 0, '2026-09-10 09:15:00'),
    ('agent1', 'HASH_agent1_demo', 'FLIGHT_AGENT', 1, '2026-08-20 08:00:00'),
    ('admin1', 'HASH_admin1_demo', 'ADMIN', 1, '2026-08-15 08:00:00');

-- Customers
INSERT INTO customers (user_id, first_name, last_name, email, phone, created_at) VALUES
    (1, 'Aisha', 'Rahman', 'aisha.rahman@example.com', '+1-403-555-0101', '2026-09-01 10:05:00'),
    (2, 'Lucas', 'Chen', 'lucas.chen@example.com', '+1-403-555-0102', '2026-09-05 14:35:00'),
    (3, 'Marta', 'Silva', 'marta.silva@example.com', NULL, '2026-09-10 09:20:00'),
    (NULL, 'Guest', 'Traveler', 'guest.traveler@example.com', '+1-403-555-0199', '2026-09-12 12:00:00');

-- Airports
INSERT INTO airports (airport_code, name, city, country) VALUES
    ('YYC', 'Calgary International Airport', 'Calgary', 'Canada'),
    ('YVR', 'Vancouver International Airport', 'Vancouver', 'Canada'),
    ('YEG', 'Edmonton International Airport', 'Edmonton', 'Canada'),
    ('YYZ', 'Toronto Pearson International Airport', 'Toronto', 'Canada'),
    ('DEN', 'Denver International Airport', 'Denver', 'United States'),
    ('LHR', 'Heathrow Airport', 'London', 'United Kingdom');

-- Aircraft
INSERT INTO aircraft (model, registration, capacity, is_active) VALUES
    ('Boeing 737-800', 'C-FABC', 189, 1),
    ('Airbus A220-300', 'C-GYCD', 145, 1),
    ('Boeing 787-9', 'C-FDRE', 290, 1),
    ('Embraer E175', 'C-GEMU', 76, 0);

-- Routes
INSERT INTO routes (origin_code, destination_code, distance_km) VALUES
    ('YYC', 'YVR', 675),
    ('YYC', 'YYZ', 2685),
    ('YYC', 'DEN', 1228),
    ('YVR', 'YYC', 675),
    ('YYZ', 'LHR', 5700),
    ('YEG', 'YVR', 1160);

-- Flights
INSERT INTO flights (flight_number, route_id, aircraft_id, airline, departure_time, arrival_time, price_cents, status) VALUES
    ('AC221', 1, 2, 'Air Canada', '2026-12-10 08:30:00', '2026-12-10 09:45:00', 24900, 'SCHEDULED'),
    ('AC141', 2, 1, 'Air Canada', '2026-12-12 16:15:00', '2026-12-12 22:05:00', 42900, 'DELAYED'),
    ('WS510', 3, 1, 'WestJet', '2026-12-15 11:00:00', '2026-12-15 13:20:00', 31500, 'SCHEDULED'),
    ('AC231', 4, 2, 'Air Canada', '2026-11-20 07:45:00', '2026-11-20 09:15:00', 23800, 'COMPLETED'),
    ('AC855', 5, 3, 'Air Canada', '2026-12-20 20:30:00', '2026-12-21 08:45:00', 112500, 'SCHEDULED'),
    ('WS334', 6, 4, 'WestJet', '2026-12-18 14:10:00', '2026-12-18 15:35:00', 19700, 'CANCELLED');

-- Reservations
INSERT INTO reservations (booking_reference, customer_id, flight_id, seats, total_amount_cents, status, created_at, updated_at) VALUES
    ('YYCAV1', 1, 1, 2, 49800, 'CONFIRMED', '2026-11-25 09:00:00', '2026-11-25 09:05:00'),
    ('YYCAV2', 2, 2, 1, 42900, 'PENDING_PAYMENT', '2026-11-26 12:30:00', '2026-11-26 12:30:00'),
    ('YYCAV3', 1, 3, 3, 94500, 'CONFIRMED', '2026-11-27 16:45:00', '2026-11-27 16:55:00'),
    ('YYCAV4', 3, 4, 1, 23800, 'CANCELLED', '2026-10-30 10:10:00', '2026-11-01 13:20:00'),
    ('YYCAV5', 4, 5, 2, 225000, 'PENDING_PAYMENT', '2026-11-28 18:25:00', '2026-11-28 18:25:00'),
    ('YYCAV6', 2, 6, 1, 19700, 'CANCELLED', '2026-11-29 07:40:00', '2026-11-29 08:05:00');

-- Payments
INSERT INTO payments (reservation_id, amount_cents, payment_method, transaction_reference, status, failure_reason, created_at) VALUES
    (1, 49800, 'CREDIT_CARD', 'TXN-20261125-0001', 'SUCCESSFUL', NULL, '2026-11-25 09:05:00'),
    (3, 94500, 'DEBIT_CARD', 'TXN-20261127-0002', 'SUCCESSFUL', NULL, '2026-11-27 16:55:00'),
    (2, 42900, 'CREDIT_CARD', 'TXN-20261126-0003', 'FAILED', 'Card declined', '2026-11-26 12:31:00'),
    (4, 23800, 'PAYPAL', 'TXN-20261030-0004', 'FAILED', 'Payment authorization expired', '2026-10-30 10:12:00');

-- Promotions
INSERT INTO promotions (title, description, discount_percent, valid_from, valid_until, is_active) VALUES
    ('Holiday Escape', 'Save on selected Canadian and international flights for the December travel period.', 20, '2026-11-20', '2026-12-31', 1),
    ('Student Fare', 'Discounted fares for students with valid identification.', 15, '2026-09-01', '2026-12-31', 1),
    ('Winter Flash Sale', 'Limited-time winter fare promotion.', 30, '2026-12-01', '2026-12-07', 1),
    ('Spring Preview', 'Advance savings for spring travel bookings.', 10, '2027-01-15', '2027-03-31', 0),
    ('Autumn 2026 Sale', 'Previously active promotion for autumn travel.', 25, '2026-09-01', '2026-10-31', 0);

-- Monthly promotion display
INSERT INTO monthly_promotion_display (year_month, promotion_id, displayed_at) VALUES
    ('2026-11', 1, '2026-11-01 00:05:00'),
    ('2026-12', 3, '2026-12-01 00:05:00'),
    ('2027-01', 4, '2027-01-15 00:05:00');