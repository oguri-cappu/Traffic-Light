#include "sensing/Sensor.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

Sensor::Sensor(std::string id)
    :   laneID(id),
        isFunctional(true),
        pedestrianWaiting(false),
        pedestrianCrossingActive(false) {}

void Sensor::addVehicleToLane(std::unique_ptr<Vehicle> v)
{
    if (!isFunctional)
    {
        throw SensorFailureException("Invalid Vehicle");

    }

    incomingQueue.push_back(std::move(v));

    notifyObservers();
}

void Sensor::processNextVehicle()
{
    if (!isFunctional)
    {
        throw SensorFailureException("Sensor is not functional ");

    }

    if (incomingQueue.empty())
    {
        return;
    }

    incomingQueue.erase(incomingQueue.begin());

    notifyObservers();

}

const std::vector<std::unique_ptr<Vehicle>>&  Sensor::getIncomingVehicles() const
{
    return incomingQueue;
}


int Sensor::getCarCount() const
{
    return static_cast<int>(incomingQueue.size());
}

bool Sensor::isEmergencyPresent() const
{
    for ( const auto& vehicle : incomingQueue)
    {
        if (vehicle -> isEmergency())
        {
            return true;
        }
    }
    return false;
}

void Sensor::detectPedestrianWaiting()
{
    if (!isFunctional)
    {
        throw SensorFailureException("Sensor is not functional");
    }

    pedestrianWaiting = true;

    notifyObservers();
}

void Sensor::startPedestrianCrossing()
{
    if (!isFunctional)
    {
        throw SensorFailureException("Sensor is not functional");
    }

    pedestrianCrossingActive = true;
    pedestrianWaiting = false;

    notifyObservers();

}

void Sensor::completePedestrianCrossing()
{
    pedestrianCrossingActive = false;

    notifyObservers();
}

bool Sensor::hasPedestrianWaiting() const
{
    return pedestrianWaiting;
}

bool Sensor::isPedestrianCrossing() const
{
    return pedestrianCrossingActive;
}

std::string Sensor::getLaneID() const
{
    return laneID;
}

void Sensor::setFunctional(bool status)
{
    isFunctional = status;

    notifyObservers();
}

bool Sensor::isHealthy() const
{
    return isFunctional;
}

void Sensor::registerObserver(IObserver* observer)
{
    if(observer == nullptr)
    {
        return;
    }

    auto it = std::find(observers.begin(), observers.end(), observer) ;

    if ( it == observers.end())
    {
        observers.push_back(observer);
    }
}

void Sensor::removeObserver(IObserver* observer)
{
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void Sensor::notifyObservers()
{
    for (IObserver* observer : observers)
    {
        if ( observer != nullptr)
        {
            observer -> update(laneID);
        }
    }
}