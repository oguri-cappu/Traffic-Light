#pragma once
#include "vehicle/Vehicle.h"

class EmergencyVehicle : public Vehicle {
    public:
        EmergencyVehicle(VehicleTelemetry tel) ;

        bool isEmergency() const override;
        bool isPublicTransit() const override;
        void printStatus() const override;
};