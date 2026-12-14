#pragma once
#include "Common.hpp"
#include "sensing/Vehicle.hpp"
#include <string>
#include <vector>
#include <memory>

class Sensor : public ISubject {
private:
    std::string laneID;
    std::vector<std::unique_ptr<Vehicle>> incomingQueue;
    std::vector<IObserver*> observers;
    bool isFunctional;
    bool pedestrianWaiting;
    bool pedestrianCrossingActive;

public:
    explicit Sensor(std::string id);

    void addVehicleToLane(std::unique_ptr<Vehicle> v);
    void processNextVehicle();
    const std::vector<std::unique_ptr<Vehicle>>& getIncomingVehicles();
    int getCarCount();
    bool isEmergencyPresent();

    void detectPedestrianWaiting();
    void startPedestrianCrossing();
    void completePedestrianCrossing();
    bool hasPedestrianWaiting();
    bool isPedestrianCrossing();

    std::string getLaneID();
    void setFunctional(bool status);
    bool isHealthy();

    void registerObserver(IObserver* observer) override;
    void removeObserver(IObserver* observer) override;
    void notifyObservers() override;
};
