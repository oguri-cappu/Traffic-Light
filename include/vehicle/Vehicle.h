#ifndef VEHICLE_H
#define VEHICLE_H

#include <iostream>
#include "Common.hpp"


class Vehicle
{
    protected:
        VehicleType type;
        VehicleTelemetry telemetry;

    public:
        Vehicle(VehicleType t, VehicleTelemetry tel);

    virtual ~Vehicle() = default;

    void updateTelemetry(
        const VehicleTelemetry& newTelemetry
    );

    VehicleTelemetry getTelemetry() const;

    VehicleType getType() const;

    virtual bool isEmergency() const = 0;

    virtual bool isPublicTransit() const = 0;

    virtual void printStatus() const = 0;

};

#endif
