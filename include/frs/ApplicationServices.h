#pragma once
#include "frs/infrastructure/Database.h"
#include "frs/repositories/SQLiteRepositories.h"
#include "frs/controllers/Controllers.h"

namespace frs {
// Composition root: one SQLite connection and one authenticated desktop session.
// Destruction order keeps repositories/controllers alive only while DB is alive.
class ApplicationServices {
public:
    Database database;
    Session session;
    SQLiteUserRepository users;
    SQLiteFlightRepository flights;
    SQLiteReservationRepository reservations;
    SQLitePaymentRepository payments;
    SQLiteFlightCatalogRepository catalog;
    SQLitePromotionRepository promotions;
    LoginController login;
    FlightSearchController search;
    ReservationManagementController bookings;
    PaymentController payment;
    CustomerManagementController customers;
    FlightManagementController management;
    PromotionController promotion;

    explicit ApplicationServices(const std::filesystem::path& path,Clock clock=utcNow)
        :database(path),users(database),flights(database),reservations(database),payments(database),
        catalog(database),promotions(database),login(users,session),search(flights,catalog,reservations,session,clock),
        bookings(users,flights,reservations,database,session,clock),
        payment(payments,reservations,flights,database,session,clock),customers(users,session),
        management(flights,catalog,reservations,database,session,clock),promotion(promotions,session,clock){}
};
}
