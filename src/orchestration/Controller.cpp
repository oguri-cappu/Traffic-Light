#include "orchestration/Controller.hpp"
#include <utility>
#include <iostream>
//have the controller own an intersection, initialize helper unique_ptr and set all boolean to false
//or just simply setting up the controller
Controller::Controller(std::unique_ptr<Intersection> intersection):
	targetIntersection(std::move(intersection)),
	activeStrategy(std::make_unique<FixedTimingStrategy>(30)),
	safetyStrategy(std::make_unique<DilemmaZoneProtectionStrategy>(3, 10.0)),
	emergencyHandler(std::make_unique<EmergencyPriorityHandler>()),
	clock(std::make_unique<SimulationClock>()),
	diagnostics(std::make_unique<MetricsLogger>("logs/simulation.log")),
	pedestrianCrossRequested(0), pedestrianInCrosswalk(0), nightModeActive(0), failSafeActive(0), currentPhaseIndex(0), ticksInCurrPhase(0), pedestrianHoldLaneID("") {
	if (targetIntersection != nullptr) {
		for (const auto& s : targetIntersection->getSensor()) {
			if (s != nullptr) s->registerObserver(this);
		}
		const auto& phases = targetIntersection->getPhases();
		if (!phases.empty() && phases[0] != nullptr) {
			phases[0]->grantRightOfWay();
		}
	}
}

//manually set a strategy (refuses to if passed a nullptr) and log the change
void Controller::setTimingStrategy(std::unique_ptr<TimingStrategy> newStrategy) {
	if (newStrategy == nullptr) return;
	activeStrategy = std::move(newStrategy);

	if (diagnostics != nullptr && clock != nullptr)
		diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Strategy Updated", 0);
}

//manually set night mode for testing purpose
void Controller::setNightMode(bool enabled) {
	nightModeActive = enabled;
	
	if (clock != nullptr && diagnostics != nullptr) {
		std::string status = "In Night mode";
		if (clock != nullptr && diagnostics != nullptr && !nightModeActive) {
			status = "In Day mode";
		}
		diagnostics->logTelemetryFrame(clock->getCurrentTick(), status, 0);
	}
}

bool Controller::isLaneInPhase(const std::string& laneID, int phaseIndex) const {
	if (phaseIndex == 0) return laneID == "NORTH" || laneID == "SOUTH";
	if (phaseIndex == 1)return laneID == "WEST" || laneID == "EAST";
	return false;
}

void Controller::update(std::string eventSourceId) {
	if (targetIntersection == nullptr) return;

	try {
		Sensor* triggeringSensor = nullptr;
		for (const auto& sensor : targetIntersection->getSensor()) {
			if (sensor != nullptr && sensor->getLaneID() == eventSourceId) {
				triggeringSensor = sensor.get();
				break;
			}
		}
		if (triggeringSensor == nullptr) return;

		if (!triggeringSensor->isHealthy()) {
			throw SensorFailureException::SensorFailureException("Sensor Malfunctioning on: " + eventSourceId);
		}

		if (triggeringSensor->isEmergencyPresent()) {
			std::vector<Phase*> rawPhases;
			for (const auto& ph : targetIntersection->getPhases())
				rawPhases.push_back(ph.get());
			emergencyHandler->handleEmergencyPreemption(eventSourceId, rawPhases);
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Emergency on: " + eventSourceId, triggeringSensor->getCarCount());
		}

		if (triggeringSensor->hasPedestrianWaiting() || triggeringSensor->isPedestrianCrossing()) {
			pedestrianHoldLaneID = eventSourceId;
			pedestrianInCrosswalk = triggeringSensor->isPedestrianCrossing();
			pedestrianCrossRequested = true;
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Pedestrian waiting on: " + eventSourceId, triggeringSensor->getCarCount());

			const auto& phases = targetIntersection->getPhases();
			if (isLaneInPhase(eventSourceId, currentPhaseIndex) && currentPhaseIndex < static_cast<int>(phases.size()) && phases[currentPhaseIndex] != nullptr) {
				phases[currentPhaseIndex]->grantPedestrianWalk();
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Granted pedestrian walk on (phase, lane): " + std::to_string(currentPhaseIndex) + ", " + eventSourceId, 0);
			}
		}
		else if (eventSourceId == pedestrianHoldLaneID) {
			pedestrianInCrosswalk = false;
			bool wasActivePhase = isLaneInPhase(eventSourceId, currentPhaseIndex);
			pedestrianHoldLaneID.clear();
			//pedestrianCrossRequested = false;
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Pedestrian cleared on: " + eventSourceId, triggeringSensor->getCarCount());

			const auto& phases = targetIntersection->getPhases();
			if (wasActivePhase && currentPhaseIndex < static_cast<int>(phases.size()) && phases[currentPhaseIndex] != nullptr) {
				phases[currentPhaseIndex]->grantRightOfWay();
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Reverted pedestrian walk to GREEN on (phase, lane): " + std::to_string(currentPhaseIndex) + ", " + eventSourceId, 0);
			}
		}
	}
	catch (const SensorFailureException& se) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), se.what());
		}
		else {
			std::cerr << se.what() << "\n";
		}
	}
	catch (const InvalidPhaseException& pe) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), pe.what());
		}
		else {
			std::cerr << pe.what() << "\n";
		}
	}
	catch (const std::exception& e) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), e.what());
		}
		else {
			std::cerr << "Error occurred: " << e.what() << "\n";
		}
	}
	catch (...) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), "Unknown error occurred");
		}
		else {
			std::cerr << "Unknown error occurred\n";
		}
	}

}

void Controller::stepSimulationClock() {
	//check integrity of critical components
	if (clock == nullptr || targetIntersection == nullptr) {
		if (diagnostics != nullptr) {
			if (clock == nullptr)
				diagnostics->logFaultAlert(0, "Critical fault: clock is nullptr");
			if (targetIntersection == nullptr)
				diagnostics->logFaultAlert(0, "Critical fault: targetIntersection is nullptr");
		}
		if (targetIntersection == nullptr)
			std::cerr << "Critical fault: targetIntersection is nullptr\n";
		if (clock == nullptr)
			std::cerr << "Critical fault: clock is nullptr\n";
		return;
	}
	clock->advanceClock();

	//this try block is executed in descending order of priority
	try {
		//check integrity of sensors and phases through the medium failSafeActive
		if (failSafeActive) {
			for (const auto& ph : targetIntersection->getPhases()) {
				if (ph == nullptr) continue;
				ph->enterFailSafeMode();
			}
			if (diagnostics != nullptr) {
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "In Failsafe Mode", 0);
			}
			targetIntersection->tickAllPhases();
			return;
		}

		//deal with emergency
		bool inEmergency = false;
		std::string laneInImergency = "";
		for (const auto& s : targetIntersection->getSensor()) {
			if (s != nullptr && s->isEmergencyPresent()) {
				inEmergency = true;
				laneInImergency = s->getLaneID();
				break;
			}
		}
		std::vector<Phase*> rawPhases;
		for (const auto& ph : targetIntersection->getPhases()) {
			rawPhases.push_back(ph.get());
		}
		if (inEmergency) {
			emergencyHandler->handleEmergencyPreemption(laneInImergency, rawPhases);
			targetIntersection->tickAllPhases();
			if (diagnostics != nullptr) {
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), laneInImergency + " is in emergency", 0);
			}
			return;
		}
		else {
			emergencyHandler->handleEmergencyPreemption("CLEAR", rawPhases);
		}

		//set night mode
		if (nightModeActive || clock->isNightHours()) {
			for (const auto& ph : targetIntersection->getPhases()) {
				if (ph == nullptr) continue;
				ph->enterNightMode();
			}
			targetIntersection->tickAllPhases();
			if (diagnostics != nullptr) {
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "In Night mode", 0);
			}
			return;
		}

		//set normal strategy and pedestrian & dilemma zone check
		int totalCars = 0;
		for (const auto& s : targetIntersection->getSensor()) {
			if (s != nullptr) totalCars += s->getCarCount();
		}

		if (currentPhaseIndex >= targetIntersection->getPhases().size()) {
			currentPhaseIndex = 0;
		}

		int activeCarCount = 0;
		for (const auto& s : targetIntersection->getSensor()) {
			if (s == nullptr) continue;
			std::string laneID = s->getLaneID();

			if (currentPhaseIndex == 0 && (laneID == "NORTH" || laneID == "SOUTH")) {
				activeCarCount += s->getCarCount();
			}
			else if (currentPhaseIndex == 1 && (laneID == "WEST" || laneID == "EAST")) {
				activeCarCount += s->getCarCount();
			}
		}

		int targetDuration = 1;
		if (activeStrategy != nullptr) {
			targetDuration = activeStrategy->calculateGreenDuration(activeCarCount);
		}
		else targetDuration = 30;
		if (targetDuration <= 0) targetDuration = 1;

		++ticksInCurrPhase;
		bool timeExpired = (ticksInCurrPhase >= targetDuration);

		if (timeExpired || pedestrianCrossRequested) {
			if (pedestrianInCrosswalk || (pedestrianCrossRequested && isLaneInPhase(pedestrianHoldLaneID, currentPhaseIndex))) {
				if (diagnostics != nullptr) {
					diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Holding light switch for pedestrian on: " + pedestrianHoldLaneID, totalCars);
				}
			}
			else {
				bool dilemmaHazard = false;
				for (const auto& s : targetIntersection->getSensor()) {
					if (s == nullptr) continue;
					std::string laneID = s->getLaneID();

					bool isActiveDirection = (currentPhaseIndex == 0 && (laneID == "NORTH" || laneID == "SOUTH")) ||
						(currentPhaseIndex == 1 && (laneID == "WEST" || laneID == "EAST"));
					if (!isActiveDirection) continue;

					for (const auto& v : s->getIncomingVehicles()) {
						if (v != nullptr && safetyStrategy != nullptr) {
							VehicleTelemetry vtel = v->getTelemetry();
							if (safetyStrategy->checkDilemmaZoneHazard(vtel.speedMps, vtel.distanceMeter)) {
								dilemmaHazard = true;
								break;
							}
						}
					}
					if (dilemmaHazard) break;
				}

				if (dilemmaHazard) {
					if (diagnostics != nullptr) {
						diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Holding light switch for dilemma zone", totalCars);
					}
				}
				else {
					currentPhaseIndex = (currentPhaseIndex + 1) % targetIntersection->getPhases().size();

					for (size_t i = 0; i < targetIntersection->getPhases().size(); i++) {
						if (targetIntersection->getPhases()[i] == nullptr) continue;
						if (i == currentPhaseIndex) {
							targetIntersection->getPhases()[i]->grantRightOfWay();
						}
						else {
							targetIntersection->getPhases()[i]->revokeRightOfWay();
						}
					}

					ticksInCurrPhase = 0;
					pedestrianCrossRequested = false;
					if (diagnostics != nullptr) {
						diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Phase rotated", totalCars);
					}
				}
			}
		}
		if (diagnostics != nullptr) {
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "1 second elapsed", totalCars);
		}
		targetIntersection->tickAllPhases();
	}
	catch (const SensorFailureException& se) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), se.what());
		}
		else {
			std::cerr << se.what() << "\n";
		}
	}
	catch (const InvalidPhaseException& pe) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), pe.what());
		}
		else {
			std::cerr << pe.what() << "\n";
		}
	}
	catch (const std::exception& e) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), e.what());
		}
		else {
			std::cerr << "Error occurred: " << e.what() << "\n";
		}
	}
	catch (...) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), "Unknown error occurred");
		}
		else {
			std::cerr << "Unknown error occurred\n";
		}
	}
}