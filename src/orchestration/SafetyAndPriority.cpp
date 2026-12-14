#include "orchestration/SafetyAndPriority.hpp"

//Dilemma Protection
DilemmaZoneProtectionStrategy::DilemmaZoneProtectionStrategy(int yellowTime, double speedThresh)
	: yellowDurationSeconds(yellowTime), speedThresholdMps(speedThresh) {}

bool DilemmaZoneProtectionStrategy::checkDilemmaZoneHazard(double speed, double distance) {
	if (speed <= 0.0 || speed < speedThresholdMps || distance <= 0.0) {
		return false;
	}

	constexpr double reactionTimeSec = 1.0;
	constexpr double comfortableDecelMps2 = 3.5;

	double stoppingDistance = (speed * reactionTimeSec) + ((speed * speed) / (2.0 * comfortableDecelMps2));
	double clearingDistance = speed * static_cast<double>(yellowDurationSeconds);

	return (distance < stoppingDistance) && (distance > clearingDistance);
}

EmergencyPriorityHandler::EmergencyPriorityHandler()
	: preEmptionActive(false), savedPhaseId(-1) {}

void EmergencyPriorityHandler::handleEmergencyPreemption(std::string triggerLaneId, std::vector<Phase*>& managedPhases) {
//fail-safe catch in case no phase is monitored
	if (managedPhases.empty()) {
		throw InvalidPhaseException("Loi: Khong the thuc thi uu tien khan cap: Khong co pha nao duoc theo doi.");
	}
//restoring normal operation:
	//returning right of way to savedPhaseId
	if (triggerLaneId == "CLEAR" || triggerLaneId == "NONE") {
		if (preEmptionActive) {
			for (size_t i = 0; i < managedPhases.size(); i++) {
				if (static_cast<int>(i) == savedPhaseId) {
					managedPhases[i]->grantRightOfWay();
				}
				else {
					managedPhases[i]->revokeRightOfWay();
				}
			}
			preEmptionActive = false;
			savedPhaseId = -1;
		}
		return;
	}

//handling emergency exception:
	//map incoming sensor lane ID to phase index: 0(NS), 1(EW)
	int targetPhaseIndex = 0;
	if (triggerLaneId == "EAST" || triggerLaneId == "WEST") {
		if (managedPhases.size() > 1) targetPhaseIndex = 1;
		else targetPhaseIndex = 0;
	}
	//save interrupted phase before overrding to return right of way later
	if (!preEmptionActive) {
		if (targetPhaseIndex == 0 && managedPhases.size() > 1) savedPhaseId = 1;
		else savedPhaseId = 0;
		preEmptionActive = true;
	}
	//stop all phases and grant right of way to emergency phase
	for (size_t i = 0; i < managedPhases.size(); i++) {
		if (static_cast<int>(i) == targetPhaseIndex) managedPhases[i]->grantRightOfWay();
		else managedPhases[i]->revokeRightOfWay();
	}
}