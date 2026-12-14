#include "vehicle/BusVehicle.h"
#include <iostream>

BusVehicle::BusVehicle(VehicleTelemetry tel)
    : Vehicle(VehicleType::PublicTransitBus, tel) {}

bool BusVehicle::isEmergency() const{
    return false;
}

bool BusVehicle::isPublicTransit() const {
    return true;
}

void BusVehicle::printStatus() const{
    std::cout << "Vehicle: Bus\n";
    std::cout << "Speed: " << telemetry.speedMps << " m/s\n";
    std::cout << "Distance: " << telemetry.distanceMeter << " m\n";
    std::cout << "Weight: " << telemetry.weightTon << " tons\n";

}
