-- Final v1.0 read-only inspection queries. Run one numbered query at a time.
-- Open database/flights.db in DB Browser for SQLite and use Execute SQL.

-- 1. Confirm the database path and schema version.
PRAGMA database_list;
PRAGMA user_version;

-- 2. Base tables: expected 9, plus two derived query views.
SELECT type, name FROM sqlite_schema
WHERE type IN ('table','view') AND name NOT LIKE 'sqlite_%'
ORDER BY type,name;

-- 3. Account roles; password hashes are intentionally not selected.
SELECT user_id, name, email, role FROM users ORDER BY user_id;

-- 4. Dated flights and derived availability (one seat per active reservation).
SELECT flight_id, flight_number, origin_code, destination_code, airline,
       departure_at AS departure_utc, arrival_at AS arrival_utc,
       price_cents/100.0 AS price_CAD, status, capacity,
       allocated_seats, available_seats
FROM flight_availability ORDER BY flight_id;

-- 5. Search example; replace criteria with GUI inputs using bound parameters.
-- Published times and departure-date filtering are UTC in this model.
SELECT flight_id,flight_number,airline,departure_at,arrival_at,
       price_cents/100.0 AS price_CAD,available_seats
FROM flight_availability
WHERE origin_code='YYC' AND destination_code='YVR'
  AND airline='Prairie Demo Air'
  AND status='SCHEDULED'
  AND departure_at>CURRENT_TIMESTAMP
  AND available_seats>0
ORDER BY departure_at;

-- 6. Find the seeded first flight's UTC departure date for a date-search demo.
SELECT date(departure_at) AS example_search_date_utc
FROM flights WHERE flight_id=1;

-- 7. Reservations and their optional payment; failed/pending/cancelled included.
SELECT reservation_id,customer_name,customer_email,flight_number,
       origin_code,destination_code,seat_number,reservation_status,
       total_amount_cents/100.0 AS total_CAD,booked_at,
       payment_id,payment_status,transaction_reference
FROM reservation_history ORDER BY reservation_id;

-- 8. Customer 3's booking history. A Customer is a users row with role CUSTOMER.
SELECT * FROM reservation_history
WHERE customer_id=3 ORDER BY booked_at DESC;

-- 9. One row per reservation at most. Retries update the existing payment row.
SELECT payment_id,reservation_id,payment_method,status,
       amount_cents/100.0 AS amount_CAD,payment_date,transaction_reference
FROM payments ORDER BY payment_id;

-- 10. Valid promotional information today. Basis points -> decimal percent.
SELECT promotion_id,title,description,
       discount_basis_points/100.0 AS discount_percent,start_date,end_date
FROM promotions
WHERE date('now') BETWEEN start_date AND end_date
ORDER BY promotion_id;

-- 11. Demonstrate random eligible selection (does NOT mark anything as shown).
SELECT promotion_id,title,description,discount_basis_points/100.0 AS discount_percent
FROM promotions
WHERE date('now') BETWEEN start_date AND end_date
ORDER BY RANDOM() LIMIT 1;

-- 12. Per-customer monthly display history; EMPTY in the first-run demo seed.
SELECT cp.customer_promotion_id,u.email,cp.display_month,p.title,cp.shown_at
FROM customer_promotions cp
JOIN users u ON u.user_id=cp.customer_id
JOIN promotions p ON p.promotion_id=cp.promotion_id
ORDER BY cp.shown_at,cp.customer_id;

-- 13. Check whether customer 3 has seen a promotion in this UTC calendar month.
SELECT EXISTS(
  SELECT 1 FROM customer_promotions
  WHERE customer_id=3 AND display_month=strftime('%Y-%m','now')
) AS already_shown;

-- 14. Model constraints implemented by database triggers and indexes.
SELECT type,name,tbl_name FROM sqlite_schema
WHERE type IN ('trigger','index') AND name NOT LIKE 'sqlite_%'
ORDER BY type,tbl_name,name;

-- 15. Integrity: one row 'ok'; FK data audit: no rows.
PRAGMA integrity_check;
PRAGMA foreign_key_check;

-- 16. Connection settings. The application must set both ON before writing.
PRAGMA foreign_keys;
PRAGMA recursive_triggers;
