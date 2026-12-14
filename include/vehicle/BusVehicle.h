#pragma once

#include "vehicle/Vehicle.h"

class BusVehicle : public Vehicle
{
    public:
        BusVehicle(VehicleTelemetry tel);

        bool isEmergency() const override;
        bool isPublicTransit() const override;
        void printStatus() const override;
};