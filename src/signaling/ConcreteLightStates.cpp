#include "signaling/ConcreteLightStates.hpp"
#include "signaling/TrafficLight.hpp"
#include <memory>

//1. RedState
void RedState::handleTick(TrafficLight& context) {
	if (context.getTimeElapsed() >= context.getDurationForState(LightStateEnum::RED))
		context.changeState(std::make_unique<GreenState>());
}

LightStateEnum RedState::getStateEnum() const {
	return LightStateEnum::RED;
}

//2.GreenState
void GreenState::handleTick(TrafficLight& context) {
	if (context.getTimeElapsed() >= context.getDurationForState(LightStateEnum::GREEN))
		context.changeState(std::make_unique<YellowState>());
}

LightStateEnum GreenState::getStateEnum() const {
	return LightStateEnum::GREEN;
}


//3. YellowState
void YellowState::handleTick(TrafficLight& context) {
	if (context.getTimeElapsed() >= context.getDurationForState(LightStateEnum::YELLOW))
		context.changeState(std::make_unique<RedState>());
}

LightStateEnum YellowState::getStateEnum() const {
	return LightStateEnum::YELLOW;
}

//4. AllRedState
void AllRedState::handleTick(TrafficLight& context) {
	if (context.getTimeElapsed() >= context.getDurationForState(LightStateEnum::ALL_RED))
		context.changeState(std::make_unique<GreenState>());
}

LightStateEnum AllRedState::getStateEnum() const{
	return LightStateEnum::ALL_RED;
}

//5.PedestrianWalkState
void PedestrianWalkState::handleTick(TrafficLight& context) {
	if (context.getTimeElapsed() >= context.getDurationForState(LightStateEnum::PEDESTRIAN_WALK))
		context.changeState(std::make_unique<PedestrianClearanceState>());
}

LightStateEnum PedestrianWalkState::getStateEnum() const {
	return LightStateEnum::PEDESTRIAN_WALK;
}

//6. PedestrianClearanceState
void PedestrianClearanceState::handleTick(TrafficLight& context) {
	if (context.getTimeElapsed() >= context.getDurationForState(LightStateEnum::PEDESTRIAN_CLEARANCE))
		context.changeState(std::make_unique<RedState>());
}

LightStateEnum PedestrianClearanceState::getStateEnum() const {
	return LightStateEnum::PEDESTRIAN_CLEARANCE;
}

//7.FlashingRedState
void FlashingRedState::handleTick(TrafficLight& /*context*/) {
}

LightStateEnum FlashingRedState::getStateEnum() const{
	return LightStateEnum::FLASHING_RED;
}

//8.FlashingYellowState
void FlashingYellowState::handleTick(TrafficLight& /*context*/) {
}

LightStateEnum FlashingYellowState::getStateEnum() const {
	return LightStateEnum::FLASHING_YELLOW;
}














