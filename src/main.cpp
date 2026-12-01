#include "frs/ApplicationServices.h"
#include "frs/ui/Views.h"
#include "EmbeddedSql.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QMessageBox>
#include <QPixmap>
#include <QStandardPaths>
#include <QTimer>
#include <iostream>

int main(int argc,char* argv[]){
    QApplication app(argc,argv);
    QApplication::setApplicationName("FlightReservationSystem");
    QApplication::setOrganizationName("ENSF614");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setStyle("Fusion");
    QCommandLineParser parser;
    parser.setApplicationDescription("ENSF 614 - standalone C++ flight reservation system");
    parser.addHelpOption();parser.addVersionOption();
    parser.addOption({{"d","database"},"Open an existing SQLite database.","path"});
    parser.addOption({"init","Create a new demonstration database at this path and exit; never overwrite.","path"});
    parser.addOption({"verify","Verify the selected/default database and exit."});
    parser.addOption({"smoke-test","Open the login window briefly, then exit (for build verification)."});
    parser.addOption({"screenshot","With --smoke-test, save the login window as a PNG.","path"});
    parser.process(app);
    try {
        if(parser.isSet("init")){
            auto path=std::filesystem::u8path(parser.value("init").toUtf8().constData());
            frs::Database::initialize(path,frs::embedded::schema,frs::embedded::seed);
            std::cout<<"Created "<<std::filesystem::absolute(path).u8string()<<'\n';return 0;
        }
        std::filesystem::path path;
        if(parser.isSet("database"))path=std::filesystem::u8path(parser.value("database").toUtf8().constData());
        else {
            const auto location=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
            if(location.isEmpty())throw frs::AppError("No writable application data directory is available.");
            path=std::filesystem::u8path((location+"/flights.db").toUtf8().constData());
            if(!std::filesystem::exists(path)&&!parser.isSet("verify"))
                frs::Database::initialize(path,frs::embedded::schema,frs::embedded::seed);
        }
        frs::ApplicationServices services(path);
        if(parser.isSet("verify")){
            const auto issues=services.database.verify();
            for(const auto& issue:issues)std::cerr<<issue<<'\n';
            if(!issues.empty())return 1;
            std::cout<<"PASS: schema, integrity and foreign-key checks. "<<std::filesystem::absolute(path).u8string()<<'\n';return 0;
        }
        frs::ui::MainWindow window(services.login,services.search,services.bookings,services.payment,
            services.customers,services.management,services.promotion,services.session,
            std::filesystem::absolute(path).u8string());
        window.show();
        if(parser.isSet("smoke-test")){
            QTimer::singleShot(500,&window,[&]{
                bool saved=true;
                if(parser.isSet("screenshot"))saved=window.grab().save(parser.value("screenshot"));
                app.exit(saved?0:1);
            });
        }
        return app.exec();
    } catch(const std::exception& error){
        std::cerr<<error.what()<<'\n';
        if(!parser.isSet("init")&&!parser.isSet("verify"))
            QMessageBox::critical(nullptr,"Flight Reservation System",QString::fromUtf8(error.what()));
        return 1;
    }
}
