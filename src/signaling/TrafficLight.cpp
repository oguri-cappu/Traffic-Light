#include "signaling/TrafficLight.hpp"
#include <stdexcept>
#include <utility>
// #include "signaling/ConcreteLightStates.hpp"

TrafficLight::TrafficLight(int r, int y, int g)
	: timeElapsedInState{ 0 },
	redDuration(r),
	yellowDuration(y),
	greenDuration(g),
	isMalfunctioning(false) {
	if (r <= 0 || y <= 0 || g <= 0) {
		throw std::invalid_argument("Light duration (red, yellow, green) must be greater than 0");
	}
	// currentState = std::make_unique<RedState>(); //Con tro kieu cha LightState tro den 1 doi tuong con: da hinh
}

void TrafficLight::changeState(std::unique_ptr<LightState> newState) {
	if (!newState) {
		throw std::invalid_argument("New state cannot be nullptr");
	}
	currentState = std::move(newState);
	resetStateTimer();
}

void TrafficLight::tick() {
	if (!currentState) {
		return;
	}
	++timeElapsedInState;
	currentState->handleTick(*this);
}

LightStateEnum TrafficLight::getCurrentColor() const {
	if (!currentState) {
		return LightStateEnum::RED;
	}
	return currentState->getStateEnum();
}

int TrafficLight::getTimeElapsed() const {
	return timeElapsedInState;
}

void TrafficLight::resetStateTimer() {
	timeElapsedInState = 0;
}

int TrafficLight::getDurationForState(LightStateEnum state) const {
	switch (state) {
	case LightStateEnum::RED:
		return redDuration;
	case LightStateEnum::YELLOW:
		return yellowDuration;
	case LightStateEnum::GREEN:
		return greenDuration;
	case LightStateEnum::ALL_RED:
		return 2;
	case LightStateEnum::PEDESTRIAN_WALK:
		return 10;
	case LightStateEnum::PEDESTRIAN_CLEARANCE:
		return 5;
	case LightStateEnum::FLASHING_YELLOW:
	case LightStateEnum::FLASHING_RED:
	default:
		return 0;
	}
}

void TrafficLight::triggerMalfunction() {
	isMalfunctioning = true;
	// changeState(std::make_unique<FlashingRedState>());
}

void TrafficLight::repairMalfunction() {
	isMalfunctioning = false;
	// changeState(std::make_unique<RedState>());
}










