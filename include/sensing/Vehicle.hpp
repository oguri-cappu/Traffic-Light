#pragma once
#include "Common.hpp"
#include <memory>

class Vehicle {
protected:
    VehicleType type;
    VehicleTelemetry telemetry;

public:
    Vehicle(VehicleType t, VehicleTelemetry tel);
    virtual ~Vehicle() = default;

    void updateTelemetry(const VehicleTelemetry& newTelemetry);
    VehicleTelemetry getTelemetry();
    VehicleType getType();
    virtual bool isEmergency() = 0;
    virtual bool isPublicTransit() = 0;
    virtual void printStatus() = 0;
};

class SedanVehicle : public Vehicle {
public:
    explicit SedanVehicle(VehicleTelemetry tel);
    bool isEmergency() override;
    bool isPublicTransit() override;
    void printStatus() override;
};

class BusVehicle : public Vehicle {
public:
    explicit BusVehicle(VehicleTelemetry tel);
    bool isEmergency() override;
    bool isPublicTransit() override;
    void printStatus() override;
};

class MotorcycleVehicle : public Vehicle {
public:
    explicit MotorcycleVehicle(VehicleTelemetry tel);
    bool isEmergency() override;
    bool isPublicTransit() override;
    void printStatus() override;
};

class TruckVehicle : public Vehicle {
public:
    explicit TruckVehicle(VehicleTelemetry tel);
    bool isEmergency() override;
    bool isPublicTransit() override;
    void printStatus() override;
};

class EmergencyVehicle : public Vehicle {
public:
    explicit EmergencyVehicle(VehicleTelemetry tel);
    bool isEmergency() override;
    bool isPublicTransit() override;
    void printStatus() override;
};

class VehicleFactory {
public:
    static std::unique_ptr<Vehicle> createVehicle(VehicleType type, VehicleTelemetry tel);
};
