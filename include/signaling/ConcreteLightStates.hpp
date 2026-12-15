#pragma once

#include "LightState.hpp"

// 1. Main traffic light phase
class RedState : public LightState {
public:
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

class YellowState : public LightState {
public:
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

class GreenState : public LightState {
public:
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

// 2.Safety phase and Pedestrians
class AllRedState : public LightState {
public:
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

class PedestrianWalkState : public LightState {
public:
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

class PedestrianClearanceState : public LightState {
public:
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

// 3.Warning and malfunction flashing states
class FlashingRedState : public LightState {
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};

class FlashingYellowState : public LightState {
	void handleTick(TrafficLight& context) override;
	LightStateEnum getStateEnum() const override;
};




