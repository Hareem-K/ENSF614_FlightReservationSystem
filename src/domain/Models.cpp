#include "frs/domain/Models.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <limits>
#include <regex>
#include <sstream>

namespace frs {
std::string toString(Role v){switch(v){case Role::Customer:return "CUSTOMER";case Role::FlightAgent:return "FLIGHT_AGENT";case Role::Admin:return "ADMIN";}throw AppError("Invalid role.");}
std::string toString(FlightStatus v){switch(v){case FlightStatus::Scheduled:return "SCHEDULED";case FlightStatus::Departed:return "DEPARTED";case FlightStatus::Completed:return "COMPLETED";case FlightStatus::Cancelled:return "CANCELLED";case FlightStatus::Archived:return "ARCHIVED";}throw AppError("Invalid flight status.");}
std::string toString(ReservationStatus v){switch(v){case ReservationStatus::Pending:return "PENDING";case ReservationStatus::Confirmed:return "CONFIRMED";case ReservationStatus::Cancelled:return "CANCELLED";}throw AppError("Invalid reservation status.");}
std::string toString(PaymentStatus v){switch(v){case PaymentStatus::Pending:return "PENDING";case PaymentStatus::Successful:return "SUCCESSFUL";case PaymentStatus::Failed:return "FAILED";}throw AppError("Invalid payment status.");}
Role roleFromString(const std::string& v){if(v=="CUSTOMER")return Role::Customer;if(v=="FLIGHT_AGENT")return Role::FlightAgent;if(v=="ADMIN")return Role::Admin;throw AppError("Unknown stored user role.");}
FlightStatus flightStatusFromString(const std::string& v){for(auto x:{FlightStatus::Scheduled,FlightStatus::Departed,FlightStatus::Completed,FlightStatus::Cancelled,FlightStatus::Archived})if(toString(x)==v)return x;throw AppError("Unknown stored flight status.");}
ReservationStatus reservationStatusFromString(const std::string& v){for(auto x:{ReservationStatus::Pending,ReservationStatus::Confirmed,ReservationStatus::Cancelled})if(toString(x)==v)return x;throw AppError("Unknown stored reservation status.");}
PaymentStatus paymentStatusFromString(const std::string& v){for(auto x:{PaymentStatus::Pending,PaymentStatus::Successful,PaymentStatus::Failed})if(toString(x)==v)return x;throw AppError("Unknown stored payment status.");}

Money::Money(std::int64_t cents):cents_(cents){if(cents<0)throw AppError("An amount cannot be negative.");}
Money Money::parse(const std::string& input){
    const auto value=trim(input);
    if(!std::regex_match(value,std::regex("[0-9]+(\\.[0-9]{1,2})?")))
        throw AppError("Enter a non-negative amount with at most two decimal places, for example 249.00.");
    const auto dot=value.find('.');
    const auto whole=value.substr(0,dot);
    const auto fraction=dot==std::string::npos?std::string():value.substr(dot+1);
    std::int64_t dollars=0;
    constexpr auto limit=std::numeric_limits<std::int64_t>::max();
    for(char c:whole){const int digit=c-'0';if(dollars>(limit/100-digit)/10)throw AppError("Amount is too large.");dollars=dollars*10+digit;}
    int cents=fraction.empty()?0:(fraction[0]-'0')*10;
    if(fraction.size()==2)cents+=fraction[1]-'0';
    if(dollars>(limit-cents)/100)throw AppError("Amount is too large.");
    return Money(dollars*100+cents);
}
std::string Money::decimal() const {std::ostringstream out;out<<cents_/100<<'.'<<std::setw(2)<<std::setfill('0')<<cents_%100;return out.str();}
std::string trim(std::string value){auto nonspace=[](unsigned char c){return !std::isspace(c);};value.erase(value.begin(),std::find_if(value.begin(),value.end(),nonspace));value.erase(std::find_if(value.rbegin(),value.rend(),nonspace).base(),value.end());return value;}
std::string upper(std::string value){std::transform(value.begin(),value.end(),value.begin(),[](unsigned char c){return static_cast<char>(std::toupper(c));});return value;}
std::string utcNow(){
    auto now=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm,&now);
#else
    gmtime_r(&now,&tm);
#endif
    std::array<char,32> buffer{};
    if(!std::strftime(buffer.data(),buffer.size(),"%Y-%m-%d %H:%M:%S",&tm))throw AppError("Could not read the current UTC time.");
    return buffer.data();
}
bool validDate(const std::string& v){
    if(v.size()!=10 || v[4]!='-' || v[7]!='-')return false;
    for(std::size_t i=0;i<v.size();++i)if(i!=4&&i!=7&&(v[i]<'0'||v[i]>'9'))return false;
    const int y=std::stoi(v.substr(0,4)),m=std::stoi(v.substr(5,2)),d=std::stoi(v.substr(8,2));
    if(y<1 || m<1 || m>12 || d<1)return false;
    const std::array<int,12> days={31,28,31,30,31,30,31,31,30,31,30,31};
    int max=days[static_cast<std::size_t>(m-1)];if(m==2&&y%4==0&&(y%100!=0||y%400==0))++max;
    return d<=max;
}
bool validDateTime(const std::string& v){
    if(v.size()!=19 || !validDate(v.substr(0,10)) || v[10]!=' ' || v[13]!=':' || v[16]!=':')return false;
    for(std::size_t i=11;i<v.size();++i)if(i!=13&&i!=16&&(v[i]<'0'||v[i]>'9'))return false;
    return std::stoi(v.substr(11,2))<24 && std::stoi(v.substr(14,2))<60 && std::stoi(v.substr(17,2))<60;
}
bool validEmail(const std::string& value){return value.size()<=254 && std::regex_match(value,std::regex("[^@\\s]+@[^@\\s]+\\.[^@\\s]+"));}
bool validSeat(const std::string& value,int capacity){
    if(value.empty() || value.front()=='0' || capacity<1)return false;
    std::int64_t n=0;
    for(char c:value){if(c<'0'||c>'9')return false;n=n*10+(c-'0');if(n>capacity)return false;}
    return n>0;
}
void User::updateDetails(const std::string& name,const std::string& email){
    if(trim(name).empty())throw AppError("Enter a customer name.");
    if(!validEmail(trim(email)))throw AppError("Enter a valid email address.");
    data_.name=trim(name);data_.email=trim(email);
}
void Flight::changeSchedule(const std::string& departure,const std::string& arrival){
    if(!validDateTime(departure)||!validDateTime(arrival)||arrival<=departure)throw AppError("Arrival must be later than departure; use valid UTC timestamps.");
    data_.departureDateTime=departure;data_.arrivalDateTime=arrival;
}
bool Flight::isSeatAvailable(const std::string& seat,const std::vector<std::string>& occupied) const{
    return data_.status==FlightStatus::Scheduled && validSeat(seat,data_.capacity) && std::find(occupied.begin(),occupied.end(),seat)==occupied.end();
}
void Reservation::confirm(){if(data_.status!=ReservationStatus::Pending)throw AppError("Only a pending reservation can be confirmed.");data_.status=ReservationStatus::Confirmed;}
void Reservation::cancel(){data_.status=ReservationStatus::Cancelled;}
void Reservation::changeFlightAndSeat(const Flight& flight,const std::string& seat,Money total){
    if(data_.status==ReservationStatus::Cancelled)throw AppError("Cancelled bookings cannot be changed.");
    const auto& f=flight.data();
    if(f.status!=FlightStatus::Scheduled || !validSeat(seat,f.capacity))throw AppError("Choose a scheduled flight and a valid numbered seat.");
    if(data_.status==ReservationStatus::Confirmed && (total!=data_.totalAmount || (f.flightId!=data_.flightId&&f.price!=total)))throw AppError("Confirmed flight changes require the same paid fare.");
    if(data_.status==ReservationStatus::Pending && (f.flightId!=data_.flightId||total!=data_.totalAmount)&&total!=f.price)throw AppError("A pending booking must use the target flight's current fare.");
    data_.flightId=f.flightId;data_.seatNumber=seat;data_.totalAmount=total;
}
void Payment::beginRetry(Money amount,const std::string& method){
    if(data_.status!=PaymentStatus::Failed)throw AppError("Only a failed payment can be retried.");
    if(trim(method).empty())throw AppError("Select a payment method.");
    data_.status=PaymentStatus::Pending;data_.amount=amount;data_.paymentMethod=trim(method);data_.paymentDate.reset();data_.transactionReference.reset();
}
void Payment::markSuccessful(const std::string& reference,const std::string& at){
    if(data_.status!=PaymentStatus::Pending || trim(reference).empty() || !validDateTime(at))throw AppError("Invalid successful payment transition.");
    data_.status=PaymentStatus::Successful;data_.paymentDate=at;data_.transactionReference=reference;
}
void Payment::markFailed(const std::string& at){
    if(data_.status!=PaymentStatus::Pending || !validDateTime(at))throw AppError("Invalid failed payment transition.");
    data_.status=PaymentStatus::Failed;data_.paymentDate=at;data_.transactionReference.reset();
}
} // namespace frs
