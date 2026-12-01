#pragma once

#include "frs/controllers/Controllers.h"
#include <QDialog>
#include <QMainWindow>
#include <QWidget>
#include <functional>
#include <optional>
#include <string>
#include <vector>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QShowEvent;
class QStackedWidget;
class QTabWidget;
class QTableWidget;

namespace frs::ui {

using RefreshCallback = std::function<void()>;

class LoginView final : public QWidget {
    LoginController& controller_;
    RefreshCallback authenticated_;
    QLineEdit* email_ = nullptr;
    QLineEdit* password_ = nullptr;
    QLabel* error_ = nullptr;
    void submit();
public:
    LoginView(LoginController&, RefreshCallback authenticated, QWidget* parent = nullptr);
    void clearCredentials();
    void focusEmail();
};

class BookingView final : public QDialog {
    FlightSearchController& search_;
    ReservationManagementController& reservations_;
    CustomerManagementController& customers_;
    Session& session_;
    std::optional<ReservationHistory> editing_;
    std::vector<Flight> flights_;
    QComboBox* customer_ = nullptr;
    QComboBox* flight_ = nullptr;
    QComboBox* seat_ = nullptr;
    QLabel* summary_ = nullptr;
    QPushButton* save_ = nullptr;
    std::optional<Reservation> result_;
    void updateSeats();
    void save();
public:
    BookingView(FlightSearchController&, ReservationManagementController&,
                CustomerManagementController&, Session&, Id initialFlightId,
                std::optional<ReservationHistory> editing = std::nullopt,
                QWidget* parent = nullptr);
    const std::optional<Reservation>& resultReservation() const { return result_; }
};

class PaymentView final : public QDialog {
    PaymentController& controller_;
    ReservationHistory booking_;
    QComboBox* method_ = nullptr;
    QComboBox* outcome_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* simulate_ = nullptr;
    void simulate();
public:
    PaymentView(PaymentController&, const ReservationHistory&, QWidget* parent = nullptr);
};

class FlightSearchView final : public QWidget {
    FlightSearchController& search_;
    ReservationManagementController& reservations_;
    CustomerManagementController& customers_;
    Session& session_;
    RefreshCallback changed_;
    QComboBox* origin_ = nullptr;
    QComboBox* destination_ = nullptr;
    QCheckBox* useDate_ = nullptr;
    QDateEdit* date_ = nullptr;
    QLineEdit* airline_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* results_ = nullptr;
    QPushButton* book_ = nullptr;
    QPushButton* details_ = nullptr;
    std::vector<Flight> flights_;
    bool scheduleMode_ = false;
    void loadAirports();
    void runSearch();
    void fillTable();
    void updateActions();
    const Flight* selectedFlight() const;
    void bookSelected();
    void showDetails();
public:
    FlightSearchView(FlightSearchController&, ReservationManagementController&,
                     CustomerManagementController&, Session&, RefreshCallback changed,
                     QWidget* parent = nullptr);
    void refresh();
};

class ReservationView final : public QWidget {
    ReservationManagementController& reservations_;
    FlightSearchController& search_;
    PaymentController& payments_;
    CustomerManagementController& customers_;
    Session& session_;
    RefreshCallback changed_;
    QComboBox* customerFilter_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* summary_ = nullptr;
    QPushButton* modify_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QPushButton* pay_ = nullptr;
    QPushButton* confirmation_ = nullptr;
    std::vector<ReservationHistory> history_;
    const ReservationHistory* selectedBooking() const;
    void updateActions();
    void modifySelected();
    void cancelSelected();
    void paySelected();
    void showConfirmation();
public:
    ReservationView(ReservationManagementController&, FlightSearchController&,
                    PaymentController&, CustomerManagementController&, Session&,
                    RefreshCallback changed, QWidget* parent = nullptr);
    void refresh();
};

class CustomerManagementView final : public QWidget {
    CustomerManagementController& controller_;
    Session& session_;
    RefreshCallback changed_;
    QTableWidget* table_ = nullptr;
    QLineEdit* name_ = nullptr;
    QLineEdit* email_ = nullptr;
    QPushButton* edit_ = nullptr;
    std::vector<Customer> customers_;
    void saveProfile();
    void editCustomer(bool create);
public:
    CustomerManagementView(CustomerManagementController&, Session&,
                           RefreshCallback changed, QWidget* parent = nullptr);
    void refresh();
};

class AdminView final : public QWidget {
    FlightManagementController& controller_;
    RefreshCallback changed_;
    QTableWidget* flightsTable_ = nullptr;
    QTableWidget* routesTable_ = nullptr;
    QTableWidget* aircraftTable_ = nullptr;
    QPushButton* editFlight_ = nullptr;
    QPushButton* removeFlight_ = nullptr;
    QPushButton* editRoute_ = nullptr;
    QPushButton* removeRoute_ = nullptr;
    QPushButton* editAircraft_ = nullptr;
    QPushButton* removeAircraft_ = nullptr;
    std::vector<Flight> flights_;
    std::vector<Route> routes_;
    std::vector<Aircraft> aircraft_;
    std::vector<Airport> airports_;
    void updateActions();
    void editFlight(bool create);
    void editRoute(bool create);
    void editAircraft(bool create);
    void removeFlight();
    void removeRoute();
    void removeAircraft();
public:
    AdminView(FlightManagementController&, RefreshCallback changed,
              QWidget* parent = nullptr);
    void refresh();
};

class PromotionView final : public QDialog {
    bool shown_ = false;
protected:
    void showEvent(QShowEvent*) override;
public:
    explicit PromotionView(const Promotion&, QWidget* parent = nullptr);
    bool wasShown() const { return shown_; }
};

class MainWindow final : public QMainWindow {
    LoginController& loginController_;
    FlightSearchController& searchController_;
    ReservationManagementController& reservationController_;
    PaymentController& paymentController_;
    CustomerManagementController& customerController_;
    FlightManagementController& adminController_;
    PromotionController& promotionController_;
    Session& session_;
    std::string databasePath_;
    QStackedWidget* pages_ = nullptr;
    LoginView* login_ = nullptr;
    QWidget* workspace_ = nullptr;
    QLabel* userName_ = nullptr;
    QLabel* userEmail_ = nullptr;
    FlightSearchView* searchView_ = nullptr;
    ReservationView* reservationView_ = nullptr;
    CustomerManagementView* customerView_ = nullptr;
    AdminView* adminView_ = nullptr;
    void showWorkspace();
    void signOut();
    void showMonthlyPromotion(Id customerId);
    void discardWorkspace();
public:
    MainWindow(LoginController&, FlightSearchController&,
               ReservationManagementController&, PaymentController&,
               CustomerManagementController&, FlightManagementController&,
               PromotionController&, Session&, const std::string& databasePath,
               QWidget* parent = nullptr);
    void refreshAll();
};

} // namespace frs::ui
