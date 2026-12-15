#include "vehicle/SedanVehicle.h"
#include <iostream>

SedanVehicle::SedanVehicle(VehicleTelemetry tel)
    : Vehicle(VehicleType::Sedan, tel) {}

bool SedanVehicle::isEmergency() const {
    return false;
}

bool SedanVehicle::isPublicTransit() const {
    return false;
}

void SedanVehicle::printStatus() const {
    std::cout << "Vehicle: Sedan\n";
    std::cout << "Speed: " << telemetry.speedMps << " m/s\n";
    std::cout << "Distance: " << telemetry.distanceMeter << " m\n";
    std::cout << "Weight: " << telemetry.weightTon << " tons\n";
}
