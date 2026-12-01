#ifndef ROUTE_H
#define ROUTE_H

#include <string>

class Route {
    private:
        int routeId;
        double distanceKm;
        int estimatedDurationMinutes;
        std::string origin;
        std::string destination;

    public:
        Route(int routeId, double distanceKm, int estimatedDurationMinutes, const std::string& origin, const std::string& destination);
        int getRouteId() const;
        double getDistanceKm() const;
        int getEstimatedDurationMinutes() const;
        const std::string& getOrigin() const;
        const std::string& getDestination() const;
};

#endif
