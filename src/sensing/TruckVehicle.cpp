#include "vehicle/TruckVehicle.h"
#include <iostream>

TruckVehicle::TruckVehicle(VehicleTelemetry tel)
    : Vehicle(VehicleType::Truck, tel) {}

bool TruckVehicle::isEmergency() const {
    return false;
}

bool TruckVehicle::isPublicTransit() const {
    return false;
}

void TruckVehicle::printStatus() const {
    std::cout << "Vehicle: Truck\n";
    std::cout << "Speed: " << telemetry.speedMps << " m/s\n";
    std::cout << "Distance: " << telemetry.distanceMeter << " m\n";
    std::cout << "Weight: " << telemetry.weightTon << " tons\n";
}