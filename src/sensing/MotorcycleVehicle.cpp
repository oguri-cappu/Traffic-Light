#include "vehicle/MotorcycleVehicle.h"
#include <iostream>

MotorcycleVehicle::MotorcycleVehicle(VehicleTelemetry tel)
    : Vehicle(VehicleType::Motorcycle, tel) {}

bool MotorcycleVehicle::isEmergency() const {
    return false;
}

bool MotorcycleVehicle::isPublicTransit() const {
    return false;
}

void MotorcycleVehicle::printStatus() const {
    std::cout << "Vehicle: Motorcycle\n";
    std::cout << "Speed: " << telemetry.speedMps << " m/s\n";
    std::cout << "Distance: " << telemetry.distanceMeter << " m\n";
    std::cout << "Weight: " << telemetry.weightTon << " tons\n";
}