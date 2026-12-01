#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QMessageBox>
#include <QHeaderView>
#include <sstream>
#include <iomanip>

namespace {
std::string formatMoney(double val) {
    std::ostringstream oss;
    oss << "$" << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

std::string statusToString(ReservationStatus s) {
    switch (s) {
    case ReservationStatus::Confirmed: return "Confirmed";
    case ReservationStatus::Modified: return "Modified";
    case ReservationStatus::Cancelled: return "Cancelled";
    }
    return "Confirmed";
}
} // namespace

LoginDialog::LoginDialog(AuthController& authCtrl, QWidget* parent)
    : QDialog(parent), authCtrl_(authCtrl) {
    setWindowTitle("Flight Reservation System — Login");
    setMinimumWidth(380);

    auto* layout = new QVBoxLayout(this);
    auto* hint = new QLabel(
        "<b>Demo Accounts (password: <code>pass123</code>):</b><br>"
        "• Customer: <code>customer</code><br>"
        "• Flight Agent: <code>agent</code><br>"
        "• System Admin: <code>admin</code>", this);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto* form = new QFormLayout();
    usernameEdit_ = new QLineEdit(this);
    usernameEdit_->setPlaceholderText("Enter username");
    passwordEdit_ = new QLineEdit(this);
    passwordEdit_->setEchoMode(QLineEdit::Password);
    passwordEdit_->setPlaceholderText("Enter password");

    form->addRow("Username:", usernameEdit_);
    form->addRow("Password:", passwordEdit_);
    layout->addLayout(form);

    auto* btnLayout = new QHBoxLayout();
    auto* loginBtn = new QPushButton("Sign In", this);
    auto* cancelBtn = new QPushButton("Exit", this);
    btnLayout->addStretch();
    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(loginBtn);
    layout->addLayout(btnLayout);

    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void LoginDialog::onLoginClicked() {
    auto u = authCtrl_.login(usernameEdit_->text().trimmed().toStdString(),
                            passwordEdit_->text().trimmed().toStdString());
    if (!u) {
        QMessageBox::warning(this, "Login Failed", "Invalid username or password.");
        return;
    }
    loggedInUser_ = std::move(u);
    accept();
}

MainWindow::MainWindow(std::unique_ptr<User> user,
                       FlightSearchController& searchCtrl,
                       BookingController& bookingCtrl,
                       PaymentController& paymentCtrl,
                       CustomerController& customerCtrl,
                       AdminFlightController& adminCtrl,
                       QWidget* parent)
    : QMainWindow(parent),
      user_(std::move(user)),
      searchCtrl_(searchCtrl),
      bookingCtrl_(bookingCtrl),
      paymentCtrl_(paymentCtrl),
      customerCtrl_(customerCtrl),
      adminCtrl_(adminCtrl) {
    setWindowTitle(QString("Flight Reservation System — %1 (%2)")
                       .arg(QString::fromStdString(user_->username()),
                            QString::fromStdString(user_->roleName())));
    resize(1050, 680);
    setupUi();
    onSearchFlights();
    onRefreshReservations();
    populateCustomersTable();
    if (user_->canManageFlights()) {
        populateAdminFlightsTable();
    }
}

void MainWindow::showPromotionIfAvailable(const std::optional<Promotion>& promo) {
    if (!promo.has_value()) return;
    QMessageBox msg(this);
    msg.setWindowTitle("Monthly Promotional Offer");
    msg.setIcon(QMessageBox::Information);
    msg.setText(QString("<b>%1 (%2% Off)</b><br><br>%3")
                    .arg(QString::fromStdString(promo->title))
                    .arg(promo->discountPercent)
                    .arg(QString::fromStdString(promo->description)));
    msg.exec();
}

void MainWindow::setupUi() {
    tabs_ = new QTabWidget(this);
    setCentralWidget(tabs_);

    auto* flightsTab = new QWidget(this);
    auto* resTab = new QWidget(this);
    auto* custTab = new QWidget(this);

    buildFlightsTab(flightsTab);
    buildReservationsTab(resTab);
    buildCustomersTab(custTab);

    tabs_->addTab(flightsTab, "Flights & Booking");
    tabs_->addTab(resTab, "Reservations");
    tabs_->addTab(custTab, "Customers");

    if (user_->canManageFlights()) {
        auto* adminTab = new QWidget(this);
        buildAdminFlightsTab(adminTab);
        tabs_->addTab(adminTab, "Manage Flights (Admin)");
    }
}

void MainWindow::buildFlightsTab(QWidget* tab) {
    auto* mainLayout = new QVBoxLayout(tab);

    auto* filterGroup = new QGroupBox("Search Flights", tab);
    auto* filterLayout = new QHBoxLayout(filterGroup);
    originEdit_ = new QLineEdit(filterGroup);
    originEdit_->setPlaceholderText("Origin (e.g. YYC)");
    destEdit_ = new QLineEdit(filterGroup);
    destEdit_->setPlaceholderText("Destination (e.g. YYZ)");
    dateEdit_ = new QLineEdit(filterGroup);
    dateEdit_->setPlaceholderText("Date YYYY-MM-DD");
    airlineEdit_ = new QLineEdit(filterGroup);
    airlineEdit_->setPlaceholderText("Airline");
    auto* searchBtn = new QPushButton("Search", filterGroup);
    auto* resetBtn = new QPushButton("Show All", filterGroup);

    filterLayout->addWidget(originEdit_);
    filterLayout->addWidget(destEdit_);
    filterLayout->addWidget(dateEdit_);
    filterLayout->addWidget(airlineEdit_);
    filterLayout->addWidget(searchBtn);
    filterLayout->addWidget(resetBtn);
    mainLayout->addWidget(filterGroup);

    flightsTable_ = new QTableWidget(0, 9, tab);
    flightsTable_->setHorizontalHeaderLabels(
        {"ID", "Flight #", "Airline", "Route", "Date", "Depart - Arrive", "Aircraft", "Seats Left", "Price"});
    flightsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    flightsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    flightsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    flightsTable_->horizontalHeader()->setStretchLastSection(true);
    mainLayout->addWidget(flightsTable_);

    auto* bookGroup = new QGroupBox("Book Selected Flight & Simulated Payment", tab);
    auto* bookLayout = new QHBoxLayout(bookGroup);

    bookingCustomerCombo_ = new QComboBox(bookGroup);
    if (user_->role() == UserRole::Customer) {
        auto prof = customerCtrl_.getProfileForUser(*user_);
        if (prof.has_value()) {
            bookingCustomerCombo_->addItem(QString::fromStdString(prof->fullName), prof->id);
        }
        bookingCustomerCombo_->setEnabled(false);
    } else {
        for (const auto& c : customerCtrl_.listCustomers()) {
            bookingCustomerCombo_->addItem(
                QString("%1 (%2)").arg(QString::fromStdString(c.fullName), QString::fromStdString(c.email)),
                c.id);
        }
    }

    seatsSpin_ = new QSpinBox(bookGroup);
    seatsSpin_->setRange(1, 20);
    seatsSpin_->setValue(1);

    payMethodCombo_ = new QComboBox(bookGroup);
    payMethodCombo_->addItems({"Simulated Credit Card", "Simulated Debit Card", "Simulated Travel Voucher"});

    payAccountEdit_ = new QLineEdit(bookGroup);
    payAccountEdit_->setPlaceholderText("Simulated card/acct (e.g. 4111222233334444)");

    auto* bookBtn = new QPushButton("Book & Pay", bookGroup);

    bookLayout->addWidget(new QLabel("Passenger:", bookGroup));
    bookLayout->addWidget(bookingCustomerCombo_);
    bookLayout->addWidget(new QLabel("Seats:", bookGroup));
    bookLayout->addWidget(seatsSpin_);
    bookLayout->addWidget(payMethodCombo_);
    bookLayout->addWidget(payAccountEdit_);
    bookLayout->addWidget(bookBtn);
    mainLayout->addWidget(bookGroup);

    connect(searchBtn, &QPushButton::clicked, this, &MainWindow::onSearchFlights);
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        originEdit_->clear();
        destEdit_->clear();
        dateEdit_->clear();
        airlineEdit_->clear();
        onSearchFlights();
    });
    connect(bookBtn, &QPushButton::clicked, this, &MainWindow::onBookSelectedFlight);
}

void MainWindow::buildReservationsTab(QWidget* tab) {
    auto* layout = new QVBoxLayout(tab);

    reservationsTable_ = new QTableWidget(0, 8, tab);
    reservationsTable_->setHorizontalHeaderLabels(
        {"ID", "Confirmation", "Passenger", "Flight", "Seats", "Total", "Status", "Booked At"});
    reservationsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    reservationsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    reservationsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    reservationsTable_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(reservationsTable_);

    auto* actions = new QHBoxLayout();
    modifySeatsSpin_ = new QSpinBox(tab);
    modifySeatsSpin_->setRange(1, 20);
    modifySeatsSpin_->setValue(1);

    auto* modifyBtn = new QPushButton("Modify Seats", tab);
    auto* cancelBtn = new QPushButton("Cancel Reservation", tab);
    auto* detailBtn = new QPushButton("Confirmation & Payment Record", tab);
    auto* refreshBtn = new QPushButton("Refresh", tab);

    actions->addWidget(new QLabel("New Seat Count:", tab));
    actions->addWidget(modifySeatsSpin_);
    actions->addWidget(modifyBtn);
    actions->addWidget(cancelBtn);
    actions->addWidget(detailBtn);
    actions->addStretch();
    actions->addWidget(refreshBtn);
    layout->addLayout(actions);

    connect(modifyBtn, &QPushButton::clicked, this, &MainWindow::onModifyReservation);
    connect(cancelBtn, &QPushButton::clicked, this, &MainWindow::onCancelReservation);
    connect(detailBtn, &QPushButton::clicked, this, &MainWindow::onViewConfirmationAndPayment);
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::onRefreshReservations);
}

void MainWindow::buildCustomersTab(QWidget* tab) {
    auto* layout = new QHBoxLayout(tab);

    auto* formGroup = new QGroupBox("Customer Profile", tab);
    auto* form = new QFormLayout(formGroup);

    custNameEdit_ = new QLineEdit(formGroup);
    custEmailEdit_ = new QLineEdit(formGroup);
    custPhoneEdit_ = new QLineEdit(formGroup);
    custPassportEdit_ = new QLineEdit(formGroup);
    custNewUsernameEdit_ = new QLineEdit(formGroup);
    custNewUsernameEdit_->setPlaceholderText("Optional login username");
    custNewPasswordEdit_ = new QLineEdit(formGroup);
    custNewPasswordEdit_->setEchoMode(QLineEdit::Password);
    custNewPasswordEdit_->setPlaceholderText("Optional login password");

    auto* saveBtn = new QPushButton("Save / Create Profile", formGroup);
    auto* newBtn = new QPushButton("Clear Form for New Profile", formGroup);

    form->addRow("Full Name:", custNameEdit_);
    form->addRow("Email:", custEmailEdit_);
    form->addRow("Phone:", custPhoneEdit_);
    form->addRow("Passport / ID:", custPassportEdit_);
    form->addRow("Login User:", custNewUsernameEdit_);
    form->addRow("Login Pass:", custNewPasswordEdit_);
    form->addRow(saveBtn, newBtn);

    layout->addWidget(formGroup, 1);

    customersTable_ = new QTableWidget(0, 5, tab);
    customersTable_->setHorizontalHeaderLabels({"ID", "Full Name", "Email", "Phone", "Passport/ID"});
    customersTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    customersTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    customersTable_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(customersTable_, 2);

    if (user_->role() == UserRole::Customer) {
        auto prof = customerCtrl_.getProfileForUser(*user_);
        if (prof.has_value()) {
            selectedCustomerId_ = prof->id;
            custNameEdit_->setText(QString::fromStdString(prof->fullName));
            custEmailEdit_->setText(QString::fromStdString(prof->email));
            custPhoneEdit_->setText(QString::fromStdString(prof->phone));
            custPassportEdit_->setText(QString::fromStdString(prof->passportOrId));
        }
        newBtn->setEnabled(false);
    }

    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveCustomerProfile);
    connect(newBtn, &QPushButton::clicked, this, [this]() {
        selectedCustomerId_ = 0;
        custNameEdit_->clear();
        custEmailEdit_->clear();
        custPhoneEdit_->clear();
        custPassportEdit_->clear();
        custNewUsernameEdit_->clear();
        custNewPasswordEdit_->clear();
    });
    connect(customersTable_, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (user_->role() == UserRole::Customer) return;
        selectedCustomerId_ = customersTable_->item(row, 0)->text().toInt();
        custNameEdit_->setText(customersTable_->item(row, 1)->text());
        custEmailEdit_->setText(customersTable_->item(row, 2)->text());
        custPhoneEdit_->setText(customersTable_->item(row, 3)->text());
        custPassportEdit_->setText(customersTable_->item(row, 4)->text());
    });
}

void MainWindow::buildAdminFlightsTab(QWidget* tab) {
    auto* layout = new QVBoxLayout(tab);

    auto* formGroup = new QGroupBox("Add / Edit Flight Schedule & Aircraft", tab);
    auto* grid = new QGridLayout(formGroup);

    admFlightNumEdit_ = new QLineEdit(formGroup);
    admFlightNumEdit_->setPlaceholderText("Flight # (e.g. AC305)");
    admAirlineEdit_ = new QLineEdit(formGroup);
    admAirlineEdit_->setPlaceholderText("Airline");
    admOriginEdit_ = new QLineEdit(formGroup);
    admOriginEdit_->setPlaceholderText("Origin (YYC)");
    admDestEdit_ = new QLineEdit(formGroup);
    admDestEdit_->setPlaceholderText("Destination (YUL)");
    admDateEdit_ = new QLineEdit(formGroup);
    admDateEdit_->setPlaceholderText("Date YYYY-MM-DD");
    admDepTimeEdit_ = new QLineEdit(formGroup);
    admDepTimeEdit_->setPlaceholderText("Depart HH:MM");
    admArrTimeEdit_ = new QLineEdit(formGroup);
    admArrTimeEdit_->setPlaceholderText("Arrive HH:MM");
    admAircraftEdit_ = new QLineEdit(formGroup);
    admAircraftEdit_->setPlaceholderText("Aircraft");

    admTotalSeatsSpin_ = new QSpinBox(formGroup);
    admTotalSeatsSpin_->setRange(1, 600);
    admTotalSeatsSpin_->setValue(180);

    admAvailSeatsSpin_ = new QSpinBox(formGroup);
    admAvailSeatsSpin_->setRange(0, 600);
    admAvailSeatsSpin_->setValue(180);

    admPriceSpin_ = new QDoubleSpinBox(formGroup);
    admPriceSpin_->setRange(1.0, 20000.0);
    admPriceSpin_->setValue(350.0);

    grid->addWidget(new QLabel("Flight #:"), 0, 0);
    grid->addWidget(admFlightNumEdit_, 0, 1);
    grid->addWidget(new QLabel("Airline:"), 0, 2);
    grid->addWidget(admAirlineEdit_, 0, 3);
    grid->addWidget(new QLabel("Origin:"), 0, 4);
    grid->addWidget(admOriginEdit_, 0, 5);

    grid->addWidget(new QLabel("Dest:"), 1, 0);
    grid->addWidget(admDestEdit_, 1, 1);
    grid->addWidget(new QLabel("Date:"), 1, 2);
    grid->addWidget(admDateEdit_, 1, 3);
    grid->addWidget(new QLabel("Aircraft:"), 1, 4);
    grid->addWidget(admAircraftEdit_, 1, 5);

    grid->addWidget(new QLabel("Depart:"), 2, 0);
    grid->addWidget(admDepTimeEdit_, 2, 1);
    grid->addWidget(new QLabel("Arrive:"), 2, 2);
    grid->addWidget(admArrTimeEdit_, 2, 3);
    grid->addWidget(new QLabel("Price ($):"), 2, 4);
    grid->addWidget(admPriceSpin_, 2, 5);

    grid->addWidget(new QLabel("Total Seats:"), 3, 0);
    grid->addWidget(admTotalSeatsSpin_, 3, 1);
    grid->addWidget(new QLabel("Avail Seats:"), 3, 2);
    grid->addWidget(admAvailSeatsSpin_, 3, 3);

    auto* addBtn = new QPushButton("Add Flight", formGroup);
    auto* updBtn = new QPushButton("Update Selected", formGroup);
    auto* delBtn = new QPushButton("Delete Selected", formGroup);
    grid->addWidget(addBtn, 3, 4);
    grid->addWidget(updBtn, 3, 5);

    layout->addWidget(formGroup);

    adminFlightsTable_ = new QTableWidget(0, 11, tab);
    adminFlightsTable_->setHorizontalHeaderLabels(
        {"ID", "Flight #", "Airline", "Origin", "Dest", "Date", "Depart", "Arrive", "Aircraft", "Seats (Avail/Tot)", "Price"});
    adminFlightsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    adminFlightsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    adminFlightsTable_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(adminFlightsTable_);

    auto* bottomBar = new QHBoxLayout();
    bottomBar->addStretch();
    bottomBar->addWidget(delBtn);
    layout->addLayout(bottomBar);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddFlight);
    connect(updBtn, &QPushButton::clicked, this, &MainWindow::onUpdateFlight);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onDeleteFlight);
    connect(adminFlightsTable_, &QTableWidget::cellClicked, this, &MainWindow::onFlightAdminRowSelected);
}

void MainWindow::populateFlightsTable(const std::vector<Flight>& flights) {
    flightsTable_->setRowCount(static_cast<int>(flights.size()));
    for (int i = 0; i < static_cast<int>(flights.size()); ++i) {
        const auto& f = flights[i];
        flightsTable_->setItem(i, 0, new QTableWidgetItem(QString::number(f.id)));
        flightsTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(f.flightNumber)));
        flightsTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(f.airline)));
        flightsTable_->setItem(i, 3, new QTableWidgetItem(QString("%1 -> %2")
            .arg(QString::fromStdString(f.origin), QString::fromStdString(f.destination))));
        flightsTable_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(f.departureDate)));
        flightsTable_->setItem(i, 5, new QTableWidgetItem(QString("%1 - %2")
            .arg(QString::fromStdString(f.departureTime), QString::fromStdString(f.arrivalTime))));
        flightsTable_->setItem(i, 6, new QTableWidgetItem(QString::fromStdString(f.aircraft)));
        flightsTable_->setItem(i, 7, new QTableWidgetItem(QString::number(f.availableSeats)));
        flightsTable_->setItem(i, 8, new QTableWidgetItem(QString::fromStdString(formatMoney(f.price))));
    }
}

void MainWindow::populateReservationsTable(const std::vector<Reservation>& reservations) {
    reservationsTable_->setRowCount(static_cast<int>(reservations.size()));
    for (int i = 0; i < static_cast<int>(reservations.size()); ++i) {
        const auto& r = reservations[i];
        reservationsTable_->setItem(i, 0, new QTableWidgetItem(QString::number(r.id)));
        reservationsTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(r.confirmationCode)));
        reservationsTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(r.passengerName)));
        reservationsTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(r.flightNumber)));
        reservationsTable_->setItem(i, 4, new QTableWidgetItem(QString::number(r.seatsBooked)));
        reservationsTable_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(formatMoney(r.totalAmount))));
        reservationsTable_->setItem(i, 6, new QTableWidgetItem(QString::fromStdString(statusToString(r.status))));
        reservationsTable_->setItem(i, 7, new QTableWidgetItem(QString::fromStdString(r.createdAt)));
    }
}

void MainWindow::populateCustomersTable() {
    auto list = customerCtrl_.listCustomers();
    customersTable_->setRowCount(static_cast<int>(list.size()));
    bookingCustomerCombo_->clear();
    for (int i = 0; i < static_cast<int>(list.size()); ++i) {
        const auto& c = list[i];
        customersTable_->setItem(i, 0, new QTableWidgetItem(QString::number(c.id)));
        customersTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(c.fullName)));
        customersTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(c.email)));
        customersTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(c.phone)));
        customersTable_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(c.passportOrId)));
        bookingCustomerCombo_->addItem(
            QString("%1 (%2)").arg(QString::fromStdString(c.fullName), QString::fromStdString(c.email)),
            c.id);
    }
    if (user_->role() == UserRole::Customer) {
        auto prof = customerCtrl_.getProfileForUser(*user_);
        if (prof.has_value()) {
            int idx = bookingCustomerCombo_->findData(prof->id);
            if (idx >= 0) bookingCustomerCombo_->setCurrentIndex(idx);
            bookingCustomerCombo_->setEnabled(false);
        }
    }
}

void MainWindow::populateAdminFlightsTable() {
    if (!adminFlightsTable_) return;
    auto flights = searchCtrl_.listAll();
    adminFlightsTable_->setRowCount(static_cast<int>(flights.size()));
    for (int i = 0; i < static_cast<int>(flights.size()); ++i) {
        const auto& f = flights[i];
        adminFlightsTable_->setItem(i, 0, new QTableWidgetItem(QString::number(f.id)));
        adminFlightsTable_->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(f.flightNumber)));
        adminFlightsTable_->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(f.airline)));
        adminFlightsTable_->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(f.origin)));
        adminFlightsTable_->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(f.destination)));
        adminFlightsTable_->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(f.departureDate)));
        adminFlightsTable_->setItem(i, 6, new QTableWidgetItem(QString::fromStdString(f.departureTime)));
        adminFlightsTable_->setItem(i, 7, new QTableWidgetItem(QString::fromStdString(f.arrivalTime)));
        adminFlightsTable_->setItem(i, 8, new QTableWidgetItem(QString::fromStdString(f.aircraft)));
        adminFlightsTable_->setItem(i, 9, new QTableWidgetItem(
            QString("%1 / %2").arg(f.availableSeats).arg(f.totalSeats)));
        adminFlightsTable_->setItem(i, 10, new QTableWidgetItem(QString::fromStdString(formatMoney(f.price))));
    }
}

int MainWindow::resolveActiveCustomerId() const {
    if (user_->role() == UserRole::Customer) {
        auto prof = customerCtrl_.getProfileForUser(*user_);
        return prof.has_value() ? prof->id : 0;
    }
    return bookingCustomerCombo_->currentData().toInt();
}

void MainWindow::onSearchFlights() {
    auto results = searchCtrl_.search(
        originEdit_->text().trimmed().toStdString(),
        destEdit_->text().trimmed().toStdString(),
        dateEdit_->text().trimmed().toStdString(),
        airlineEdit_->text().trimmed().toStdString());
    populateFlightsTable(results);
}

void MainWindow::onBookSelectedFlight() {
    int row = flightsTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select Flight", "Please select a flight first.");
        return;
    }
    int flightId = flightsTable_->item(row, 0)->text().toInt();
    int custId = resolveActiveCustomerId();
    int seats = seatsSpin_->value();
    std::string method = payMethodCombo_->currentText().toStdString();
    std::string acct = payAccountEdit_->text().trimmed().toStdString();

    auto outcome = bookingCtrl_.createBooking(custId, flightId, seats, method, acct);
    if (!outcome.success) {
        QMessageBox::warning(this, "Booking Failed", QString::fromStdString(outcome.message));
        return;
    }
    QMessageBox::information(this, "Booking Confirmed", QString::fromStdString(outcome.message));
    payAccountEdit_->clear();
    onSearchFlights();
    onRefreshReservations();
    if (user_->canManageFlights()) populateAdminFlightsTable();
}

void MainWindow::onRefreshReservations() {
    populateReservationsTable(bookingCtrl_.viewReservations(*user_));
}

void MainWindow::onModifyReservation() {
    int row = reservationsTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select Reservation", "Choose a reservation to modify.");
        return;
    }
    int resId = reservationsTable_->item(row, 0)->text().toInt();
    auto res = bookingCtrl_.modifyBookingSeats(resId, modifySeatsSpin_->value());
    if (!res.success) {
        QMessageBox::warning(this, "Modify Failed", QString::fromStdString(res.message));
        return;
    }
    QMessageBox::information(this, "Updated", QString::fromStdString(res.message));
    onSearchFlights();
    onRefreshReservations();
}

void MainWindow::onCancelReservation() {
    int row = reservationsTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select Reservation", "Choose a reservation to cancel.");
        return;
    }
    int resId = reservationsTable_->item(row, 0)->text().toInt();
    auto res = bookingCtrl_.cancelBooking(resId);
    if (!res.success) {
        QMessageBox::warning(this, "Cancel Failed", QString::fromStdString(res.message));
        return;
    }
    QMessageBox::information(this, "Cancelled", QString::fromStdString(res.message));
    onSearchFlights();
    onRefreshReservations();
}

void MainWindow::onViewConfirmationAndPayment() {
    int row = reservationsTable_->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Select Reservation", "Choose a reservation to inspect.");
        return;
    }
    int resId = reservationsTable_->item(row, 0)->text().toInt();
    auto payments = paymentCtrl_.getPayments(resId);

    QString summary = QString("<b>Reservation ID:</b> %1<br>"
                              "<b>Confirmation Code:</b> %2<br>"
                              "<b>Passenger:</b> %3<br>"
                              "<b>Flight:</b> %4 | <b>Seats:</b> %5 | <b>Total:</b> %6<br>"
                              "<b>Status:</b> %7<br><br><b>Payment Records:</b><br>")
                          .arg(reservationsTable_->item(row, 0)->text(),
                               reservationsTable_->item(row, 1)->text(),
                               reservationsTable_->item(row, 2)->text(),
                               reservationsTable_->item(row, 3)->text(),
                               reservationsTable_->item(row, 4)->text(),
                               reservationsTable_->item(row, 5)->text(),
                               reservationsTable_->item(row, 6)->text());

    if (payments.empty()) {
        summary += "No payment records found.";
    } else {
        for (const auto& p : payments) {
            summary += QString("• %1 (%2) — %3 [%4] at %5<br>")
                           .arg(QString::fromStdString(p.method),
                                QString::fromStdString(p.maskedAccount),
                                QString::fromStdString(formatMoney(p.amount)),
                                QString::fromStdString(p.status),
                                QString::fromStdString(p.timestamp));
        }
    }

    QMessageBox::information(this, "Booking Confirmation & Payment", summary);
}

void MainWindow::onSaveCustomerProfile() {
    CustomerProfile p;
    p.id = selectedCustomerId_;
    p.fullName = custNameEdit_->text().trimmed().toStdString();
    p.email = custEmailEdit_->text().trimmed().toStdString();
    p.phone = custPhoneEdit_->text().trimmed().toStdString();
    p.passportOrId = custPassportEdit_->text().trimmed().toStdString();

    OperationResult res;
    if (p.id > 0) {
        res = customerCtrl_.updateProfile(p);
    } else {
        res = customerCtrl_.registerCustomer(
            p,
            custNewUsernameEdit_->text().trimmed().toStdString(),
            custNewPasswordEdit_->text().trimmed().toStdString());
    }

    if (!res.success) {
        QMessageBox::warning(this, "Profile Error", QString::fromStdString(res.message));
        return;
    }
    QMessageBox::information(this, "Success", QString::fromStdString(res.message));
    populateCustomersTable();
}

void MainWindow::onFlightAdminRowSelected(int row, int) {
    if (!adminFlightsTable_ || row < 0) return;
    selectedAdminFlightId_ = adminFlightsTable_->item(row, 0)->text().toInt();
    admFlightNumEdit_->setText(adminFlightsTable_->item(row, 1)->text());
    admAirlineEdit_->setText(adminFlightsTable_->item(row, 2)->text());
    admOriginEdit_->setText(adminFlightsTable_->item(row, 3)->text());
    admDestEdit_->setText(adminFlightsTable_->item(row, 4)->text());
    admDateEdit_->setText(adminFlightsTable_->item(row, 5)->text());
    admDepTimeEdit_->setText(adminFlightsTable_->item(row, 6)->text());
    admArrTimeEdit_->setText(adminFlightsTable_->item(row, 7)->text());
    admAircraftEdit_->setText(adminFlightsTable_->item(row, 8)->text());

    QStringList seatsParts = adminFlightsTable_->item(row, 9)->text().split("/");
    if (seatsParts.size() == 2) {
        admAvailSeatsSpin_->setValue(seatsParts[0].trimmed().toInt());
        admTotalSeatsSpin_->setValue(seatsParts[1].trimmed().toInt());
    }
    QString priceClean = adminFlightsTable_->item(row, 10)->text();
    priceClean.remove("$");
    admPriceSpin_->setValue(priceClean.toDouble());
}

void MainWindow::onAddFlight() {
    Flight f;
    f.flightNumber = admFlightNumEdit_->text().trimmed().toStdString();
    f.airline = admAirlineEdit_->text().trimmed().toStdString();
    f.origin = admOriginEdit_->text().trimmed().toStdString();
    f.destination = admDestEdit_->text().trimmed().toStdString();
    f.departureDate = admDateEdit_->text().trimmed().toStdString();
    f.departureTime = admDepTimeEdit_->text().trimmed().toStdString();
    f.arrivalTime = admArrTimeEdit_->text().trimmed().toStdString();
    f.aircraft = admAircraftEdit_->text().trimmed().toStdString();
    f.totalSeats = admTotalSeatsSpin_->value();
    f.availableSeats = admAvailSeatsSpin_->value();
    f.price = admPriceSpin_->value();

    auto res = adminCtrl_.addFlight(f, *user_);
    if (!res.success) {
        QMessageBox::warning(this, "Add Flight Failed", QString::fromStdString(res.message));
        return;
    }
    QMessageBox::information(this, "Flight Added", QString::fromStdString(res.message));
    populateAdminFlightsTable();
    onSearchFlights();
}

void MainWindow::onUpdateFlight() {
    if (selectedAdminFlightId_ <= 0) {
        QMessageBox::information(this, "Select Flight", "Select a flight row first.");
        return;
    }
    Flight f;
    f.id = selectedAdminFlightId_;
    f.flightNumber = admFlightNumEdit_->text().trimmed().toStdString();
    f.airline = admAirlineEdit_->text().trimmed().toStdString();
    f.origin = admOriginEdit_->text().trimmed().toStdString();
    f.destination = admDestEdit_->text().trimmed().toStdString();
    f.departureDate = admDateEdit_->text().trimmed().toStdString();
    f.departureTime = admDepTimeEdit_->text().trimmed().toStdString();
    f.arrivalTime = admArrTimeEdit_->text().trimmed().toStdString();
    f.aircraft = admAircraftEdit_->text().trimmed().toStdString();
    f.totalSeats = admTotalSeatsSpin_->value();
    f.availableSeats = admAvailSeatsSpin_->value();
    f.price = admPriceSpin_->value();

    auto res = adminCtrl_.updateFlight(f, *user_);
    if (!res.success) {
        QMessageBox::warning(this, "Update Failed", QString::fromStdString(res.message));
        return;
    }
    QMessageBox::information(this, "Flight Updated", QString::fromStdString(res.message));
    populateAdminFlightsTable();
    onSearchFlights();
}

void MainWindow::onDeleteFlight() {
    if (selectedAdminFlightId_ <= 0) {
        QMessageBox::information(this, "Select Flight", "Select a flight row to delete.");
        return;
    }
    auto res = adminCtrl_.removeFlight(selectedAdminFlightId_, *user_);
    if (!res.success) {
        QMessageBox::warning(this, "Delete Failed", QString::fromStdString(res.message));
        return;
    }
    selectedAdminFlightId_ = 0;
    QMessageBox::information(this, "Flight Removed", QString::fromStdString(res.message));
    populateAdminFlightsTable();
    onSearchFlights();
}
