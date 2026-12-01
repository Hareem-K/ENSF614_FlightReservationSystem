#include "Route.h"

#include <stdexcept>

Route::Route(int routeId, double distanceKm, int estimatedDurationMinutes, const std::string& origin, const std::string& destination)
    : routeId(routeId), distanceKm(distanceKm), estimatedDurationMinutes(estimatedDurationMinutes), origin(origin), destination(destination) {
    if (origin == destination) {
        throw std::invalid_argument("Route origin and destination must be different.");
    }
}

int Route::getRouteId() const {
    return routeId;
}

double Route::getDistanceKm() const {
    return distanceKm;
}

int Route::getEstimatedDurationMinutes() const {
    return estimatedDurationMinutes;
}

const std::string& Route::getOrigin() const {
    return origin;
}

const std::string& Route::getDestination() const {
    return destination;
}
