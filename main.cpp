#include "Domain.h"
#include "DatabaseManager.h"
#include "Controllers.h"
#include "MainWindow.h"
#include <QApplication>
#include <QDate>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    DatabaseManager db("flight_reservation.db");
    if (!db.initialize()) {
        QMessageBox::critical(nullptr, "Database Error", "Unable to initialize local SQLite database.");
        return 1;
    }

    AuthController authCtrl(db);
    FlightSearchController searchCtrl(db);
    PaymentController paymentCtrl(db);
    BookingController bookingCtrl(db, paymentCtrl);
    CustomerController customerCtrl(db);
    AdminFlightController adminCtrl(db);

    LoginDialog loginDialog(authCtrl);
    if (loginDialog.exec() != QDialog::Accepted) {
        return 0;
    }

    auto user = loginDialog.takeUser();
    if (!user) {
        return 0;
    }

    MainWindow mainWin(std::move(user), searchCtrl, bookingCtrl, paymentCtrl, customerCtrl, adminCtrl);
    mainWin.show();

    QDate today = QDate::currentDate();
    std::string ym = today.toString("yyyy-MM").toStdString();
    std::string fullDate = today.toString("yyyy-MM-dd").toStdString();
    mainWin.showPromotionIfAvailable(authCtrl.checkMonthlyPromotion(ym, fullDate));

    return app.exec();
}
