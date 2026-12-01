#include "frs/ui/Views.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QColor>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QTabWidget>
#include <QTimer>
#include <QVariant>
#include <QVBoxLayout>

#include <algorithm>
#include <limits>
#include <utility>

namespace frs::ui {
namespace {

QString q(const std::string& value) { return QString::fromStdString(value); }
std::string s(const QString& value) { return value.toStdString(); }
QVariant idValue(Id id) { return QVariant::fromValue<qlonglong>(static_cast<qlonglong>(id)); }
QString idText(Id id) { return QString::number(static_cast<qlonglong>(id)); }

QString roleText(Role role) {
    switch (role) {
    case Role::Customer: return QStringLiteral("Customer");
    case Role::FlightAgent: return QStringLiteral("Flight agent");
    case Role::Admin: return QStringLiteral("Administrator");
    }
    return {};
}

QString statusText(FlightStatus status) {
    switch (status) {
    case FlightStatus::Scheduled: return QStringLiteral("Scheduled");
    case FlightStatus::Departed: return QStringLiteral("Departed");
    case FlightStatus::Completed: return QStringLiteral("Completed");
    case FlightStatus::Cancelled: return QStringLiteral("Cancelled");
    case FlightStatus::Archived: return QStringLiteral("Archived");
    }
    return {};
}

QString statusText(ReservationStatus status) {
    switch (status) {
    case ReservationStatus::Pending: return QStringLiteral("Pending payment");
    case ReservationStatus::Confirmed: return QStringLiteral("Confirmed");
    case ReservationStatus::Cancelled: return QStringLiteral("Cancelled");
    }
    return {};
}

QString statusText(PaymentStatus status) {
    switch (status) {
    case PaymentStatus::Pending: return QStringLiteral("Pending");
    case PaymentStatus::Successful: return QStringLiteral("Successful");
    case PaymentStatus::Failed: return QStringLiteral("Failed");
    }
    return {};
}

QLabel* label(const QString& text, QWidget* parent, const QString& objectName = {}) {
    auto* result = new QLabel(text, parent);
    result->setTextFormat(Qt::PlainText);
    result->setWordWrap(true);
    if (!objectName.isEmpty()) result->setObjectName(objectName);
    return result;
}

QPushButton* button(const QString& text, const QString& name, QWidget* parent,
                    bool primary = false, bool destructive = false) {
    auto* result = new QPushButton(text, parent);
    result->setObjectName(name);
    result->setProperty("primary", primary);
    result->setProperty("destructive", destructive);
    result->setCursor(Qt::PointingHandCursor);
    result->setMinimumHeight(36);
    return result;
}

void message(QWidget* parent, QMessageBox::Icon icon, const QString& title, const QString& text) {
    QMessageBox box(icon, title, text, QMessageBox::Ok, parent);
    box.setTextFormat(Qt::PlainText);
    box.exec();
}

bool confirm(QWidget* parent, const QString& title, const QString& text) {
    QMessageBox box(QMessageBox::Question, title, text,
                    QMessageBox::Yes | QMessageBox::No, parent);
    box.setTextFormat(Qt::PlainText);
    box.setObjectName(QStringLiteral("confirmationPrompt"));
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

bool guarded(QWidget* parent, const QString& title, const std::function<void()>& action) {
    try {
        action();
        return true;
    } catch (const std::exception& error) {
        message(parent, QMessageBox::Warning, title, q(error.what()));
        return false;
    }
}

QVBoxLayout* page(QWidget* parent, const QString& title, const QString& subtitle) {
    auto* layout = new QVBoxLayout(parent);
    layout->setContentsMargins(22, 20, 22, 20);
    layout->setSpacing(14);
    layout->addWidget(label(title, parent, QStringLiteral("pageTitle")));
    if (!subtitle.isEmpty())
        layout->addWidget(label(subtitle, parent, QStringLiteral("pageSubtitle")));
    return layout;
}

QTableWidget* table(QWidget* parent, const QString& name, const QStringList& headers,
                    int stretchColumn = -1) {
    auto* result = new QTableWidget(0, headers.size(), parent);
    result->setObjectName(name);
    result->setHorizontalHeaderLabels(headers);
    result->setSelectionBehavior(QAbstractItemView::SelectRows);
    result->setSelectionMode(QAbstractItemView::SingleSelection);
    result->setEditTriggers(QAbstractItemView::NoEditTriggers);
    result->setAlternatingRowColors(true);
    result->setWordWrap(false);
    result->setSortingEnabled(true);
    result->setShowGrid(false);
    result->verticalHeader()->setVisible(false);
    result->verticalHeader()->setDefaultSectionSize(38);
    result->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    if (stretchColumn >= 0)
        result->horizontalHeader()->setSectionResizeMode(stretchColumn, QHeaderView::Stretch);
    return result;
}

QTableWidgetItem* cell(QTableWidget* target, int row, int column, const QString& text,
                       Id rowId = 0) {
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    if (rowId != 0) item->setData(Qt::UserRole, idValue(rowId));
    target->setItem(row, column, item);
    return item;
}

void statusCell(QTableWidget* target, int row, int column, const QString& text) {
    auto* item = cell(target, row, column, text);
    QColor color(QStringLiteral("#536579"));
    if (text == "Confirmed" || text == "Successful" || text == "Scheduled")
        color = QColor(QStringLiteral("#087F82"));
    else if (text == "Cancelled" || text == "Failed")
        color = QColor(QStringLiteral("#B54747"));
    else if (text.startsWith("Pending"))
        color = QColor(QStringLiteral("#956210"));
    item->setForeground(color);
    auto font = item->font();
    font.setBold(true);
    item->setFont(font);
}

Id selectedId(const QTableWidget* target) {
    const auto selected = target->selectionModel()->selectedRows();
    if (selected.isEmpty()) return 0;
    const auto* first = target->item(selected.first().row(), 0);
    return first ? static_cast<Id>(first->data(Qt::UserRole).toLongLong()) : 0;
}

void restoreSelection(QTableWidget* target, Id id) {
    if (!id) return;
    for (int row = 0; row < target->rowCount(); ++row) {
        const auto* item = target->item(row, 0);
        if (item && item->data(Qt::UserRole).toLongLong() == id) {
            target->selectRow(row);
            return;
        }
    }
}

Id comboId(const QComboBox* combo) {
    return static_cast<Id>(combo->currentData().toLongLong());
}

void selectComboId(QComboBox* combo, Id id) {
    const int index = combo->findData(idValue(id));
    if (index >= 0) combo->setCurrentIndex(index);
}

QString flightLabel(const Flight& flight) {
    const auto& d = flight.data();
    return q(d.flightNumber) + "  |  " + q(d.originCode) + " → " + q(d.destinationCode)
        + "  |  " + q(d.departureDateTime) + " UTC  |  " + q(d.price.format());
}

QString routeLabel(const Route& route) {
    return q(route.originCode) + " → " + q(route.destinationCode);
}

bool bookable(const Flight& flight) {
    return flight.data().status == FlightStatus::Scheduled
        && flight.data().departureDateTime > utcNow();
}

QDateTime parseUtc(const std::string& value) {
    // Parse in UTC from the outset, including on hosts whose local DST rules
    // would make the same wall-clock value ambiguous or nonexistent.
    auto iso = q(value);
    iso.replace(QLatin1Char(' '), QLatin1Char('T'));
    iso.append(QLatin1Char('Z'));
    return QDateTime::fromString(iso, Qt::ISODate);
}

void textDocument(QWidget* parent, const QString& title, const QString& content,
                   const QString& defaultFileName) {
    QDialog dialog(parent);
    dialog.setObjectName(QStringLiteral("confirmationDialog"));
    dialog.setWindowTitle(title);
    dialog.resize(660, 520);
    auto* layout = page(&dialog, title, QStringLiteral("Keep a copy of your booking details."));
    auto* document = new QPlainTextEdit(content, &dialog);
    document->setObjectName(QStringLiteral("confirmationText"));
    document->setReadOnly(true);
    layout->addWidget(document, 1);
    auto* actions = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto* copy = actions->addButton(QStringLiteral("Copy"), QDialogButtonBox::ActionRole);
    auto* save = actions->addButton(QStringLiteral("Save as text…"), QDialogButtonBox::ActionRole);
    copy->setObjectName(QStringLiteral("copyConfirmationButton"));
    save->setObjectName(QStringLiteral("saveConfirmationButton"));
    QObject::connect(copy, &QPushButton::clicked, &dialog, [content] {
        QApplication::clipboard()->setText(content);
    });
    QObject::connect(save, &QPushButton::clicked, &dialog, [&dialog, content, defaultFileName] {
        const auto path = QFileDialog::getSaveFileName(&dialog, QStringLiteral("Save confirmation"),
                                                      defaultFileName, QStringLiteral("Text files (*.txt)"));
        if (path.isEmpty()) return;
        guarded(&dialog, QStringLiteral("Could not save confirmation"), [&] {
            QFile output(path);
            if (!output.open(QIODevice::WriteOnly | QIODevice::Text))
                throw AppError("The selected file could not be opened for writing.");
            const auto bytes = content.toUtf8();
            if (output.write(bytes) != bytes.size())
                throw AppError("The confirmation could not be written completely.");
        });
    });
    QObject::connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(actions);
    dialog.exec();
}

} // namespace

LoginView::LoginView(LoginController& controller, RefreshCallback authenticated, QWidget* parent)
    : QWidget(parent), controller_(controller), authenticated_(std::move(authenticated)) {
    setObjectName(QStringLiteral("loginView"));
    auto* outer = new QVBoxLayout(this);
    outer->addStretch();
    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("loginCard"));
    card->setMaximumWidth(470);
    auto* content = page(card, QStringLiteral("Welcome aboard"),
                         QStringLiteral("Sign in to manage flights and reservations."));
    content->addWidget(label(QStringLiteral("FLIGHT RESERVATION SYSTEM"), card,
                             QStringLiteral("eyebrow")));
    auto* form = new QFormLayout;
    form->setSpacing(14);
    email_ = new QLineEdit(card);
    email_->setObjectName(QStringLiteral("loginEmail"));
    email_->setPlaceholderText(QStringLiteral("Email address"));
    email_->setClearButtonEnabled(true);
    email_->setMaxLength(254);
    password_ = new QLineEdit(card);
    password_->setObjectName(QStringLiteral("loginPassword"));
    password_->setEchoMode(QLineEdit::Password);
    password_->setPlaceholderText(QStringLiteral("Password"));
    form->addRow(QStringLiteral("Email"), email_);
    form->addRow(QStringLiteral("Password"), password_);
    content->addLayout(form);
    error_ = label({}, card, QStringLiteral("loginError"));
    error_->setStyleSheet(QStringLiteral("color:#B54747;"));
    content->addWidget(error_);
    auto* signIn = button(QStringLiteral("Sign in"), QStringLiteral("loginButton"), card, true);
    signIn->setDefault(true);
    content->addWidget(signIn);
    content->addWidget(label(QStringLiteral("Use the account supplied with your project. All flight times are in UTC."),
                             card, QStringLiteral("mutedText")));
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();
    connect(signIn, &QPushButton::clicked, this, [this] { submit(); });
    connect(password_, &QLineEdit::returnPressed, this, [this] { submit(); });
    connect(email_, &QLineEdit::returnPressed, password_, [this] { password_->setFocus(); });
}

void LoginView::submit() {
    error_->clear();
    if (email_->text().trimmed().isEmpty() || password_->text().isEmpty()) {
        error_->setText(QStringLiteral("Enter your email and password."));
        return;
    }
    const bool ok = guarded(this, QStringLiteral("Sign-in unsuccessful"), [this] {
        const auto user = controller_.login(s(email_->text().trimmed()), s(password_->text()));
        if (!user) throw AppError("The email or password is incorrect.");
        password_->clear();
        authenticated_();
    });
    if (!ok) {
        password_->clear();
        password_->setFocus();
        error_->setText(QStringLiteral("Please check your credentials and try again."));
    }
}

void LoginView::clearCredentials() { email_->clear(); password_->clear(); error_->clear(); }
void LoginView::focusEmail() { email_->setFocus(); }

BookingView::BookingView(FlightSearchController& search, ReservationManagementController& reservations,
                         CustomerManagementController& customers, Session& session, Id initialFlightId,
                         std::optional<ReservationHistory> editing, QWidget* parent)
    : QDialog(parent), search_(search), reservations_(reservations), customers_(customers),
      session_(session), editing_(std::move(editing)) {
    setObjectName(QStringLiteral("bookingDialog"));
    setWindowTitle(editing_ ? QStringLiteral("Modify booking") : QStringLiteral("Book a flight"));
    resize(800, 380);
    auto* layout = page(this, windowTitle(), editing_
        ? QStringLiteral("Choose the flight and numbered seat for this booking.")
        : QStringLiteral("One reservation books one seat. Payment can be completed from Bookings."));
    if (!session_.activeUser) throw AppError("Please sign in before booking.");
    auto* form = new QFormLayout;
    form->setSpacing(14);
    customer_ = new QComboBox(this);
    customer_->setObjectName(QStringLiteral("bookingCustomer"));
    if (editing_) {
        customer_->addItem(q(editing_->customerName) + " · " + q(editing_->customerEmail),
                           idValue(editing_->reservation.data().customerId));
        customer_->setEnabled(false);
    } else if (session_.activeUser->getRole() == Role::Customer) {
        const auto& data = session_.activeUser->data();
        customer_->addItem(q(data.name) + " · " + q(data.email), idValue(data.userId));
        customer_->setEnabled(false);
    } else {
        for (const auto& customer : customers_.listCustomers()) {
            const auto& data = customer.data();
            customer_->addItem(q(data.name) + " · " + q(data.email), idValue(data.userId));
        }
    }
    flight_ = new QComboBox(this);
    flight_->setObjectName(QStringLiteral("bookingFlight"));
    flight_->setMinimumContentsLength(45);
    flight_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    FlightSearch criteria;
    flights_ = search_.searchFlights(criteria);
    const auto original = search_.viewFlightDetails(initialFlightId);
    if (std::none_of(flights_.begin(), flights_.end(), [initialFlightId](const Flight& f) {
            return f.data().flightId == initialFlightId;
        }) && bookable(original)) flights_.push_back(original);
    for (const auto& flight : flights_) {
        if (!bookable(flight)) continue;
        if (editing_ && editing_->reservation.data().status == ReservationStatus::Confirmed
            && flight.data().flightId != editing_->reservation.data().flightId
            && flight.data().price != editing_->reservation.data().totalAmount) continue;
        flight_->addItem(flightLabel(flight), idValue(flight.data().flightId));
    }
    selectComboId(flight_, initialFlightId);
    seat_ = new QComboBox(this);
    seat_->setObjectName(QStringLiteral("bookingSeat"));
    form->addRow(QStringLiteral("Customer"), customer_);
    form->addRow(QStringLiteral("Flight"), flight_);
    form->addRow(QStringLiteral("Seat"), seat_);
    layout->addLayout(form);
    summary_ = label({}, this, QStringLiteral("bookingSummary"));
    layout->addWidget(summary_);
    if (editing_ && editing_->reservation.data().status == ReservationStatus::Confirmed)
        layout->addWidget(label(QStringLiteral("A confirmed booking can move to another flight with the same fare. Its payment record is retained."),
                                 this, QStringLiteral("mutedText")));
    layout->addStretch();
    auto* actions = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    save_ = actions->addButton(editing_ ? QStringLiteral("Save changes") : QStringLiteral("Create booking"),
                               QDialogButtonBox::AcceptRole);
    save_->setObjectName(QStringLiteral("bookingSave"));
    save_->setProperty("primary", true);
    layout->addWidget(actions);
    connect(actions, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(save_, &QPushButton::clicked, this, [this] { save(); });
    connect(flight_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        guarded(this, QStringLiteral("Could not load seats"), [this] { updateSeats(); });
    });
    updateSeats();
}

void BookingView::updateSeats() {
    seat_->clear();
    save_->setEnabled(false);
    const Id flightId = comboId(flight_);
    if (!flightId) {
        summary_->setText(QStringLiteral("No eligible flights are currently available."));
        return;
    }
    Id exclude = 0;
    if (editing_ && editing_->reservation.data().flightId == flightId)
        exclude = editing_->reservation.data().reservationId;
    const auto seats = search_.availableSeats(flightId, exclude);
    for (const auto& number : seats) seat_->addItem(QStringLiteral("Seat ") + q(number), q(number));
    if (editing_) {
        const int previous = seat_->findData(q(editing_->reservation.data().seatNumber));
        if (previous >= 0) seat_->setCurrentIndex(previous);
    }
    const auto selected = search_.viewFlightDetails(flightId);
    Money quoted = selected.data().price;
    if (editing_ && editing_->reservation.data().flightId == flightId)
        quoted = editing_->reservation.data().totalAmount;
    summary_->setText(seats.empty() ? QStringLiteral("There are no available seats on this flight.")
        : QStringLiteral("Total: ") + q(quoted.format()) + QStringLiteral("  ·  Departure: ")
            + q(selected.data().departureDateTime) + QStringLiteral(" UTC"));
    save_->setEnabled(!seats.empty() && customer_->count() > 0);
}

void BookingView::save() {
    guarded(this, QStringLiteral("Could not save booking"), [this] {
        if (!comboId(flight_) || seat_->currentIndex() < 0 || !comboId(customer_))
            throw AppError("Select a customer, flight and available seat.");
        if (editing_)
            result_ = reservations_.modifyReservation(editing_->reservation.data().reservationId,
                                                       comboId(flight_), s(seat_->currentData().toString()));
        else
            result_ = reservations_.createReservation(comboId(customer_), comboId(flight_),
                                                       s(seat_->currentData().toString()));
        accept();
    });
}

PaymentView::PaymentView(PaymentController& controller, const ReservationHistory& booking, QWidget* parent)
    : QDialog(parent), controller_(controller), booking_(booking) {
    setObjectName(QStringLiteral("paymentDialog"));
    setWindowTitle(QStringLiteral("Payment simulation"));
    resize(520, 360);
    auto* layout = page(this, QStringLiteral("Complete your booking"),
                         QStringLiteral("This classroom simulation records a payment outcome."));
    layout->addWidget(label(QStringLiteral("Booking #") + idText(booking_.reservation.data().reservationId)
        + QStringLiteral("  ·  ") + q(booking_.flight.data().flightNumber)
        + QStringLiteral("  ·  ") + q(booking_.reservation.data().totalAmount.format()), this));
    auto* form = new QFormLayout;
    method_ = new QComboBox(this);
    method_->setObjectName(QStringLiteral("paymentMethod"));
    method_->addItem(QStringLiteral("Credit card"), QStringLiteral("CREDIT_CARD"));
    method_->addItem(QStringLiteral("Debit card"), QStringLiteral("DEBIT_CARD"));
    method_->addItem(QStringLiteral("Bank transfer"), QStringLiteral("BANK_TRANSFER"));
    outcome_ = new QComboBox(this);
    outcome_->setObjectName(QStringLiteral("paymentOutcome"));
    outcome_->addItem(QStringLiteral("Successful simulated payment"), true);
    outcome_->addItem(QStringLiteral("Failed simulated payment"), false);
    form->addRow(QStringLiteral("Method"), method_);
    form->addRow(QStringLiteral("Demo outcome"), outcome_);
    layout->addLayout(form);
    layout->addWidget(label(QStringLiteral("No card details are needed. No real payment is processed."),
                             this, QStringLiteral("mutedText")));
    result_ = label({}, this, QStringLiteral("paymentResult"));
    layout->addWidget(result_);
    const auto previous = controller_.viewPayment(booking_.reservation.data().reservationId);
    if (previous) {
        result_->setText(QStringLiteral("Previous result: ") + statusText(previous->data().status));
        const int methodIndex = method_->findData(q(previous->data().paymentMethod));
        if (methodIndex >= 0) method_->setCurrentIndex(methodIndex);
    }
    layout->addStretch();
    auto* actions = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    simulate_ = actions->addButton(QStringLiteral("Run payment simulation"), QDialogButtonBox::ActionRole);
    simulate_->setObjectName(QStringLiteral("simulatePaymentButton"));
    simulate_->setProperty("primary", true);
    layout->addWidget(actions);
    connect(actions, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(simulate_, &QPushButton::clicked, this, [this] { simulate(); });
}

void PaymentView::simulate() {
    guarded(this, QStringLiteral("Could not record payment"), [this] {
        const auto payment = controller_.simulatePayment(booking_.reservation.data().reservationId,
            s(method_->currentData().toString()), outcome_->currentData().toBool());
        if (payment.data().status == PaymentStatus::Successful) {
            message(this, QMessageBox::Information, QStringLiteral("Booking confirmed"),
                QStringLiteral("The simulated payment succeeded. Your booking is confirmed.\n\nReference: ")
                    + q(payment.data().transactionReference.value_or("")));
            accept();
        } else {
            result_->setText(QStringLiteral("Payment failed. The booking remains pending and its seat is held. You can retry here or cancel the booking from Bookings."));
            result_->setStyleSheet(QStringLiteral("color:#B54747;"));
            simulate_->setText(QStringLiteral("Retry payment"));
        }
    });
}

FlightSearchView::FlightSearchView(FlightSearchController& search,
        ReservationManagementController& reservations, CustomerManagementController& customers,
        Session& session, RefreshCallback changed, QWidget* parent)
    : QWidget(parent), search_(search), reservations_(reservations), customers_(customers),
      session_(session), changed_(std::move(changed)) {
    setObjectName(QStringLiteral("flightSearchView"));
    auto* layout = page(this, QStringLiteral("Find your next flight"),
                         QStringLiteral("Search by route, departure date and airline. Times are shown in UTC; fares are in CAD."));
    auto* filters = new QGridLayout;
    filters->setHorizontalSpacing(14);
    filters->setVerticalSpacing(8);
    origin_ = new QComboBox(this);
    origin_->setObjectName(QStringLiteral("flightOrigin"));
    destination_ = new QComboBox(this);
    destination_->setObjectName(QStringLiteral("flightDestination"));
    useDate_ = new QCheckBox(QStringLiteral("Use departure date (UTC)"), this);
    useDate_->setObjectName(QStringLiteral("flightDateEnabled"));
    date_ = new QDateEdit(QDateTime::currentDateTimeUtc().date(), this);
    date_->setObjectName(QStringLiteral("flightDate"));
    date_->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    date_->setCalendarPopup(true);
    date_->setEnabled(false);
    airline_ = new QLineEdit(this);
    airline_->setObjectName(QStringLiteral("flightAirline"));
    airline_->setPlaceholderText(QStringLiteral("Any airline"));
    airline_->setClearButtonEnabled(true);
    filters->addWidget(label(QStringLiteral("Origin"), this), 0, 0);
    filters->addWidget(label(QStringLiteral("Destination"), this), 0, 1);
    filters->addWidget(useDate_, 0, 2);
    filters->addWidget(origin_, 1, 0);
    filters->addWidget(destination_, 1, 1);
    filters->addWidget(date_, 1, 2);
    filters->addWidget(label(QStringLiteral("Airline"), this), 2, 0);
    filters->addWidget(airline_, 3, 0);
    filters->addWidget(label(QStringLiteral("Search shows bookable flights. Use the daily schedule for all flights."),
                             this, QStringLiteral("mutedText")), 3, 1);
    auto* queryActions = new QHBoxLayout;
    auto* find = button(QStringLiteral("Search flights"), QStringLiteral("flightSearchButton"), this, true);
    auto* schedule = button(QStringLiteral("View day's schedule"), QStringLiteral("viewSchedulesButton"), this);
    queryActions->addWidget(find);
    queryActions->addWidget(schedule);
    filters->addLayout(queryActions, 3, 2);
    for (int column = 0; column < 3; ++column) filters->setColumnStretch(column, 1);
    layout->addLayout(filters);
    results_ = label({}, this, QStringLiteral("flightResultsSummary"));
    layout->addWidget(results_);
    table_ = table(this, QStringLiteral("flightsTable"),
        {"Flight", "Route", "Departure (UTC)", "Arrival (UTC)", "Airline", "Seats", "Fare (CAD)", "Status"}, 1);
    layout->addWidget(table_, 1);
    auto* actions = new QHBoxLayout;
    details_ = button(QStringLiteral("Flight details"), QStringLiteral("flightDetailsButton"), this);
    book_ = button(QStringLiteral("Book selected flight"), QStringLiteral("bookFlightButton"), this, true);
    actions->addWidget(details_);
    actions->addStretch();
    actions->addWidget(book_);
    layout->addLayout(actions);
    connect(useDate_, &QCheckBox::toggled, date_, &QWidget::setEnabled);
    connect(find, &QPushButton::clicked, this, [this] {
        scheduleMode_ = false;
        guarded(this, QStringLiteral("Could not search flights"), [this] { runSearch(); });
    });
    connect(airline_, &QLineEdit::returnPressed, find, &QPushButton::click);
    connect(schedule, &QPushButton::clicked, this, [this] {
        useDate_->setChecked(true);
        scheduleMode_ = true;
        guarded(this, QStringLiteral("Could not load schedule"), [this] { runSearch(); });
    });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] { updateActions(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { showDetails(); });
    connect(book_, &QPushButton::clicked, this, [this] { bookSelected(); });
    connect(details_, &QPushButton::clicked, this, [this] { showDetails(); });
    updateActions();
}

void FlightSearchView::loadAirports() {
    const auto oldOrigin = origin_->currentData();
    const auto oldDestination = destination_->currentData();
    QSignalBlocker originBlock(origin_), destinationBlock(destination_);
    origin_->clear();
    destination_->clear();
    origin_->addItem(QStringLiteral("Any origin"), QString());
    destination_->addItem(QStringLiteral("Any destination"), QString());
    for (const auto& airport : search_.listAirports()) {
        const auto display = q(airport.airportCode) + " · " + q(airport.city);
        origin_->addItem(display, q(airport.airportCode));
        destination_->addItem(display, q(airport.airportCode));
    }
    const int originIndex = origin_->findData(oldOrigin);
    const int destinationIndex = destination_->findData(oldDestination);
    if (originIndex >= 0) origin_->setCurrentIndex(originIndex);
    if (destinationIndex >= 0) destination_->setCurrentIndex(destinationIndex);
}

void FlightSearchView::runSearch() {
    if (scheduleMode_) {
        const auto date = date_->date().toString(QStringLiteral("yyyy-MM-dd"));
        flights_ = search_.viewSchedules(s(date));
        results_->setText(QStringLiteral("Schedule for ") + date + QStringLiteral(" UTC · ")
            + QString::number(static_cast<int>(flights_.size())) + QStringLiteral(" flights. Route and airline filters apply when using Search flights."));
    } else {
        FlightSearch criteria;
        criteria.origin = s(origin_->currentData().toString());
        criteria.destination = s(destination_->currentData().toString());
        criteria.date = useDate_->isChecked() ? s(date_->date().toString(QStringLiteral("yyyy-MM-dd"))) : "";
        criteria.airline = s(airline_->text().trimmed());
        criteria.availableOnly = true;
        flights_ = search_.searchFlights(criteria);
        results_->setText(flights_.empty() ? QStringLiteral("No flights match these filters. Try another route or date.")
            : QString::number(static_cast<int>(flights_.size())) + QStringLiteral(" flights found. Select a row for details or booking."));
    }
    fillTable();
}

void FlightSearchView::fillTable() {
    const Id previouslySelected = selectedId(table_);
    table_->setSortingEnabled(false);
    table_->clearContents();
    table_->setRowCount(static_cast<int>(flights_.size()));
    for (int row = 0; row < static_cast<int>(flights_.size()); ++row) {
        const auto& d = flights_[static_cast<std::size_t>(row)].data();
        cell(table_, row, 0, q(d.flightNumber), d.flightId);
        cell(table_, row, 1, q(d.originCode) + " → " + q(d.destinationCode));
        cell(table_, row, 2, q(d.departureDateTime));
        cell(table_, row, 3, q(d.arrivalDateTime));
        cell(table_, row, 4, q(d.airline));
        cell(table_, row, 5, QString::number(d.availableSeats) + " / " + QString::number(d.capacity));
        cell(table_, row, 6, q(d.price.decimal()));
        statusCell(table_, row, 7, statusText(d.status));
    }
    table_->setSortingEnabled(true);
    table_->sortItems(2, Qt::AscendingOrder);
    restoreSelection(table_, previouslySelected);
    updateActions();
}

const Flight* FlightSearchView::selectedFlight() const {
    const Id id = selectedId(table_);
    const auto found = std::find_if(flights_.begin(), flights_.end(), [id](const Flight& flight) {
        return flight.data().flightId == id;
    });
    return found == flights_.end() ? nullptr : &*found;
}

void FlightSearchView::updateActions() {
    const auto* selected = selectedFlight();
    details_->setEnabled(selected != nullptr);
    book_->setEnabled(selected && session_.activeUser
        && session_.activeUser->getRole() != Role::Admin
        && bookable(*selected) && selected->data().availableSeats > 0);
}

void FlightSearchView::bookSelected() {
    const auto* selected = selectedFlight();
    if (!selected) return;
    const Id id = selected->data().flightId;
    guarded(this, QStringLiteral("Could not open booking"), [this, id] {
        BookingView dialog(search_, reservations_, customers_, session_, id, std::nullopt, this);
        if (dialog.exec() == QDialog::Accepted) {
            changed_();
            message(this, QMessageBox::Information, QStringLiteral("Booking created"),
                QStringLiteral("Your seat is held. Open Bookings to complete the payment simulation or cancel the booking."));
        }
    });
}

void FlightSearchView::showDetails() {
    const auto* selected = selectedFlight();
    if (!selected) return;
    const Id id = selected->data().flightId;
    guarded(this, QStringLiteral("Could not load flight"), [this, id] {
        const auto flight = search_.viewFlightDetails(id);
        const auto& d = flight.data();
        const auto details = q(d.originCode) + " → " + q(d.destinationCode)
            + "\nAirline: " + q(d.airline)
            + "\nDeparture (UTC): " + q(d.departureDateTime)
            + "\nArrival (UTC): " + q(d.arrivalDateTime)
            + "\nAvailable seats: " + QString::number(d.availableSeats) + " of " + QString::number(d.capacity)
            + "\nFare: " + q(d.price.format()) + "\nStatus: " + statusText(d.status);
        message(this, QMessageBox::Information, q(d.flightNumber) + " · Flight details", details);
    });
}

void FlightSearchView::refresh() {
    guarded(this, QStringLiteral("Could not refresh flights"), [this] { loadAirports(); runSearch(); });
}

ReservationView::ReservationView(ReservationManagementController& reservations,
        FlightSearchController& search, PaymentController& payments,
        CustomerManagementController& customers, Session& session,
        RefreshCallback changed, QWidget* parent)
    : QWidget(parent), reservations_(reservations), search_(search), payments_(payments),
      customers_(customers), session_(session), changed_(std::move(changed)) {
    setObjectName(QStringLiteral("reservationView"));
    auto* layout = page(this, QStringLiteral("Bookings & history"),
                         QStringLiteral("Manage seats, complete simulated payments and keep your confirmations."));
    auto* filterRow = new QHBoxLayout;
    if (session_.activeUser && session_.activeUser->getRole() == Role::FlightAgent) {
        filterRow->addWidget(label(QStringLiteral("Customer"), this));
        customerFilter_ = new QComboBox(this);
        customerFilter_->setObjectName(QStringLiteral("reservationCustomerFilter"));
        customerFilter_->setMinimumWidth(280);
        filterRow->addWidget(customerFilter_);
        connect(customerFilter_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int) { refresh(); });
    }
    filterRow->addStretch();
    auto* refreshButton = button(QStringLiteral("Refresh"), QStringLiteral("reservationRefresh"), this);
    filterRow->addWidget(refreshButton);
    layout->addLayout(filterRow);
    summary_ = label({}, this, QStringLiteral("reservationSummary"));
    layout->addWidget(summary_);
    table_ = table(this, QStringLiteral("reservationsTable"),
        {"Booking", "Customer", "Flight", "Route", "Departure (UTC)", "Seat", "Booked (UTC)", "Status", "Total (CAD)", "Payment"}, 3);
    if (session_.activeUser && session_.activeUser->getRole() == Role::Customer) table_->setColumnHidden(1, true);
    layout->addWidget(table_, 1);
    auto* actions = new QHBoxLayout;
    modify_ = button(QStringLiteral("Modify"), QStringLiteral("reservationModify"), this);
    cancel_ = button(QStringLiteral("Cancel booking"), QStringLiteral("reservationCancel"), this, false, true);
    confirmation_ = button(QStringLiteral("Confirmation"), QStringLiteral("reservationConfirmation"), this);
    pay_ = button(QStringLiteral("Simulate payment"), QStringLiteral("reservationPay"), this, true);
    actions->addWidget(modify_);
    actions->addWidget(cancel_);
    actions->addWidget(confirmation_);
    actions->addStretch();
    actions->addWidget(pay_);
    layout->addLayout(actions);
    connect(refreshButton, &QPushButton::clicked, this, [this] { refresh(); });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] { updateActions(); });
    connect(modify_, &QPushButton::clicked, this, [this] { modifySelected(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancelSelected(); });
    connect(pay_, &QPushButton::clicked, this, [this] { paySelected(); });
    connect(confirmation_, &QPushButton::clicked, this, [this] { showConfirmation(); });
    updateActions();
}

void ReservationView::refresh() {
    guarded(this, QStringLiteral("Could not refresh bookings"), [this] {
        const Id selection = selectedId(table_);
        std::optional<Id> customerId;
        if (customerFilter_) {
            const Id current = comboId(customerFilter_);
            QSignalBlocker block(customerFilter_);
            customerFilter_->clear();
            customerFilter_->addItem(QStringLiteral("All customers"), idValue(0));
            for (const auto& customer : customers_.listCustomers()) {
                customerFilter_->addItem(q(customer.data().name) + " · " + q(customer.data().email),
                                         idValue(customer.data().userId));
            }
            selectComboId(customerFilter_, current);
            if (comboId(customerFilter_)) customerId = comboId(customerFilter_);
        }
        history_ = reservations_.getBookingHistory(customerId);
        table_->setSortingEnabled(false);
        table_->clearContents();
        table_->setRowCount(static_cast<int>(history_.size()));
        for (int row = 0; row < static_cast<int>(history_.size()); ++row) {
            const auto& h = history_[static_cast<std::size_t>(row)];
            const auto& r = h.reservation.data();
            const auto& f = h.flight.data();
            cell(table_, row, 0, "#" + idText(r.reservationId), r.reservationId);
            cell(table_, row, 1, q(h.customerName));
            cell(table_, row, 2, q(f.flightNumber));
            cell(table_, row, 3, q(f.originCode) + " → " + q(f.destinationCode));
            cell(table_, row, 4, q(f.departureDateTime));
            cell(table_, row, 5, q(r.seatNumber));
            cell(table_, row, 6, q(r.bookedAt));
            statusCell(table_, row, 7, statusText(r.status));
            cell(table_, row, 8, q(r.totalAmount.decimal()));
            statusCell(table_, row, 9, h.payment ? statusText(h.payment->data().status) : QStringLiteral("Not started"));
        }
        table_->setSortingEnabled(true);
        table_->sortItems(6, Qt::DescendingOrder);
        restoreSelection(table_, selection);
        summary_->setText(history_.empty() ? QStringLiteral("No bookings to show. Search for a flight to get started.")
            : QString::number(static_cast<int>(history_.size())) + QStringLiteral(" bookings, including cancelled and past reservations."));
        updateActions();
    });
}

const ReservationHistory* ReservationView::selectedBooking() const {
    const Id id = selectedId(table_);
    const auto found = std::find_if(history_.begin(), history_.end(), [id](const ReservationHistory& h) {
        return h.reservation.data().reservationId == id;
    });
    return found == history_.end() ? nullptr : &*found;
}

void ReservationView::updateActions() {
    const auto* selected = selectedBooking();
    const bool active = selected && selected->reservation.data().status != ReservationStatus::Cancelled;
    modify_->setEnabled(active && bookable(selected->flight));
    cancel_->setEnabled(selected && (selected->reservation.data().status == ReservationStatus::Pending
        || (selected->reservation.data().status == ReservationStatus::Confirmed && bookable(selected->flight))));
    pay_->setEnabled(selected && selected->reservation.data().status == ReservationStatus::Pending
                     && bookable(selected->flight));
    confirmation_->setEnabled(selected && selected->reservation.data().status == ReservationStatus::Confirmed);
}

void ReservationView::modifySelected() {
    const auto* selected = selectedBooking();
    if (!selected) return;
    const auto copy = *selected;
    guarded(this, QStringLiteral("Could not modify booking"), [this, copy] {
        BookingView dialog(search_, reservations_, customers_, session_, copy.flight.data().flightId, copy, this);
        if (dialog.exec() == QDialog::Accepted) changed_();
    });
}

void ReservationView::cancelSelected() {
    const auto* selected = selectedBooking();
    if (!selected) return;
    const Id id = selected->reservation.data().reservationId;
    QString explanation = QStringLiteral("Cancel booking #") + idText(id)
        + QStringLiteral(" and release its seat? The booking remains in your history.");
    if (selected->payment && selected->payment->data().status == PaymentStatus::Successful)
        explanation += QStringLiteral("\n\nThe simulated payment remains recorded. This simulation does not issue refunds.");
    if (!confirm(this, QStringLiteral("Cancel booking"), explanation)) return;
    guarded(this, QStringLiteral("Could not cancel booking"), [this, id] {
        reservations_.cancelReservation(id);
        changed_();
    });
}

void ReservationView::paySelected() {
    const auto* selected = selectedBooking();
    if (!selected) return;
    const auto copy = *selected;
    guarded(this, QStringLiteral("Could not open payment"), [this, copy] {
        PaymentView dialog(payments_, copy, this);
        dialog.exec();
        // A declined attempt is persisted even if the dialog is then closed.
        changed_();
    });
}

void ReservationView::showConfirmation() {
    const auto* selected = selectedBooking();
    if (!selected) return;
    const Id id = selected->reservation.data().reservationId;
    guarded(this, QStringLiteral("Could not generate confirmation"), [this, id] {
        textDocument(this, QStringLiteral("Booking confirmation"), q(reservations_.generateConfirmation(id)),
                     QStringLiteral("booking_") + idText(id) + QStringLiteral("_confirmation.txt"));
    });
}

CustomerManagementView::CustomerManagementView(CustomerManagementController& controller,
        Session& session, RefreshCallback changed, QWidget* parent)
    : QWidget(parent), controller_(controller), session_(session), changed_(std::move(changed)) {
    setObjectName(QStringLiteral("customerManagementView"));
    const bool self = session_.activeUser && session_.activeUser->getRole() == Role::Customer;
    auto* layout = page(this, self ? QStringLiteral("My profile") : QStringLiteral("Customers"),
        self ? QStringLiteral("Keep your name and contact email up to date.")
             : QStringLiteral("Create customer profiles and maintain their contact details."));
    if (self) {
        auto* form = new QFormLayout;
        name_ = new QLineEdit(this);
        name_->setObjectName(QStringLiteral("profileName"));
        email_ = new QLineEdit(this);
        email_->setObjectName(QStringLiteral("profileEmail"));
        email_->setMaxLength(254);
        form->addRow(QStringLiteral("Full name"), name_);
        form->addRow(QStringLiteral("Email"), email_);
        layout->addLayout(form);
        auto* save = button(QStringLiteral("Save profile"), QStringLiteral("saveProfileButton"), this, true);
        layout->addWidget(save, 0, Qt::AlignLeft);
        layout->addStretch();
        connect(save, &QPushButton::clicked, this, [this] { saveProfile(); });
    } else {
        auto* actions = new QHBoxLayout;
        auto* create = button(QStringLiteral("Add customer"), QStringLiteral("addCustomerButton"), this, true);
        edit_ = button(QStringLiteral("Edit selected"), QStringLiteral("editCustomerButton"), this);
        auto* refreshButton = button(QStringLiteral("Refresh"), QStringLiteral("refreshCustomersButton"), this);
        actions->addWidget(create);
        actions->addWidget(edit_);
        actions->addStretch();
        actions->addWidget(refreshButton);
        layout->addLayout(actions);
        table_ = table(this, QStringLiteral("customersTable"), {"Customer", "Email"}, 0);
        layout->addWidget(table_, 1);
        edit_->setEnabled(false);
        connect(create, &QPushButton::clicked, this, [this] { editCustomer(true); });
        connect(edit_, &QPushButton::clicked, this, [this] { editCustomer(false); });
        connect(refreshButton, &QPushButton::clicked, this, [this] { refresh(); });
        connect(table_, &QTableWidget::itemSelectionChanged, this, [this] { edit_->setEnabled(selectedId(table_) != 0); });
        connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { editCustomer(false); });
    }
}

void CustomerManagementView::refresh() {
    guarded(this, QStringLiteral("Could not load customer details"), [this] {
        if (!session_.activeUser) return;
        if (name_) {
            const auto customer = controller_.viewCustomer(session_.activeUser->data().userId);
            name_->setText(q(customer.data().name));
            email_->setText(q(customer.data().email));
        } else {
            const Id selection = selectedId(table_);
            customers_ = controller_.listCustomers();
            table_->setSortingEnabled(false);
            table_->clearContents();
            table_->setRowCount(static_cast<int>(customers_.size()));
            for (int row = 0; row < static_cast<int>(customers_.size()); ++row) {
                const auto& data = customers_[static_cast<std::size_t>(row)].data();
                cell(table_, row, 0, q(data.name), data.userId);
                cell(table_, row, 1, q(data.email));
            }
            table_->setSortingEnabled(true);
            table_->sortItems(0, Qt::AscendingOrder);
            restoreSelection(table_, selection);
            edit_->setEnabled(selectedId(table_) != 0);
        }
    });
}

void CustomerManagementView::saveProfile() {
    guarded(this, QStringLiteral("Could not save profile"), [this] {
        if (!session_.activeUser) throw AppError("Please sign in again.");
        controller_.updateCustomer(session_.activeUser->data().userId,
                                   s(name_->text().trimmed()), s(email_->text().trimmed()));
        changed_();
        message(this, QMessageBox::Information, QStringLiteral("Profile saved"),
                QStringLiteral("Your contact details have been updated."));
    });
}

void CustomerManagementView::editCustomer(bool create) {
    const Id id = table_ ? selectedId(table_) : 0;
    if (!create && !id) return;
    guarded(this, QStringLiteral("Could not open customer"), [this, create, id] {
        std::optional<Customer> existing;
        if (!create) existing = controller_.viewCustomer(id);
        QDialog dialog(this);
        dialog.setObjectName(QStringLiteral("customerDialog"));
        dialog.setWindowTitle(create ? QStringLiteral("Add customer") : QStringLiteral("Edit customer"));
        dialog.resize(520, 320);
        auto* layout = page(&dialog, dialog.windowTitle(), {});
        auto* form = new QFormLayout;
        auto* name = new QLineEdit(&dialog);
        name->setObjectName(QStringLiteral("customerName"));
        auto* email = new QLineEdit(&dialog);
        email->setObjectName(QStringLiteral("customerEmail"));
        email->setMaxLength(254);
        form->addRow(QStringLiteral("Full name"), name);
        form->addRow(QStringLiteral("Email"), email);
        QLineEdit* password = nullptr;
        QLineEdit* repeated = nullptr;
        if (create) {
            password = new QLineEdit(&dialog);
            password->setObjectName(QStringLiteral("customerPassword"));
            password->setEchoMode(QLineEdit::Password);
            repeated = new QLineEdit(&dialog);
            repeated->setObjectName(QStringLiteral("customerPasswordConfirm"));
            repeated->setEchoMode(QLineEdit::Password);
            form->addRow(QStringLiteral("Password"), password);
            form->addRow(QStringLiteral("Confirm password"), repeated);
        } else {
            name->setText(q(existing->data().name));
            email->setText(q(existing->data().email));
        }
        layout->addLayout(form);
        auto* actions = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
        actions->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("saveCustomerButton"));
        layout->addWidget(actions);
        connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(actions, &QDialogButtonBox::accepted, &dialog, [&, create, id] {
            guarded(&dialog, QStringLiteral("Could not save customer"), [&] {
                if (create) {
                    if (password->text() != repeated->text()) throw AppError("The passwords do not match.");
                    controller_.createCustomer(s(name->text().trimmed()), s(email->text().trimmed()), s(password->text()));
                } else controller_.updateCustomer(id, s(name->text().trimmed()), s(email->text().trimmed()));
                dialog.accept();
            });
        });
        if (dialog.exec() == QDialog::Accepted) changed_();
    });
}

AdminView::AdminView(FlightManagementController& controller, RefreshCallback changed, QWidget* parent)
    : QWidget(parent), controller_(controller), changed_(std::move(changed)) {
    setObjectName(QStringLiteral("adminView"));
    auto* layout = page(this, QStringLiteral("Flight administration"),
                         QStringLiteral("Maintain flights, routes and aircraft. Schedule times use UTC and fares use CAD."));
    auto* tabs = new QTabWidget(this);
    tabs->setObjectName(QStringLiteral("adminTabs"));
    layout->addWidget(tabs, 1);
    const auto section = [this, tabs](const QString& title, const QString& singular,
            const QString& tableName, const QStringList& headers, int stretch,
            QTableWidget*& target, QPushButton*& edit, QPushButton*& remove,
            std::function<void(bool)> open, std::function<void()> erase) {
        auto* container = new QWidget(tabs);
        auto* content = new QVBoxLayout(container);
        content->setContentsMargins(12, 14, 12, 12);
        content->setSpacing(12);
        auto* actions = new QHBoxLayout;
        auto* add = button(QStringLiteral("Add ") + singular.toLower(), "adminAdd" + singular, container, true);
        edit = button(QStringLiteral("Edit selected"), "adminEdit" + singular, container);
        remove = button(QStringLiteral("Remove selected"), "adminRemove" + singular, container, false, true);
        auto* reload = button(QStringLiteral("Refresh"), "adminRefresh" + singular, container);
        actions->addWidget(add);
        actions->addWidget(edit);
        actions->addWidget(remove);
        actions->addStretch();
        actions->addWidget(reload);
        content->addLayout(actions);
        target = table(container, tableName, headers, stretch);
        content->addWidget(target, 1);
        connect(add, &QPushButton::clicked, this, [open] { open(true); });
        connect(edit, &QPushButton::clicked, this, [open] { open(false); });
        connect(remove, &QPushButton::clicked, this, [erase] { erase(); });
        connect(reload, &QPushButton::clicked, this, [this] { refresh(); });
        connect(target, &QTableWidget::itemSelectionChanged, this, [this] { updateActions(); });
        connect(target, &QTableWidget::cellDoubleClicked, this, [open](int, int) { open(false); });
        tabs->addTab(container, title);
    };
    section("Flights", "Flight", "adminFlightsTable",
        {"Flight", "Route", "Departure (UTC)", "Arrival (UTC)", "Airline", "Fare (CAD)", "Aircraft", "Status"},
        1, flightsTable_, editFlight_, removeFlight_,
        [this](bool create) { editFlight(create); }, [this] { removeFlight(); });
    section("Routes", "Route", "adminRoutesTable", {"Origin", "Destination", "Distance (km)", "Duration (min)"},
        1, routesTable_, editRoute_, removeRoute_,
        [this](bool create) { editRoute(create); }, [this] { removeRoute(); });
    section("Aircraft", "Aircraft", "adminAircraftTable", {"Registration", "Model", "Seat capacity"},
        1, aircraftTable_, editAircraft_, removeAircraft_,
        [this](bool create) { editAircraft(create); }, [this] { removeAircraft(); });
    updateActions();
}

void AdminView::refresh() {
    guarded(this, QStringLiteral("Could not refresh administration"), [this] {
        const Id flightSelection = selectedId(flightsTable_);
        const Id routeSelection = selectedId(routesTable_);
        const Id aircraftSelection = selectedId(aircraftTable_);
        flights_ = controller_.listFlights();
        routes_ = controller_.listRoutes();
        aircraft_ = controller_.listAircraft();
        airports_ = controller_.listAirports();
        flightsTable_->setSortingEnabled(false);
        flightsTable_->clearContents();
        flightsTable_->setRowCount(static_cast<int>(flights_.size()));
        for (int row = 0; row < static_cast<int>(flights_.size()); ++row) {
            const auto& d = flights_[static_cast<std::size_t>(row)].data();
            const auto plane = std::find_if(aircraft_.begin(), aircraft_.end(), [&d](const Aircraft& a) {
                return a.aircraftId == d.aircraftId;
            });
            cell(flightsTable_, row, 0, q(d.flightNumber), d.flightId);
            cell(flightsTable_, row, 1, q(d.originCode) + " → " + q(d.destinationCode));
            cell(flightsTable_, row, 2, q(d.departureDateTime));
            cell(flightsTable_, row, 3, q(d.arrivalDateTime));
            cell(flightsTable_, row, 4, q(d.airline));
            cell(flightsTable_, row, 5, q(d.price.decimal()));
            cell(flightsTable_, row, 6, plane == aircraft_.end() ? idText(d.aircraftId) : q(plane->registrationNumber));
            statusCell(flightsTable_, row, 7, statusText(d.status));
        }
        flightsTable_->setSortingEnabled(true);
        flightsTable_->sortItems(2, Qt::AscendingOrder);
        restoreSelection(flightsTable_, flightSelection);
        routesTable_->setSortingEnabled(false);
        routesTable_->clearContents();
        routesTable_->setRowCount(static_cast<int>(routes_.size()));
        for (int row = 0; row < static_cast<int>(routes_.size()); ++row) {
            const auto& r = routes_[static_cast<std::size_t>(row)];
            cell(routesTable_, row, 0, q(r.originCode), r.routeId);
            cell(routesTable_, row, 1, q(r.destinationCode));
            cell(routesTable_, row, 2, QString::number(r.distanceKm, 'f', 1));
            cell(routesTable_, row, 3, QString::number(r.estimatedDurationMinutes));
        }
        routesTable_->setSortingEnabled(true);
        routesTable_->sortItems(0, Qt::AscendingOrder);
        restoreSelection(routesTable_, routeSelection);
        aircraftTable_->setSortingEnabled(false);
        aircraftTable_->clearContents();
        aircraftTable_->setRowCount(static_cast<int>(aircraft_.size()));
        for (int row = 0; row < static_cast<int>(aircraft_.size()); ++row) {
            const auto& a = aircraft_[static_cast<std::size_t>(row)];
            cell(aircraftTable_, row, 0, q(a.registrationNumber), a.aircraftId);
            cell(aircraftTable_, row, 1, q(a.model));
            cell(aircraftTable_, row, 2, QString::number(a.capacity));
        }
        aircraftTable_->setSortingEnabled(true);
        aircraftTable_->sortItems(0, Qt::AscendingOrder);
        restoreSelection(aircraftTable_, aircraftSelection);
        updateActions();
    });
}

void AdminView::updateActions() {
    if (editFlight_) editFlight_->setEnabled(flightsTable_ && selectedId(flightsTable_) != 0);
    if (removeFlight_) removeFlight_->setEnabled(flightsTable_ && selectedId(flightsTable_) != 0);
    if (editRoute_) editRoute_->setEnabled(routesTable_ && selectedId(routesTable_) != 0);
    if (removeRoute_) removeRoute_->setEnabled(routesTable_ && selectedId(routesTable_) != 0);
    if (editAircraft_) editAircraft_->setEnabled(aircraftTable_ && selectedId(aircraftTable_) != 0);
    if (removeAircraft_) removeAircraft_->setEnabled(aircraftTable_ && selectedId(aircraftTable_) != 0);
}

void AdminView::editFlight(bool create) {
    const Id id = selectedId(flightsTable_);
    if (!create && !id) return;
    guarded(this, QStringLiteral("Could not open flight editor"), [this, create, id] {
        if (routes_.empty() || aircraft_.empty())
            throw AppError("Add a route and an aircraft before creating a flight.");
        FlightData draft;
        if (!create) {
            const auto existing = std::find_if(flights_.begin(), flights_.end(), [id](const Flight& f) {
                return f.data().flightId == id;
            });
            if (existing == flights_.end()) throw AppError("Select a flight and try again.");
            draft = existing->data();
        }
        QDialog dialog(this);
        dialog.setObjectName(QStringLiteral("flightEditorDialog"));
        dialog.setWindowTitle(create ? QStringLiteral("Add flight") : QStringLiteral("Edit flight"));
        dialog.resize(650, 530);
        auto* layout = page(&dialog, dialog.windowTitle(), QStringLiteral("Enter schedule times in UTC. Fares are in CAD."));
        auto* form = new QFormLayout;
        form->setSpacing(12);
        auto* number = new QLineEdit(q(draft.flightNumber), &dialog);
        number->setObjectName(QStringLiteral("adminFlightNumber"));
        auto* airline = new QLineEdit(q(draft.airline), &dialog);
        airline->setObjectName(QStringLiteral("adminFlightAirline"));
        auto* route = new QComboBox(&dialog);
        route->setObjectName(QStringLiteral("adminFlightRoute"));
        for (const auto& value : routes_) route->addItem(routeLabel(value), idValue(value.routeId));
        auto* aircraft = new QComboBox(&dialog);
        aircraft->setObjectName(QStringLiteral("adminFlightAircraft"));
        for (const auto& value : aircraft_)
            aircraft->addItem(q(value.registrationNumber) + " · " + q(value.model)
                + " · " + QString::number(value.capacity) + " seats", idValue(value.aircraftId));
        if (!create) { selectComboId(route, draft.routeId); selectComboId(aircraft, draft.aircraftId); }
        const auto initialDeparture = create ? QDateTime::currentDateTimeUtc().addDays(7) : parseUtc(draft.departureDateTime);
        const auto initialArrival = create ? initialDeparture.addSecs(2 * 60 * 60) : parseUtc(draft.arrivalDateTime);
        auto* departure = new QDateTimeEdit(initialDeparture, &dialog);
        departure->setObjectName(QStringLiteral("adminFlightDeparture"));
        auto* arrival = new QDateTimeEdit(initialArrival, &dialog);
        arrival->setObjectName(QStringLiteral("adminFlightArrival"));
        for (auto* field : {departure, arrival}) {
            field->setTimeSpec(Qt::UTC);
            field->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
            field->setCalendarPopup(true);
        }
        auto* price = new QLineEdit(q(draft.price.decimal()), &dialog);
        price->setObjectName(QStringLiteral("adminFlightPrice"));
        price->setPlaceholderText(QStringLiteral("249.00"));
        auto* status = new QComboBox(&dialog);
        status->setObjectName(QStringLiteral("adminFlightStatus"));
        for (auto value : {FlightStatus::Scheduled, FlightStatus::Departed, FlightStatus::Completed,
                           FlightStatus::Cancelled, FlightStatus::Archived})
            status->addItem(statusText(value), static_cast<int>(value));
        status->setCurrentIndex(status->findData(static_cast<int>(draft.status)));
        status->setEnabled(!create);
        form->addRow(QStringLiteral("Flight number"), number);
        form->addRow(QStringLiteral("Airline"), airline);
        form->addRow(QStringLiteral("Route"), route);
        form->addRow(QStringLiteral("Aircraft"), aircraft);
        form->addRow(QStringLiteral("Departure (UTC)"), departure);
        form->addRow(QStringLiteral("Arrival (UTC)"), arrival);
        form->addRow(QStringLiteral("Fare (CAD)"), price);
        form->addRow(QStringLiteral("Status"), status);
        layout->addLayout(form);
        auto* actions = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
        actions->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("saveFlightButton"));
        layout->addWidget(actions);
        connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(actions, &QDialogButtonBox::accepted, &dialog, [&, draft]() mutable {
            guarded(&dialog, QStringLiteral("Could not save flight"), [&] {
                draft.flightNumber = s(number->text().trimmed());
                draft.airline = s(airline->text().trimmed());
                draft.routeId = comboId(route);
                draft.aircraftId = comboId(aircraft);
                draft.departureDateTime = s(departure->dateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
                draft.arrivalDateTime = s(arrival->dateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
                draft.price = Money::parse(s(price->text().trimmed()));
                draft.status = static_cast<FlightStatus>(status->currentData().toInt());
                if (create) controller_.addFlight(Flight(draft));
                else controller_.updateFlight(Flight(draft));
                dialog.accept();
            });
        });
        if (dialog.exec() == QDialog::Accepted) changed_();
    });
}

void AdminView::editRoute(bool create) {
    const Id id = selectedId(routesTable_);
    if (!create && !id) return;
    guarded(this, QStringLiteral("Could not open route editor"), [this, create, id] {
        if (airports_.size() < 2) throw AppError("At least two airports are required to define a route.");
        Route draft;
        if (!create) {
            const auto found = std::find_if(routes_.begin(), routes_.end(), [id](const Route& r) { return r.routeId == id; });
            if (found == routes_.end()) throw AppError("Select a route and try again.");
            draft = *found;
        }
        QDialog dialog(this);
        dialog.setObjectName(QStringLiteral("routeEditorDialog"));
        dialog.setWindowTitle(create ? QStringLiteral("Add route") : QStringLiteral("Edit route"));
        dialog.resize(560, 350);
        auto* layout = page(&dialog, dialog.windowTitle(), QStringLiteral("A route has one origin and one destination."));
        auto* form = new QFormLayout;
        auto* origin = new QComboBox(&dialog);
        origin->setObjectName(QStringLiteral("adminRouteOrigin"));
        auto* destination = new QComboBox(&dialog);
        destination->setObjectName(QStringLiteral("adminRouteDestination"));
        for (const auto& airport : airports_) {
            const auto display = q(airport.airportCode) + " · " + q(airport.airportName);
            origin->addItem(display, idValue(airport.airportId));
            destination->addItem(display, idValue(airport.airportId));
        }
        if (create) destination->setCurrentIndex(1);
        else { selectComboId(origin, draft.originAirportId); selectComboId(destination, draft.destinationAirportId); }
        auto* distance = new QDoubleSpinBox(&dialog);
        distance->setObjectName(QStringLiteral("adminRouteDistance"));
        distance->setRange(0.01, 1000000.0);
        distance->setDecimals(2);
        distance->setValue(create ? 500.0 : draft.distanceKm);
        auto* duration = new QSpinBox(&dialog);
        duration->setObjectName(QStringLiteral("adminRouteDuration"));
        duration->setRange(1, std::numeric_limits<int>::max());
        duration->setValue(create ? 60 : draft.estimatedDurationMinutes);
        form->addRow(QStringLiteral("Origin"), origin);
        form->addRow(QStringLiteral("Destination"), destination);
        form->addRow(QStringLiteral("Distance (km)"), distance);
        form->addRow(QStringLiteral("Estimated duration (min)"), duration);
        layout->addLayout(form);
        auto* actions = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
        actions->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("saveRouteButton"));
        layout->addWidget(actions);
        connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(actions, &QDialogButtonBox::accepted, &dialog, [&, draft]() mutable {
            guarded(&dialog, QStringLiteral("Could not save route"), [&] {
                draft.originAirportId = comboId(origin);
                draft.destinationAirportId = comboId(destination);
                draft.distanceKm = distance->value();
                draft.estimatedDurationMinutes = duration->value();
                if (create) controller_.addRoute(draft); else controller_.updateRoute(draft);
                dialog.accept();
            });
        });
        if (dialog.exec() == QDialog::Accepted) changed_();
    });
}

void AdminView::editAircraft(bool create) {
    const Id id = selectedId(aircraftTable_);
    if (!create && !id) return;
    guarded(this, QStringLiteral("Could not open aircraft editor"), [this, create, id] {
        Aircraft draft;
        if (!create) {
            const auto found = std::find_if(aircraft_.begin(), aircraft_.end(), [id](const Aircraft& a) { return a.aircraftId == id; });
            if (found == aircraft_.end()) throw AppError("Select an aircraft and try again.");
            draft = *found;
        }
        QDialog dialog(this);
        dialog.setObjectName(QStringLiteral("aircraftEditorDialog"));
        dialog.setWindowTitle(create ? QStringLiteral("Add aircraft") : QStringLiteral("Edit aircraft"));
        dialog.resize(520, 300);
        auto* layout = page(&dialog, dialog.windowTitle(), QStringLiteral("Seats are numbered from 1 to the aircraft's capacity."));
        auto* form = new QFormLayout;
        auto* registration = new QLineEdit(q(draft.registrationNumber), &dialog);
        registration->setObjectName(QStringLiteral("adminAircraftRegistration"));
        auto* model = new QLineEdit(q(draft.model), &dialog);
        model->setObjectName(QStringLiteral("adminAircraftModel"));
        auto* capacity = new QSpinBox(&dialog);
        capacity->setObjectName(QStringLiteral("adminAircraftCapacity"));
        capacity->setRange(1, std::numeric_limits<int>::max());
        capacity->setValue(create ? 180 : draft.capacity);
        form->addRow(QStringLiteral("Registration"), registration);
        form->addRow(QStringLiteral("Model"), model);
        form->addRow(QStringLiteral("Seat capacity"), capacity);
        layout->addLayout(form);
        auto* actions = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
        actions->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("saveAircraftButton"));
        layout->addWidget(actions);
        connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(actions, &QDialogButtonBox::accepted, &dialog, [&, draft]() mutable {
            guarded(&dialog, QStringLiteral("Could not save aircraft"), [&] {
                draft.registrationNumber = s(registration->text().trimmed().toUpper());
                draft.model = s(model->text().trimmed());
                draft.capacity = capacity->value();
                if (create) controller_.addAircraft(draft); else controller_.updateAircraft(draft);
                dialog.accept();
            });
        });
        if (dialog.exec() == QDialog::Accepted) changed_();
    });
}

void AdminView::removeFlight() {
    const Id id = selectedId(flightsTable_);
    if (!id || !confirm(this, QStringLiteral("Remove flight"),
            QStringLiteral("Remove the selected flight from active scheduling? Referenced booking history is retained. Unresolved bookings must be handled first."))) return;
    guarded(this, QStringLiteral("Could not remove flight"), [this, id] { controller_.removeFlight(id); changed_(); });
}

void AdminView::removeRoute() {
    const Id id = selectedId(routesTable_);
    if (!id || !confirm(this, QStringLiteral("Remove route"),
            QStringLiteral("Remove the selected route? A route that is referenced by a flight cannot be removed."))) return;
    guarded(this, QStringLiteral("Could not remove route"), [this, id] { controller_.removeRoute(id); changed_(); });
}

void AdminView::removeAircraft() {
    const Id id = selectedId(aircraftTable_);
    if (!id || !confirm(this, QStringLiteral("Remove aircraft"),
            QStringLiteral("Remove the selected aircraft? An aircraft that is referenced by a flight cannot be removed."))) return;
    guarded(this, QStringLiteral("Could not remove aircraft"), [this, id] { controller_.removeAircraft(id); changed_(); });
}

PromotionView::PromotionView(const Promotion& promotion, QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("promotionDialog"));
    setWindowTitle(QStringLiteral("This month's promotional news"));
    resize(560, 320);
    auto* layout = page(this, QStringLiteral("This month's news"), {});
    layout->addWidget(label(q(promotion.title), this, QStringLiteral("promotionTitle")));
    layout->addWidget(label(q(promotion.description), this, QStringLiteral("promotionDescription")));
    const int decimals = promotion.discountBasisPoints % 100 == 0 ? 0 : 2;
    layout->addWidget(label(QString::number(promotion.discountBasisPoints / 100.0, 'f', decimals)
        + QStringLiteral("% promotional offer"), this, QStringLiteral("promotionOffer")));
    layout->addWidget(label(QStringLiteral("Valid ") + q(promotion.startDate) + QStringLiteral(" through ")
        + q(promotion.endDate) + QStringLiteral(" (UTC dates)"), this, QStringLiteral("mutedText")));
    layout->addWidget(label(QStringLiteral("Promotional news is informational in this demonstration. Displayed booking fares remain unchanged."),
                             this, QStringLiteral("mutedText")));
    layout->addStretch();
    auto* dismiss = button(QStringLiteral("Got it"), QStringLiteral("promotionDismiss"), this, true);
    layout->addWidget(dismiss, 0, Qt::AlignRight);
    connect(dismiss, &QPushButton::clicked, this, &QDialog::accept);
}

void PromotionView::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    shown_ = true;
}

MainWindow::MainWindow(LoginController& login, FlightSearchController& search,
        ReservationManagementController& reservations, PaymentController& payment,
        CustomerManagementController& customers, FlightManagementController& administration,
        PromotionController& promotions, Session& session, const std::string& databasePath,
        QWidget* parent)
    : QMainWindow(parent), loginController_(login), searchController_(search),
      reservationController_(reservations), paymentController_(payment), customerController_(customers),
      adminController_(administration), promotionController_(promotions), session_(session),
      databasePath_(databasePath) {
    setObjectName(QStringLiteral("mainWindow"));
    setWindowTitle(QStringLiteral("Flight Reservation System"));
    resize(1360, 850);
    setMinimumSize(1080, 700);
    setStyleSheet(QStringLiteral(R"QSS(
        QWidget { color:#203449; font-family:"Segoe UI","Inter",sans-serif; font-size:10pt; }
        QMainWindow, QDialog { background:#F3F6FA; }
        QLabel#pageTitle { font-size:21pt; font-weight:700; color:#153047; }
        QLabel#pageSubtitle, QLabel#mutedText { color:#63768A; }
        QLabel#eyebrow { color:#087F82; font-size:9pt; font-weight:700; }
        QFrame#loginCard { background:white; border:1px solid #DCE5EE; border-radius:14px; }
        QFrame#sidebar { background:#153047; border:0; }
        QFrame#sidebar QLabel { color:#D9E5EF; }
        QFrame#sidebar QLabel#sidebarBrand { color:white; font-size:20pt; font-weight:700; }
        QFrame#sidebar QLabel#sidebarRole { color:#81DBD5; font-weight:700; }
        QFrame#sidebar QLabel#sidebarName { color:white; font-size:13pt; font-weight:600; }
        QPushButton { background:white; border:1px solid #CCD8E3; border-radius:6px; padding:8px 13px; }
        QPushButton:hover { background:#EAF3F6; border-color:#8BB8C0; }
        QPushButton:pressed { background:#D8EAEE; }
        QPushButton[primary="true"] { background:#087F82; border-color:#087F82; color:white; font-weight:600; }
        QPushButton[primary="true"]:hover { background:#076E72; }
        QPushButton[destructive="true"] { color:#A63F45; background:#FFF7F7; border-color:#EACACD; }
        QPushButton:disabled { background:#EDF1F5; color:#9AA7B4; border-color:#DEE5EC; }
        QPushButton#logoutButton { background:#25465E; color:white; border-color:#47657B; }
        QLineEdit, QComboBox, QDateEdit, QDateTimeEdit, QSpinBox, QDoubleSpinBox {
            background:white; border:1px solid #CAD6E2; border-radius:6px; padding:7px; selection-background-color:#BFE3E2;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDateTimeEdit:focus { border-color:#087F82; }
        QLineEdit:disabled, QComboBox:disabled, QDateEdit:disabled { background:#EDF1F5; color:#7B8B9B; }
        QComboBox::drop-down { width:23px; border:0; }
        QCheckBox { spacing:8px; }
        QTabWidget::pane { border:1px solid #DCE5EE; background:white; border-radius:5px; }
        QTabBar::tab { background:#E7EEF5; color:#526A7F; padding:11px 19px; margin-right:3px; }
        QTabBar::tab:selected { background:white; color:#087F82; font-weight:700; border-bottom:3px solid #087F82; }
        QTableWidget { background:white; alternate-background-color:#F5F8FB; border:1px solid #DCE5EE;
                       border-radius:5px; selection-background-color:#D8EFED; selection-color:#173D48; }
        QTableWidget::item { padding:7px; border-bottom:1px solid #EDF2F7; }
        QHeaderView::section { background:#EDF3F8; color:#486176; border:0; border-bottom:1px solid #DCE5EE;
                               padding:10px 8px; font-weight:600; }
        QPlainTextEdit { background:white; border:1px solid #CCD8E3; border-radius:6px; padding:10px; }
        QLabel#promotionTitle { font-size:18pt; font-weight:700; color:#153047; }
        QLabel#promotionOffer { font-size:23pt; font-weight:700; color:#087F82; }
        QStatusBar { color:#63768A; background:#F3F6FA; }
    )QSS"));
    pages_ = new QStackedWidget(this);
    pages_->setObjectName(QStringLiteral("mainPages"));
    setCentralWidget(pages_);
    login_ = new LoginView(loginController_, [this] { showWorkspace(); }, pages_);
    pages_->addWidget(login_);
    auto* account = menuBar()->addMenu(QStringLiteral("Account"));
    auto* signOutAction = account->addAction(QStringLiteral("Sign out"));
    signOutAction->setObjectName(QStringLiteral("signOutAction"));
    connect(signOutAction, &QAction::triggered, this, [this] { signOut(); });
    auto* help = menuBar()->addMenu(QStringLiteral("Help"));
    auto* about = help->addAction(QStringLiteral("About & data location"));
    about->setObjectName(QStringLiteral("aboutAction"));
    connect(about, &QAction::triggered, this, [this] {
        message(this, QMessageBox::Information, QStringLiteral("About Flight Reservation System"),
            QStringLiteral("ENSF 614 · Standalone desktop flight reservation project\n\n")
            + QStringLiteral("All schedule times are UTC. Prices are in CAD. Payments are simulated.\n\n")
            + QStringLiteral("Local database:\n") + q(databasePath_));
    });
    statusBar()->showMessage(QStringLiteral("All times UTC  ·  Amounts in CAD  ·  Simulated payments"));
    pages_->setCurrentWidget(login_);
    login_->focusEmail();
}

void MainWindow::discardWorkspace() {
    if (workspace_) {
        workspace_->hide();
        workspace_->setEnabled(false);
        for (auto* existingTable : workspace_->findChildren<QTableWidget*>()) {
            existingTable->clearContents();
            existingTable->setRowCount(0);
        }
        for (auto* input : workspace_->findChildren<QLineEdit*>()) input->clear();
        pages_->removeWidget(workspace_);
        workspace_->deleteLater();
    }
    workspace_ = nullptr;
    userName_ = nullptr;
    userEmail_ = nullptr;
    searchView_ = nullptr;
    reservationView_ = nullptr;
    customerView_ = nullptr;
    adminView_ = nullptr;
}

void MainWindow::showWorkspace() {
    if (!session_.activeUser) throw AppError("Please sign in again.");
    discardWorkspace();
    workspace_ = new QWidget(pages_);
    workspace_->setObjectName(QStringLiteral("roleWorkspace"));
    auto* layout = new QHBoxLayout(workspace_);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto* sidebar = new QFrame(workspace_);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(215);
    auto* side = new QVBoxLayout(sidebar);
    side->setContentsMargins(20, 28, 20, 24);
    side->setSpacing(16);
    side->addWidget(label(QStringLiteral("Flight\nReservations"), sidebar, QStringLiteral("sidebarBrand")));
    side->addWidget(label(QStringLiteral("DESKTOP BOOKING"), sidebar, QStringLiteral("sidebarRole")));
    side->addSpacing(30);
    userName_ = label(q(session_.activeUser->data().name), sidebar, QStringLiteral("sidebarName"));
    userEmail_ = label(q(session_.activeUser->data().email), sidebar, QStringLiteral("sidebarEmail"));
    side->addWidget(userName_);
    side->addWidget(userEmail_);
    side->addWidget(label(roleText(session_.activeUser->getRole()), sidebar, QStringLiteral("sidebarRole")));
    side->addStretch();
    side->addWidget(label(QStringLiteral("Schedule times · UTC\nCurrency · CAD"), sidebar));
    auto* logout = button(QStringLiteral("Sign out"), QStringLiteral("logoutButton"), sidebar);
    side->addWidget(logout);
    connect(logout, &QPushButton::clicked, this, [this] { signOut(); });
    layout->addWidget(sidebar);
    auto* tabs = new QTabWidget(workspace_);
    tabs->setObjectName(QStringLiteral("mainTabs"));
    layout->addWidget(tabs, 1);
    const RefreshCallback changed = [this] { refreshAll(); };
    const Role role = session_.activeUser->getRole();
    if (role == Role::Admin) {
        adminView_ = new AdminView(adminController_, changed, tabs);
        tabs->addTab(adminView_, QStringLiteral("Administration"));
    } else {
        searchView_ = new FlightSearchView(searchController_, reservationController_, customerController_, session_, changed, tabs);
        reservationView_ = new ReservationView(reservationController_, searchController_, paymentController_, customerController_, session_, changed, tabs);
        customerView_ = new CustomerManagementView(customerController_, session_, changed, tabs);
        tabs->addTab(searchView_, QStringLiteral("Search flights"));
        tabs->addTab(reservationView_, role == Role::Customer ? QStringLiteral("My bookings") : QStringLiteral("All bookings"));
        tabs->addTab(customerView_, role == Role::Customer ? QStringLiteral("My profile") : QStringLiteral("Customers"));
    }
    pages_->addWidget(workspace_);
    pages_->setCurrentWidget(workspace_);
    refreshAll();
    if (role == Role::Customer) {
        const Id id = session_.activeUser->data().userId;
        QTimer::singleShot(0, this, [this, id] { showMonthlyPromotion(id); });
    }
}

void MainWindow::refreshAll() {
    if (!session_.activeUser || !workspace_) return;
    if (userName_) userName_->setText(q(session_.activeUser->data().name));
    if (userEmail_) userEmail_->setText(q(session_.activeUser->data().email));
    if (searchView_) searchView_->refresh();
    if (reservationView_) reservationView_->refresh();
    if (customerView_) customerView_->refresh();
    if (adminView_) adminView_->refresh();
}

void MainWindow::signOut() {
    loginController_.logout();
    pages_->setCurrentWidget(login_);
    discardWorkspace();
    login_->clearCredentials();
    login_->focusEmail();
}

void MainWindow::showMonthlyPromotion(Id customerId) {
    if (!session_.activeUser || session_.activeUser->getRole() != Role::Customer
        || session_.activeUser->data().userId != customerId) return;
    guarded(this, QStringLiteral("Could not load monthly news"), [this, customerId] {
        const auto promotion = promotionController_.getMonthlyPromotion(customerId);
        if (!promotion) return;
        PromotionView dialog(*promotion, this);
        dialog.exec();
        // Closing the window still means the customer saw the promotion.
        // Never record a selection that failed to reach a visible dialog.
        if (dialog.wasShown() && session_.activeUser
            && session_.activeUser->data().userId == customerId)
            promotionController_.recordShown(customerId, promotion->promotionId);
    });
}

} // namespace frs::ui
