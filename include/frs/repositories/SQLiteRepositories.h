#pragma once
#include "frs/infrastructure/Database.h"

namespace frs {
class SQLiteUserRepository final : public UserRepository {
    Database& db_;
public:
    explicit SQLiteUserRepository(Database& db) : db_(db) {}
    std::shared_ptr<User> findByEmail(const std::string&) override;
    std::shared_ptr<User> findById(Id) override;
    std::shared_ptr<Customer> findCustomerById(Id) override;
    std::vector<Customer> listCustomers() override;
    std::shared_ptr<User> save(const User&) override;
};

class SQLiteFlightRepository final : public FlightRepository {
    Database& db_;
public:
    explicit SQLiteFlightRepository(Database& db) : db_(db) {}
    std::vector<Flight> search(const FlightSearch&) override;
    std::optional<Flight> findById(Id) override;
    std::vector<Flight> findSchedules(const std::string&) override;
    std::vector<Flight> listAll() override;
    Flight save(const Flight&) override;
    void deleteUnreferenced(Id) override;
    std::vector<std::string> occupiedSeats(Id, Id excludingReservation = 0) override;
};

class SQLiteReservationRepository final : public ReservationRepository {
    Database& db_;
public:
    explicit SQLiteReservationRepository(Database& db) : db_(db) {}
    std::optional<Reservation> findById(Id) override;
    std::vector<Reservation> findByCustomer(Id) override;
    std::vector<Reservation> findActiveByFlight(Id) override;
    bool existsForFlight(Id) override;
    Reservation save(const Reservation&) override;
    std::vector<ReservationHistory> history(std::optional<Id>) override;
};

class SQLitePaymentRepository final : public PaymentRepository {
    Database& db_;
public:
    explicit SQLitePaymentRepository(Database& db) : db_(db) {}
    std::optional<Payment> findByReservation(Id) override;
    Payment save(const Payment&) override;
};

class SQLiteFlightCatalogRepository final : public FlightCatalogRepository {
    Database& db_;
public:
    explicit SQLiteFlightCatalogRepository(Database& db) : db_(db) {}
    std::vector<Airport> listAirports() override;
    std::vector<Route> listRoutes() override;
    std::vector<Aircraft> listAircraft() override;
    Route saveRoute(const Route&) override;
    Aircraft saveAircraft(const Aircraft&) override;
    void removeUnreferencedRoute(Id) override;
    void removeUnreferencedAircraft(Id) override;
};

class SQLitePromotionRepository final : public PromotionRepository {
    Database& db_;
public:
    explicit SQLitePromotionRepository(Database& db) : db_(db) {}
    std::vector<Promotion> findActive(const std::string&) override;
    std::optional<CustomerPromotion> findDisplay(Id, const std::string&) override;
    CustomerPromotion saveDisplay(const CustomerPromotion&) override;
};
} // namespace frs
