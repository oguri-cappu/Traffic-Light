#pragma once
#include <vector>

class TrafficLight; // Forward declaration matching UML

class Phase {
private:
    std::vector<TrafficLight*> assignedLights;
    bool hasRightOfWay;
    bool isMainStreet;

public:
    explicit Phase(bool mainStreet);
    void addLight(TrafficLight* light);
    void grantRightOfWay();
    void revokeRightOfWay();
    void grantPedestrianWalk();
    void enterNightMode();
    void enterFailSafeMode();
    void updatePhase();
};
