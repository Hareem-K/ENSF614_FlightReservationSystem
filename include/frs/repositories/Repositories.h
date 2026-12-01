#pragma once
#include "frs/domain/Models.h"

namespace frs {
class TransactionManager {
public:
    virtual ~TransactionManager()=default;
    virtual void begin()=0;
    virtual void commit()=0;
    virtual void rollback() noexcept=0;
};
class Transaction {
    TransactionManager& manager_; bool complete_=false;
public:
    explicit Transaction(TransactionManager& m):manager_(m){manager_.begin();}
    ~Transaction(){if(!complete_)manager_.rollback();}
    void commit(){manager_.commit();complete_=true;}
    Transaction(const Transaction&)=delete;
    Transaction& operator=(const Transaction&)=delete;
};
class UserRepository {
public:
    virtual ~UserRepository()=default;
    virtual std::shared_ptr<User> findByEmail(const std::string&)=0;
    virtual std::shared_ptr<User> findById(Id)=0;
    virtual std::shared_ptr<Customer> findCustomerById(Id)=0;
    virtual std::vector<Customer> listCustomers()=0;
    virtual std::shared_ptr<User> save(const User&)=0;
};
class FlightRepository {
public:
    virtual ~FlightRepository()=default;
    virtual std::vector<Flight> search(const FlightSearch&)=0;
    virtual std::optional<Flight> findById(Id)=0;
    virtual std::vector<Flight> findSchedules(const std::string& date)=0;
    virtual std::vector<Flight> listAll()=0;
    virtual Flight save(const Flight&)=0;
    virtual void deleteUnreferenced(Id)=0;
    virtual std::vector<std::string> occupiedSeats(Id flightId,Id excludingReservation=0)=0;
};
class ReservationRepository {
public:
    virtual ~ReservationRepository()=default;
    virtual std::optional<Reservation> findById(Id)=0;
    virtual std::vector<Reservation> findByCustomer(Id)=0;
    virtual std::vector<Reservation> findActiveByFlight(Id)=0;
    virtual bool existsForFlight(Id)=0;
    virtual Reservation save(const Reservation&)=0;
    virtual std::vector<ReservationHistory> history(std::optional<Id> customerId)=0;
};
class PaymentRepository {
public:
    virtual ~PaymentRepository()=default;
    virtual std::optional<Payment> findByReservation(Id)=0;
    virtual Payment save(const Payment&)=0;
};
class FlightCatalogRepository {
public:
    virtual ~FlightCatalogRepository()=default;
    virtual std::vector<Airport> listAirports()=0;
    virtual std::vector<Route> listRoutes()=0;
    virtual std::vector<Aircraft> listAircraft()=0;
    virtual Route saveRoute(const Route&)=0;
    virtual Aircraft saveAircraft(const Aircraft&)=0;
    virtual void removeUnreferencedRoute(Id)=0;
    virtual void removeUnreferencedAircraft(Id)=0;
};
class PromotionRepository {
public:
    virtual ~PromotionRepository()=default;
    virtual std::vector<Promotion> findActive(const std::string&)=0;
    virtual std::optional<CustomerPromotion> findDisplay(Id,const std::string&)=0;
    virtual CustomerPromotion saveDisplay(const CustomerPromotion&)=0;
};
} // namespace frs
