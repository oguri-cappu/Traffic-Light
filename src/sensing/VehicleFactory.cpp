#include "vehicle/VehicleFactory.h"

#include "vehicle/BusVehicle.h"
#include "vehicle/SedanVehicle.h"
#include "vehicle/EmergencyVehicle.h"
#include "vehicle/TruckVehicle.h"
#include "vehicle/MotorcycleVehicle.h"

#include <memory>
#include <stdexcept>

std::unique_ptr<Vehicle> VehicleFactory::createVehicle(
    VehicleType type, VehicleTelemetry tel
)   {
    switch (type) {
        case VehicleType::Sedan:
            return std::make_unique<SedanVehicle>(tel);

        case VehicleType::PublicTransitBus:
            return std::make_unique<BusVehicle>(tel);

        case VehicleType::EmergencyVehicle:
            return std::make_unique<EmergencyVehicle>(tel);

        case VehicleType::Truck:
            return std::make_unique<TruckVehicle>(tel);

        case VehicleType::Motorcycle:
            return std::make_unique<MotorcycleVehicle>(tel);

        default:
            throw std::invalid_argument("Invalid VehicleType");
    }
}