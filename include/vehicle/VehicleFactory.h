#pragma once

#include "Vehicle.h"
#include <memory>

class VehicleFactory {
    public:
        static std::unique_ptr<Vehicle> createVehicle(
                VehicleType type, VehicleTelemetry tel
        );
};