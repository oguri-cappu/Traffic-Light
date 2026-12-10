#include "vehicle/EmergencyVehicle.h"
#include <iostream>

EmergencyVehicle::EmergencyVehicle(VehicleTelemetry tel)
    : Vehicle(VehicleType::EmergencyVehicle, tel) {}

bool EmergencyVehicle::isEmergency() const {
    return true;
}

bool EmergencyVehicle::isPublicTransit() const {
    return false;
}

void EmergencyVehicle::printStatus() const {
    std::cout << "Vehicle: Emergency Vehicle \n";
    std::cout << "Speed: " << telemetry.speedMps << " m/s\n";
    std::cout << "Distance: " << telemetry.distanceMeter << " m\n";
    std::cout << "Weight: " << telemetry.weightTon << " tons\n";
}