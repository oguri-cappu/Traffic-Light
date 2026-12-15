#pragma once
#include "vehicle/Vehicle.h"

class TruckVehicle : public Vehicle {
    public:
        TruckVehicle(VehicleTelemetry tel);

        bool isEmergency() const override;
        bool isPublicTransit() const override;
        void printStatus() const override;
};