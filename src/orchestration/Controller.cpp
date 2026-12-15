#include "orchestration/Controller.hpp"
#include <utility>
#include <iostream>

Controller::Controller(std::unique_ptr<Intersection> intersection):
	targetIntersection(std::move(intersection)),
	activeStrategy(std::make_unique<FixedTimingStrategy>(30)),
	safetyStrategy(std::make_unique<DilemmaZoneProtectionStrategy>(3, 10.0)),
	emergencyHandler(std::make_unique<EmergencyPriorityHandler>()),
	clock(std::make_unique<SimulationClock>()),
	diagnostics(std::make_unique<MetricsLogger>("logs/simulation.log")),
	pedestrianCrossRequested(0), pedestrianInCrosswalk(0), nightModeActive(0), failSafeActive(0), currentPhaseIndex(0),
	ticksInCurrPhase(0), clearanceStage(0), pendingPhaseIndex(0), pedestrianHoldLaneID("") {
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

//tự đặt một chế độ thời gian
void Controller::setTimingStrategy(std::unique_ptr<TimingStrategy> newStrategy) {
	if (newStrategy == nullptr) return;
	activeStrategy = std::move(newStrategy);

	if (diagnostics != nullptr && clock != nullptr)
		diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Da cap nhat che do thoi gian", 0);
}

//tự đặt chế độ đêm
void Controller::setNightMode(bool enabled) {
	nightModeActive = enabled;
	
	if (clock != nullptr && diagnostics != nullptr) {
		std::string status = "Trong che do dem";
		if (clock != nullptr && diagnostics != nullptr && !nightModeActive) {
			status = "Trong che do ngay";
		}
		diagnostics->logTelemetryFrame(clock->getCurrentTick(), status, 0);
	}
}

bool Controller::isLaneInPhase(const std::string& laneID, int phaseIndex) const {
	if (phaseIndex == 0) return laneID == "NORTH" || laneID == "SOUTH";
	if (phaseIndex == 1)return laneID == "WEST" || laneID == "EAST";
	return false;
}

//hàm này cập nhật tình hình của ngã tư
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
			throw SensorFailureException::SensorFailureException("Cam bien loi tai: " + eventSourceId);
		}

		if (triggeringSensor->isEmergencyPresent()) {
			std::vector<Phase*> rawPhases;
			for (const auto& ph : targetIntersection->getPhases())
				rawPhases.push_back(ph.get());
			emergencyHandler->handleEmergencyPreemption(eventSourceId, rawPhases);
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Tinh huong khan cap tai: " + eventSourceId, triggeringSensor->getCarCount());
		}

		if (triggeringSensor->hasPedestrianWaiting() || triggeringSensor->isPedestrianCrossing()) {
			pedestrianHoldLaneID = eventSourceId;
			pedestrianInCrosswalk = triggeringSensor->isPedestrianCrossing();
			pedestrianCrossRequested = true;
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Nguoi qua duong dang doi tai: " + eventSourceId, triggeringSensor->getCarCount());

			const auto& phases = targetIntersection->getPhases();
			if (isLaneInPhase(eventSourceId, currentPhaseIndex) && currentPhaseIndex < static_cast<int>(phases.size()) && phases[currentPhaseIndex] != nullptr) {
				phases[currentPhaseIndex]->grantPedestrianWalk();
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Cho phep nguoi doi bo qua duong tai (pha, lan): " + std::to_string(currentPhaseIndex) + ", " + eventSourceId, 0);
			}
		}
		else if (eventSourceId == pedestrianHoldLaneID) {
			pedestrianInCrosswalk = false;
			bool wasActivePhase = isLaneInPhase(eventSourceId, currentPhaseIndex);
			pedestrianHoldLaneID.clear();

			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Nguoi di bo da qua duong tai: " + eventSourceId, triggeringSensor->getCarCount());

			const auto& phases = targetIntersection->getPhases();
			if (wasActivePhase && currentPhaseIndex < static_cast<int>(phases.size()) && phases[currentPhaseIndex] != nullptr) {
				phases[currentPhaseIndex]->grantRightOfWay();
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Chuyen den cho nguoi qua duong sang RED tai (pha, lan): " + std::to_string(currentPhaseIndex) + ", " + eventSourceId, 0);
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
			std::cerr << "Loi xay ra: " << e.what() << "\n";
		}
	}
	catch (...) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), "Loi khong ro xay ra");
		}
		else {
			std::cerr << "Loi khong ro xay ra\n";
		}
	}

}

void Controller::stepSimulationClock() {
	//kiểm tra các thành phần cốt lõi
	if (clock == nullptr || targetIntersection == nullptr) {
		if (diagnostics != nullptr) {
			if (clock == nullptr)
				diagnostics->logFaultAlert(0, "Loi nghiem trong: clock la nullptr");
			if (targetIntersection == nullptr)
				diagnostics->logFaultAlert(0, "Loi nghiem trong: targetIntersection la nullptr");
		}
		if (targetIntersection == nullptr)
			std::cerr << "Loi nghiem trong: targetIntersection la nullptr\n";
		if (clock == nullptr)
			std::cerr << "Loi nghiem trong: clock la nullptr\n";
		return;
	}
	clock->advanceClock();

	//khối try catch này được thực thi theo thứ tự ưu tiên
	try {
		//kiểm tra pha và cảm biến thông qua trung gian failSafeActive được đặt trong update
		if (failSafeActive) {
			for (const auto& ph : targetIntersection->getPhases()) {
				if (ph == nullptr) continue;
				ph->enterFailSafeMode();
			}
			if (diagnostics != nullptr) {
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Trong che do an toan su co", 0);
			}
			targetIntersection->tickAllPhases();
			return;
		}

		//trường hợp khẩn cấp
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
			clearanceStage = 0;
			targetIntersection->tickAllPhases();
			if (diagnostics != nullptr) {
				diagnostics->logTelemetryFrame(clock->getCurrentTick(), laneInImergency + " co truong hop khan cap", 0);
			}
			return;
		}
		else {
			emergencyHandler->handleEmergencyPreemption("CLEAR", rawPhases);
		}

		//chuyển chế độ đêm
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
//đoạn code này có mục đích cho đèn vàng chạy hết trước khi chuyển pha thay vì chuyển ngay lập tức
		if (clearanceStage != 0) { //clearanceStage mang 3 giá trị: 0: không có gì, 1: đợi hết đèn vàng, 2: đợi hết all-red
			const auto& phases = targetIntersection->getPhases();
			if (clearanceStage == 1) {
				bool outgoingStillYellow = currentPhaseIndex < (int)phases.size() && phases[currentPhaseIndex] != nullptr
					&& phases[currentPhaseIndex]->getRepColor() == LightStateEnum::YELLOW;
				if (!outgoingStillYellow) {
					if (pendingPhaseIndex < (int)phases.size() && phases[pendingPhaseIndex] != nullptr) {
						phases[pendingPhaseIndex]->enterAllRedClearance();
					}
					clearanceStage = 2;
					if (diagnostics != nullptr) diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Dang doi het ALL-RED", 0);
				}
			}
			else if (clearanceStage == 2) {
				bool incomingStillAllRed = pendingPhaseIndex < (int)phases.size() && phases[pendingPhaseIndex] != nullptr
					&& phases[pendingPhaseIndex]->getRepColor() == LightStateEnum::ALL_RED;
				if (!incomingStillAllRed) {
					currentPhaseIndex = pendingPhaseIndex;
					clearanceStage = 0;
					ticksInCurrPhase = 0;
					if (diagnostics != nullptr) diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Da chuyen pha", 0);
				}
			}
			targetIntersection->tickAllPhases();
			return;
		}

		//timing thường, người qua đường và dilemma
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
					diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Dang giu den cho nguoi di bo tai: " + pedestrianHoldLaneID, totalCars);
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
						diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Dang giu den cho khu vuc tien thoai luong nan", totalCars);
					}
				}
				else {
					pendingPhaseIndex = (currentPhaseIndex + 1) % targetIntersection->getPhases().size();
					if (targetIntersection->getPhases()[currentPhaseIndex] != nullptr) {
						targetIntersection->getPhases()[currentPhaseIndex]->revokeRightOfWay();
					}
					clearanceStage = 1;
					pedestrianCrossRequested = false;
					if (diagnostics != nullptr) diagnostics->logTelemetryFrame(clock->getCurrentTick(), "Bat dau qua trinh chuyen pha (den vang chay)", totalCars);
				}
			}
		}
		if (diagnostics != nullptr) {
			diagnostics->logTelemetryFrame(clock->getCurrentTick(), "1 giay da troi qua", totalCars);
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
			std::cerr << "Loi xay ra: " << e.what() << "\n";
		}
	}
	catch (...) {
		failSafeActive = true;
		if (diagnostics != nullptr && clock != nullptr) {
			diagnostics->logFaultAlert(clock->getCurrentTick(), "Loi khong biet xay ra");
		}
		else {
			std::cerr << "Loi khong biet xay ra\n";
		}
	}
}