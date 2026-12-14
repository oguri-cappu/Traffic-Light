#include "orchestration/SimulationUtils.hpp"
#include <fstream>
#include <iostream>

MetricsLogger::MetricsLogger(std::string filename) :logFileName(filename), criticalEventCount(0) {
	std::ofstream outFile(logFileName);
	if (!outFile.is_open()) {
		std::cerr << "Failed to open log file: " << logFileName << "\n";
		return;
	}

	outFile << "====== Simulation Diagnostic Started ======\n";
}

void MetricsLogger::logTelemetryFrame(int timeTick, std::string id, int count) {
	std::ofstream outFile(logFileName, std::ios::app);
	if (!outFile.is_open()) {
		std::cerr << "Failed to open log file: " << logFileName << "\n";
		return;
	}

	outFile << "[Tick: " << timeTick << "] [Telemetry] " << "Source: " << id << " | Vehicles: " << count << "\n";
}

void MetricsLogger::logFaultAlert(int timeTick, std::string errorMsg) {
	criticalEventCount++;
	std::ofstream outFile(logFileName, std::ios::app);
	if (!outFile.is_open()) {
		std::cerr << "Failed to open log file: " << logFileName << "\n";
	}
	else {
		outFile << "[Tick: " << timeTick << "] [Fault #" << criticalEventCount << "] " << errorMsg << "\n";
	}

	std::cerr << "[Tick: " << timeTick << "] [Fault #" << criticalEventCount << "] " << errorMsg << "\n";
}

SimulationClock::SimulationClock() :currentTick(8 * 3600), timeScale(1) {}

void SimulationClock::advanceClock() {
	currentTick += timeScale;
}

int SimulationClock::getCurrentTick() {
	return currentTick - 28800;
}

bool SimulationClock::isNightHours() {
	//assuming timeScale(1) is 1 second irl
	int currentHour = currentTick / 3600;
	if ((currentHour % 24 <= 5) || (currentHour % 24 >= 23)) {
		return true;
	}
	return false;
}