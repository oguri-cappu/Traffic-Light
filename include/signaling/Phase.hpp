#pragma once

#include<string>
#include<vector>
#include "signaling/TrafficLight.hpp"

class Phase {
private:
	std::vector<TrafficLight*> assignedLights;
	std::string phaseName;
	bool isActive;

public:
	explicit Phase(std::string name);

	void addLight(TrafficLight* light);
	void grantRightOfWay(); // Cap quyen su dung duong di
	void revokeRightOfWay();
	void grantPedestrianWalk();
	void enterNightMode();
	void enterFailSafeMode();
	void updatePhase();

	void enterAllRedClearance();
	LightStateEnum getRepColor() const;
};
