#include "orchestration/Intersection.hpp"
#include <utility>

Intersection::Intersection(std::string id) :intersectionID(id) {}

void Intersection::addPhase(std::unique_ptr<Phase> phase) {
	if (phase != nullptr) {
		phases.push_back(std::move(phase));
	}
}

void Intersection::addSensor(std::unique_ptr<Sensor> sensor) {
	if (sensor != nullptr) {
		sensors.push_back(std::move(sensor));
	}
}

const std::vector<std::unique_ptr<Phase>>& Intersection::getPhases() {
	return phases;
}

const std::vector<std::unique_ptr<Sensor>>& Intersection::getSensor() {
	return sensors;
}

void Intersection::tickAllPhases() {
	for (const auto& p : phases) {
		if (p != nullptr) {
			p->updatePhase();
		}
	}
}