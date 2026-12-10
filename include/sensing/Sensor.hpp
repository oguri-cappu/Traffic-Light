#pragma once

#include "Common.hpp"
#include "vehicle/Vehicle.h"

#include <string>
#include <vector>
#include <memory>

class Sensor : public ISubject {
    private:
        std::string laneID;

        std::vector<std::unique_ptr<Vehicle>> incomingQueue ;

        std::vector<IObserver*> observers;

        bool isFunctional ;

        bool pedestrianWaiting ;

        bool pedestrianCrossingActive;

    public:
        Sensor(std::string id);

        void addVehicleToLane(std::unique_ptr<Vehicle> Vehicle) ;

        void processNextVehicle();

        const std::vector<std::unique_ptr<Vehicle>>& getIncomingVehicles() const ;

        int getCarCount() const;

        bool isEmergencyPresent() const;

        void detectPedestrianWaiting() ;

        void startPedestrianCrossing() ;

        void completePedestrianCrossing() ;

        bool hasPedestrianWaiting() const ;

        bool isPedestrianCrossing() const ;

        std::string getLaneID() const ;

        void setFunctional(bool status) ;

        bool isHealthy() const;

        void registerObserver(IObserver* observer) override ;

        void removeObserver(IObserver* observer) override ;

        void notifyObservers() override ;

};
