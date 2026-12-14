#pragma once

#include "vehicle/Vehicle.h"

class SedanVehicle : public Vehicle{
    public:
        SedanVehicle(VehicleTelemetry tel);

        bool isEmergency() const override;
        bool isPublicTransit() const override;
        void printStatus() const override;
};