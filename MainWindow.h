#pragma once
#include "Controllers.h"
#include <QMainWindow>
#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QTabWidget>
#include <QLabel>
#include <memory>

class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(AuthController& authCtrl, QWidget* parent = nullptr);
    std::unique_ptr<User> takeUser() { return std::move(loggedInUser_); }

private slots:
    void onLoginClicked();

private:
    AuthController& authCtrl_;
    QLineEdit* usernameEdit_;
    QLineEdit* passwordEdit_;
    std::unique_ptr<User> loggedInUser_;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(std::unique_ptr<User> user,
               FlightSearchController& searchCtrl,
               BookingController& bookingCtrl,
               PaymentController& paymentCtrl,
               CustomerController& customerCtrl,
               AdminFlightController& adminCtrl,
               QWidget* parent = nullptr);

    void showPromotionIfAvailable(const std::optional<Promotion>& promo);

private slots:
    void onSearchFlights();
    void onBookSelectedFlight();
    void onRefreshReservations();
    void onModifyReservation();
    void onCancelReservation();
    void onViewConfirmationAndPayment();
    void onSaveCustomerProfile();
    void onAddFlight();
    void onUpdateFlight();
    void onDeleteFlight();
    void onFlightAdminRowSelected(int row, int col);

private:
    void setupUi();
    void buildFlightsTab(QWidget* tab);
    void buildReservationsTab(QWidget* tab);
    void buildCustomersTab(QWidget* tab);
    void buildAdminFlightsTab(QWidget* tab);

    void populateFlightsTable(const std::vector<Flight>& flights);
    void populateReservationsTable(const std::vector<Reservation>& reservations);
    void populateCustomersTable();
    void populateAdminFlightsTable();

    int resolveActiveCustomerId() const;

    std::unique_ptr<User> user_;
    FlightSearchController& searchCtrl_;
    BookingController& bookingCtrl_;
    PaymentController& paymentCtrl_;
    CustomerController& customerCtrl_;
    AdminFlightController& adminCtrl_;

    QTabWidget* tabs_ = nullptr;

    // Flights tab
    QLineEdit* originEdit_ = nullptr;
    QLineEdit* destEdit_ = nullptr;
    QLineEdit* dateEdit_ = nullptr;
    QLineEdit* airlineEdit_ = nullptr;
    QTableWidget* flightsTable_ = nullptr;
    QComboBox* bookingCustomerCombo_ = nullptr;
    QSpinBox* seatsSpin_ = nullptr;
    QComboBox* payMethodCombo_ = nullptr;
    QLineEdit* payAccountEdit_ = nullptr;

    // Reservations tab
    QTableWidget* reservationsTable_ = nullptr;
    QSpinBox* modifySeatsSpin_ = nullptr;

    // Customers tab
    QLineEdit* custNameEdit_ = nullptr;
    QLineEdit* custEmailEdit_ = nullptr;
    QLineEdit* custPhoneEdit_ = nullptr;
    QLineEdit* custPassportEdit_ = nullptr;
    QLineEdit* custNewUsernameEdit_ = nullptr;
    QLineEdit* custNewPasswordEdit_ = nullptr;
    QTableWidget* customersTable_ = nullptr;
    int selectedCustomerId_ = 0;

    // Admin Flights tab
    int selectedAdminFlightId_ = 0;
    QLineEdit* admFlightNumEdit_ = nullptr;
    QLineEdit* admAirlineEdit_ = nullptr;
    QLineEdit* admOriginEdit_ = nullptr;
    QLineEdit* admDestEdit_ = nullptr;
    QLineEdit* admDateEdit_ = nullptr;
    QLineEdit* admDepTimeEdit_ = nullptr;
    QLineEdit* admArrTimeEdit_ = nullptr;
    QLineEdit* admAircraftEdit_ = nullptr;
    QSpinBox* admTotalSeatsSpin_ = nullptr;
    QSpinBox* admAvailSeatsSpin_ = nullptr;
    QDoubleSpinBox* admPriceSpin_ = nullptr;
    QTableWidget* adminFlightsTable_ = nullptr;
};
