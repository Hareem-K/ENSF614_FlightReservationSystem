-- ENSF 614 final v1.0 demonstration seed. Run only after schema.sql in a fresh DB.
-- Every account uses a real salted PBKDF2-HMAC-SHA256 hash (600,000 iterations).
-- Demo credentials are in README.md; these are fictional course-project accounts.
-- Dates are relative to the UTC setup day, keeping the sample flights usable.
-- Amounts are CAD cents; percentages are hundredths of one percent (basis points).
-- Aircraft are deliberately small fictional demo models so capacity tests are clear.
-- Insert through the declared PENDING -> result lifecycle; never bypass triggers.

INSERT INTO users(user_id,name,email,password_hash,role) VALUES
    (1, 'Demo Administrator', 'admin@frs.example', 'pbkdf2_sha256$600000$xYyM/dE0pjTc/aR5monnIA==$DoeMlVuIrTymKlur1al/NoUMfUqGWh+EMcS6IbogMj0=', 'ADMIN'),
    (2, 'Demo Flight Agent', 'agent@frs.example', 'pbkdf2_sha256$600000$DUCa4cine8jb1+QX0mU42Q==$D0cI1GYp3A1UwpXhhQrejh5G13ga9Oj6lsGJqmYKDs4=', 'FLIGHT_AGENT'),
    (3, 'Aisha Rahman', 'customer1@frs.example', 'pbkdf2_sha256$600000$0RwYTq+k6HJC4XbcX1acNg==$2t+oSNuMQvbjy2N0q0TXnAx5PNgHxqKg7tbykRylDwo=', 'CUSTOMER'),
    (4, 'Lucas Chen', 'customer2@frs.example', 'pbkdf2_sha256$600000$V2BycaoVR3yx1CI2P9lVKA==$4mjP4MStbnq3jvZQmbWQIbx+Gk7bUhvRjdUYEeglx4c=', 'CUSTOMER');

INSERT INTO airports(airport_id,airport_code,airport_name,city,country) VALUES
    (1,'YYC','Calgary International Airport','Calgary','Canada'),
    (2,'YVR','Vancouver International Airport','Vancouver','Canada'),
    (3,'YEG','Edmonton International Airport','Edmonton','Canada'),
    (4,'YYZ','Toronto Pearson International Airport','Toronto','Canada'),
    (5,'DEN','Denver International Airport','Denver','United States');

INSERT INTO aircraft(aircraft_id,model,capacity,registration_number) VALUES
    (1,'Demo Aircraft A',6,'DEMO-A'),
    (2,'Demo Aircraft B',8,'DEMO-B'),
    (3,'Demo Aircraft C',12,'DEMO-C');

INSERT INTO routes(route_id,origin_airport_id,destination_airport_id,distance_km,estimated_duration_minutes) VALUES
    (1,1,2,675.0,90),
    (2,2,1,675.0,90),
    (3,1,4,2685.0,240),
    (4,1,5,1228.0,150);

INSERT INTO flights(flight_id,flight_number,airline,route_id,aircraft_id,departure_at,arrival_at,price_cents,status) VALUES
    (1,'FR101','Prairie Demo Air',1,1,datetime('now','start of day','+7 days','+10 hours'),datetime('now','start of day','+7 days','+11 hours','+30 minutes'),24900,'SCHEDULED'),
    (2,'FR102','Prairie Demo Air',1,2,datetime('now','start of day','+8 days','+10 hours'),datetime('now','start of day','+8 days','+11 hours','+30 minutes'),24900,'SCHEDULED'),
    (3,'FR201','Prairie Demo Air',3,3,datetime('now','start of day','+9 days','+10 hours'),datetime('now','start of day','+9 days','+14 hours'),42900,'SCHEDULED'),
    (4,'FR301','Northern Demo',4,2,datetime('now','start of day','+10 days','+10 hours'),datetime('now','start of day','+10 days','+12 hours','+30 minutes'),31500,'SCHEDULED'),
    (5,'FR401','Northern Demo',2,1,datetime('now','start of day','-7 days','+10 hours'),datetime('now','start of day','-7 days','+11 hours','+30 minutes'),23800,'SCHEDULED'),
    (6,'FR402','Northern Demo',2,1,datetime('now','start of day','+11 days','+10 hours'),datetime('now','start of day','+11 days','+11 hours','+30 minutes'),23800,'CANCELLED'),
    (7,'FR103','Prairie Demo Air',1,2,datetime('now','start of day','+12 days','+10 hours'),datetime('now','start of day','+12 days','+11 hours','+30 minutes'),24900,'SCHEDULED'),
    (8,'FR104','Prairie Demo Air',1,2,datetime('now','start of day','+13 days','+10 hours'),datetime('now','start of day','+13 days','+11 hours','+30 minutes'),29900,'SCHEDULED');

INSERT INTO reservations(reservation_id,customer_id,flight_id,seat_number,status,total_amount_cents,booked_at) VALUES
    (1,3,1,'1','PENDING',24900,datetime('now','-2 days')),
    (2,4,1,'2','PENDING',24900,datetime('now','-1 day')),
    (3,3,3,'1','PENDING',42900,datetime('now','-2 days')),
    (4,4,4,'1','PENDING',31500,datetime('now','-3 days')),
    (5,3,5,'1','PENDING',23800,datetime('now','-12 days')),
    (6,4,2,'3','PENDING',24900,datetime('now','-1 day'));

INSERT INTO payments(payment_id,reservation_id,amount_cents,payment_method,status) VALUES
    (1,1,24900,'CREDIT_CARD','PENDING'),
    (2,3,42900,'DEBIT_CARD','PENDING'),
    (3,5,23800,'CREDIT_CARD','PENDING'),
    (4,2,24900,'CREDIT_CARD','PENDING');

-- The SUCCESSFUL updates automatically confirm reservations 1 and 5.
UPDATE payments SET status='SUCCESSFUL',payment_date=datetime('now','-2 days','+1 hour'),transaction_reference='DEMO-SUCCESS-001'
WHERE payment_id=1;
UPDATE payments SET status='FAILED',payment_date=datetime('now','-2 days','+1 hour'),transaction_reference=NULL
WHERE payment_id=2;
UPDATE payments SET status='SUCCESSFUL',payment_date=datetime('now','-12 days','+1 hour'),transaction_reference='DEMO-SUCCESS-003'
WHERE payment_id=3;
UPDATE reservations SET status='CANCELLED' WHERE reservation_id=4;
UPDATE flights SET status='COMPLETED' WHERE flight_id=5;

INSERT INTO promotions(promotion_id,title,description,discount_basis_points,start_date,end_date) VALUES
    (1,'Monthly Welcome','A fictional monthly travel offer for the course demonstration.',1000,date('now','start of year'),date('now','start of year','+2 years','-1 day')),
    (2,'Student Travel','A fictional student travel promotion; offer information only.',1500,date('now','start of year'),date('now','start of year','+2 years','-1 day')),
    (3,'Seasonal Offer','A fictional promotion valid during the setup month.',2000,date('now','start of month'),date('now','start of month','+1 month','-1 day'));

-- Intentionally no INSERT into customer_promotions.
-- Each demo customer can receive their first monthly promotion when the GUI runs.
