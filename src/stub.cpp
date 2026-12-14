#include <iostream>
#include <algorithm>
#include "signaling/Phase.hpp"
#include "sensing/Sensor.hpp"
#include "sensing/Vehicle.hpp"

// ============================================================================
// Mock Vehicle Hierarchy & Factory (Member 2)
// ============================================================================
Vehicle::Vehicle(VehicleType t, VehicleTelemetry tel)
    : type(t), telemetry(tel) {
}

void Vehicle::updateTelemetry(const VehicleTelemetry& newTelemetry) {
    telemetry = newTelemetry;
}

VehicleTelemetry Vehicle::getTelemetry() { return telemetry; }
VehicleType Vehicle::getType() { return type; }

SedanVehicle::SedanVehicle(VehicleTelemetry tel) : Vehicle(VehicleType::Sedan, tel) {}
bool SedanVehicle::isEmergency() { return false; }
bool SedanVehicle::isPublicTransit() { return false; }
void SedanVehicle::printStatus() { std::cout << "  [Vehicle] Sedan\n"; }

BusVehicle::BusVehicle(VehicleTelemetry tel) : Vehicle(VehicleType::PublicTransitBus, tel) {}
bool BusVehicle::isEmergency() { return false; }
bool BusVehicle::isPublicTransit() { return true; }
void BusVehicle::printStatus() { std::cout << "  [Vehicle] Bus\n"; }

MotorcycleVehicle::MotorcycleVehicle(VehicleTelemetry tel) : Vehicle(VehicleType::Motorcycle, tel) {}
bool MotorcycleVehicle::isEmergency() { return false; }
bool MotorcycleVehicle::isPublicTransit() { return false; }
void MotorcycleVehicle::printStatus() { std::cout << "  [Vehicle] Motorcycle\n"; }

TruckVehicle::TruckVehicle(VehicleTelemetry tel) : Vehicle(VehicleType::Truck, tel) {}
bool TruckVehicle::isEmergency() { return false; }
bool TruckVehicle::isPublicTransit() { return false; }
void TruckVehicle::printStatus() { std::cout << "  [Vehicle] Truck\n"; }

EmergencyVehicle::EmergencyVehicle(VehicleTelemetry tel) : Vehicle(VehicleType::EmergencyVehicle, tel) {}
bool EmergencyVehicle::isEmergency() { return true; }
bool EmergencyVehicle::isPublicTransit() { return false; }
void EmergencyVehicle::printStatus() { std::cout << "  [Vehicle] Emergency Vehicle\n"; }

std::unique_ptr<Vehicle> VehicleFactory::createVehicle(VehicleType type, VehicleTelemetry tel) {
    switch (type) {
    case VehicleType::PublicTransitBus:
        return std::make_unique<BusVehicle>(tel);
    case VehicleType::Motorcycle:
        return std::make_unique<MotorcycleVehicle>(tel);
    case VehicleType::Truck:
        return std::make_unique<TruckVehicle>(tel);
    case VehicleType::EmergencyVehicle:
        return std::make_unique<EmergencyVehicle>(tel);
    case VehicleType::Sedan:
    default:
        return std::make_unique<SedanVehicle>(tel);
    }
}

// ============================================================================
// Mock Phase (Member 1)
// ============================================================================
Phase::Phase(bool mainStreet)
    : hasRightOfWay(false), isMainStreet(mainStreet) {
}

void Phase::addLight(TrafficLight* light) {
    if (light != nullptr) {
        assignedLights.push_back(light);
    }
}

void Phase::grantRightOfWay() {
    hasRightOfWay = true;
    std::cout << "  [Phase | MainStreet=" << (isMainStreet ? "true" : "false")
        << "] -> GREEN (Right-of-Way Granted)\n";
}

void Phase::revokeRightOfWay() {
    if (hasRightOfWay) {
        hasRightOfWay = false;
        std::cout << "  [Phase | MainStreet=" << (isMainStreet ? "true" : "false")
            << "] -> YELLOW/RED (Right-of-Way Revoked)\n";
    }
}

void Phase::grantPedestrianWalk() {
    std::cout << "  [Phase | MainStreet=" << (isMainStreet ? "true" : "false")
        << "] -> PEDESTRIAN_WALK\n";
}

void Phase::enterNightMode() {
    std::cout << "  [Phase | MainStreet=" << (isMainStreet ? "true" : "false")
        << "] -> FLASHING YELLOW (Night Mode)\n";
}

void Phase::enterFailSafeMode() {
    std::cout << "  [Phase | MainStreet=" << (isMainStreet ? "true" : "false")
        << "] -> FLASHING RED (Fail-Safe Mode)\n";
}

void Phase::updatePhase() {
    // Simulates 1-second hardware tick
}

// ============================================================================
// Mock Sensor (Member 2)
// ============================================================================
Sensor::Sensor(std::string id)
    : laneID(id), isFunctional(true), pedestrianWaiting(false), pedestrianCrossingActive(false) {
}

void Sensor::addVehicleToLane(std::unique_ptr<Vehicle> v) {
    if (v != nullptr) {
        incomingQueue.push_back(std::move(v));
    }
}

void Sensor::processNextVehicle() {
    if (!incomingQueue.empty()) {
        incomingQueue.erase(incomingQueue.begin());
    }
}

const std::vector<std::unique_ptr<Vehicle>>& Sensor::getIncomingVehicles() {
    return incomingQueue;
}

int Sensor::getCarCount() {
    return static_cast<int>(incomingQueue.size());
}

bool Sensor::isEmergencyPresent() {
    for (const auto& v : incomingQueue) {
        if (v != nullptr && v->isEmergency()) {
            return true;
        }
    }
    return false;
}

void Sensor::detectPedestrianWaiting() { pedestrianWaiting = true; }
void Sensor::startPedestrianCrossing() { pedestrianWaiting = false; pedestrianCrossingActive = true; }
void Sensor::completePedestrianCrossing() { pedestrianCrossingActive = false; }
bool Sensor::hasPedestrianWaiting() { return pedestrianWaiting; }
bool Sensor::isPedestrianCrossing() { return pedestrianCrossingActive; }

std::string Sensor::getLaneID() { return laneID; }
void Sensor::setFunctional(bool status) { isFunctional = status; }
bool Sensor::isHealthy() { return isFunctional; }

void Sensor::registerObserver(IObserver* observer) {
    if (observer != nullptr) {
        observers.push_back(observer);
    }
}

void Sensor::removeObserver(IObserver* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void Sensor::notifyObservers() {
    for (IObserver* obs : observers) {
        if (obs != nullptr) {
            obs->update(laneID);
        }
    }
}
