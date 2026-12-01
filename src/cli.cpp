#include "frs/ApplicationServices.h"
#include "EmbeddedSql.h"
#include <iostream>

// Small C++ maintenance executable: no GUI, Python or database server required.
int main(int argc,char* argv[]){
    try {
        if(argc!=3){std::cout<<"Usage: frs_db_tool init|verify|list-flights path/to/flights.db\n";return 2;}
        const std::string command=argv[1];const auto path=std::filesystem::u8path(argv[2]);
        if(command=="init"){
            frs::Database::initialize(path,frs::embedded::schema,frs::embedded::seed);
            std::cout<<"Created: "<<std::filesystem::absolute(path).u8string()<<'\n';return 0;
        }
        frs::ApplicationServices app(path);
        if(command=="verify"){
            const auto errors=app.database.verify();
            for(const auto& e:errors)std::cerr<<e<<'\n';
            if(!errors.empty())return 1;
            std::cout<<"PASS | SQLite "<<app.database.sqliteVersion()<<" | "<<std::filesystem::absolute(path).u8string()<<'\n';return 0;
        }
        if(command=="list-flights"){
            for(const auto& flight:app.flights.listAll()){
                const auto& f=flight.data();
                std::cout<<f.flightId<<" | "<<f.flightNumber<<" | "<<f.originCode<<" -> "<<f.destinationCode<<" | "<<f.departureDateTime<<" UTC | "<<f.price.format()<<" | "<<f.availableSeats<<" seats | "<<frs::toString(f.status)<<'\n';
            }
            return 0;
        }
        std::cerr<<"Unknown command. Use init, verify or list-flights.\n";return 2;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
