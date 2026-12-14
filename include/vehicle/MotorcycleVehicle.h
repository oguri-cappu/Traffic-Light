#pragma once
#include "vehicle/Vehicle.h"

class MotorcycleVehicle : public Vehicle {
    public :
        MotorcycleVehicle(VehicleTelemetry tel);

        bool isEmergency() const override;
        bool isPublicTransit() const override;
        void printStatus() const override;
};