#pragma once
#include "frs/repositories/Repositories.h"
#include <functional>

namespace frs {
using Clock=std::function<std::string()>;
struct Session { std::shared_ptr<User> activeUser; };
class LoginController {
    UserRepository& users_; Session& session_;
public:
    LoginController(UserRepository& u,Session& s):users_(u),session_(s){}
    std::shared_ptr<User> login(const std::string& email,const std::string& password);
    void logout();
};
class FlightSearchController {
    FlightRepository& flights_; FlightCatalogRepository& catalog_; ReservationRepository& reservations_; Session& session_; Clock clock_;
public:
    FlightSearchController(FlightRepository& f,FlightCatalogRepository& c,ReservationRepository& r,Session& s,Clock clock=utcNow):flights_(f),catalog_(c),reservations_(r),session_(s),clock_(std::move(clock)){}
    std::vector<Flight> searchFlights(const FlightSearch&);
    Flight viewFlightDetails(Id);
    std::vector<Flight> viewSchedules(const std::string& date);
    std::vector<Airport> listAirports();
    std::vector<std::string> availableSeats(Id flightId,Id excludingReservation=0);
};
class ReservationManagementController {
    UserRepository& users_; FlightRepository& flights_; ReservationRepository& reservations_;
    TransactionManager& transactions_; Session& session_; Clock clock_;
public:
    ReservationManagementController(UserRepository& u,FlightRepository& f,ReservationRepository& r,TransactionManager& t,Session& s,Clock clock=utcNow):users_(u),flights_(f),reservations_(r),transactions_(t),session_(s),clock_(std::move(clock)){}
    Reservation createReservation(Id customerId,Id flightId,const std::string& seat);
    Reservation modifyReservation(Id reservationId,Id newFlightId,const std::string& newSeat);
    void cancelReservation(Id);
    std::vector<ReservationHistory> getBookingHistory(std::optional<Id> customerId=std::nullopt);
    std::string generateConfirmation(Id);
};
class PaymentController {
    PaymentRepository& payments_; ReservationRepository& reservations_; FlightRepository& flights_;
    TransactionManager& transactions_; Session& session_; Clock clock_;
public:
    PaymentController(PaymentRepository& p,ReservationRepository& r,FlightRepository& f,TransactionManager& t,Session& s,Clock clock=utcNow):payments_(p),reservations_(r),flights_(f),transactions_(t),session_(s),clock_(std::move(clock)){}
    Payment simulatePayment(Id reservationId,const std::string& method,bool succeeds=true);
    std::optional<Payment> viewPayment(Id reservationId);
};
class CustomerManagementController {
    UserRepository& users_; Session& session_;
public:
    CustomerManagementController(UserRepository& u,Session& s):users_(u),session_(s){}
    Customer createCustomer(const std::string& name,const std::string& email,const std::string& password);
    Customer viewCustomer(Id);
    Customer updateCustomer(Id,const std::string& name,const std::string& email);
    std::vector<Customer> listCustomers();
};
class FlightManagementController {
    FlightRepository& flights_; FlightCatalogRepository& catalog_; ReservationRepository& reservations_;
    TransactionManager& transactions_; Session& session_; Clock clock_;
public:
    FlightManagementController(FlightRepository& f,FlightCatalogRepository& c,ReservationRepository& r,TransactionManager& t,Session& s,Clock clock=utcNow):flights_(f),catalog_(c),reservations_(r),transactions_(t),session_(s),clock_(std::move(clock)){}
    Flight addFlight(const Flight&);
    Flight updateFlight(const Flight&);
    void removeFlight(Id);
    std::vector<Flight> listFlights();
    std::vector<Airport> listAirports();
    std::vector<Aircraft> listAircraft();
    std::vector<Route> listRoutes();
    Aircraft addAircraft(const Aircraft&);
    Aircraft updateAircraft(const Aircraft&);
    void removeAircraft(Id);
    Route addRoute(const Route&);
    Route updateRoute(const Route&);
    void removeRoute(Id);
};
class PromotionController {
    PromotionRepository& promotions_; Session& session_; Clock clock_;
    std::function<std::size_t(std::size_t)> choose_;
public:
    PromotionController(PromotionRepository&,Session&,Clock clock=utcNow,std::function<std::size_t(std::size_t)> choose={});
    std::optional<Promotion> getMonthlyPromotion(Id customerId);
    void recordShown(Id customerId,Id promotionId);
};
} // namespace frs
