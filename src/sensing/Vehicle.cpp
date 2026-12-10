#include "vehicle/Vehicle.h"

Vehicle::Vehicle(VehicleType t, VehicleTelemetry tel)
{
    type = t;
    telemetry = tel;
}


void Vehicle::updateTelemetry(
    const VehicleTelemetry& newTelemetry
)   {
    telemetry = newTelemetry;
}

VehicleTelemetry Vehicle::getTelemetry() const {
    return telemetry;
}

VehicleType Vehicle::getType() const {
    return type;
}