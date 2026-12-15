#include "signaling/Phase.hpp"
#include "signaling/ConcreteLightStates.hpp"
#include "Common.hpp"
#include <memory>
#include <utility>

Phase::Phase(std::string name)
	:phaseName(std::move(name)), isActive(false) {
	if (phaseName.empty()) {
		throw InvalidPhaseException("Phase name cannot be empty");
	}
}

void Phase::addLight(TrafficLight* light) {
	if (!light) {
		throw InvalidPhaseException("Cannot add a null TrafficLight to Phase");
	}
	assignedLights.push_back(light);
}

void Phase::grantRightOfWay() {
	if (assignedLights.empty()) {
		//return;
		throw InvalidPhaseException("Cannot grant right of way to an empty phase");
	}

	isActive = true;
	for (TrafficLight* light : assignedLights) {
		if (light->getCurrentColor() != LightStateEnum::FLASHING_RED ) {
			light->changeState(std::make_unique<GreenState>());
		}
	}
}

void Phase :: revokeRightOfWay() {
	isActive = false;
	for (TrafficLight* light : assignedLights) {
		if (light->getCurrentColor() != LightStateEnum::FLASHING_RED) {
			if (light->getCurrentColor() == LightStateEnum::GREEN) {
				light->changeState(std::make_unique<YellowState>());
			}
			else {
				light->changeState(std::make_unique<RedState>());
			}
		}
	}
}

void Phase::grantPedestrianWalk() { 
	if (assignedLights.empty()) {
		throw InvalidPhaseException("Cannot grant pedestrian walk to an empty phase :");
	}

	isActive = true;
	for (TrafficLight* light : assignedLights) {
		if (light->getCurrentColor() != LightStateEnum::FLASHING_RED) {
			light->changeState(std::make_unique<PedestrianWalkState>());
		}
	}
}

void Phase :: enterNightMode() {
	isActive = false;
	for (TrafficLight* light : assignedLights) {
		if (light->getCurrentColor() != LightStateEnum::FLASHING_RED) {
			light->changeState(std::make_unique<FlashingYellowState>());
		}
	}
}

void Phase::enterFailSafeMode() {
	isActive = false;
	for (TrafficLight* light : assignedLights) {
		light->triggerMalfunction();
	}
}

void Phase::updatePhase() {
	for (TrafficLight* light : assignedLights) {
		light->tick();
	}
}

void Phase::enterAllRedClearance() {
	isActive = false;
	for (TrafficLight* light : assignedLights) {
		if (light->getCurrentColor() != LightStateEnum::FLASHING_RED) {
			light->changeState(std::make_unique<AllRedState>());
		}
	}
}

LightStateEnum Phase::getRepColor() const {
	if (assignedLights.empty()) return LightStateEnum::RED;
	return assignedLights.front()->getCurrentColor();
}