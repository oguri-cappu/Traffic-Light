#include <iostream>
#include <memory>
#include <filesystem>
#include <random>
#include <thread>
#include <chrono>
#include <conio.h>

#include "Common.hpp"
#include "signaling/TrafficLight.hpp"
#include "signaling/Phase.hpp"
#include "sensing/Sensor.hpp"
#include "vehicle/Vehicle.h"
#include "vehicle/VehicleFactory.h"
#include "orchestration/Intersection.hpp"
#include "orchestration/TimingStrategy.hpp"
#include "orchestration/Controller.hpp"

void runTicks(Controller& controller, int ticks, const std::string& label) {
    std::cout << "\n--- " << label << " (" << ticks << " ticks) ---\n";
    for (int i = 0; i < ticks; ++i) {
        controller.stepSimulationClock();
    }
}

void runHardcodedTests() {
    std::cout << "====================================================\n";
    std::cout << "  SMART TRAFFIC INTERSECTION SIMULATION TEST SUITE  \n";
    std::cout << "====================================================\n";

    // ------------------------------------------------------------------------
    // SETUP: Build TrafficLights, Intersection, Phases, and Sensors
    // ------------------------------------------------------------------------
    // Parameters: (redDuration, yellowDuration, greenDuration)
    auto northLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto southLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto eastLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto westLight = std::make_unique<TrafficLight>(30, 3, 27);

    auto intersection = std::make_unique<Intersection>("INT_MAIN_01");

    auto nsPhase = std::make_unique<Phase>("NORTH-SOUTH");
    nsPhase->addLight(northLight.get());
    nsPhase->addLight(southLight.get());

    auto ewPhase = std::make_unique<Phase>("EAST-WEST");
    ewPhase->addLight(eastLight.get());
    ewPhase->addLight(westLight.get());

    // Phase 0: North-South (Main Street) | Phase 1: East-West (Cross Street)
    intersection->addPhase(std::move(nsPhase));
    intersection->addPhase(std::move(ewPhase));

    auto northSensorPtr = std::make_unique<Sensor>("NORTH");
    auto southSensorPtr = std::make_unique<Sensor>("SOUTH");
    auto eastSensorPtr = std::make_unique<Sensor>("EAST");
    auto westSensorPtr = std::make_unique<Sensor>("WEST");

    Sensor* northSensor = northSensorPtr.get();
    Sensor* southSensor = southSensorPtr.get();
    Sensor* eastSensor = eastSensorPtr.get();
    Sensor* westSensor = westSensorPtr.get();

    intersection->addSensor(std::move(northSensorPtr));
    intersection->addSensor(std::move(southSensorPtr));
    intersection->addSensor(std::move(eastSensorPtr));
    intersection->addSensor(std::move(westSensorPtr));

    Controller controller(std::move(intersection));

    // ------------------------------------------------------------------------
    // TEST CASE 1: FixedTimingStrategy & Normal Phase Rotation
    // ------------------------------------------------------------------------
    controller.setTimingStrategy(std::make_unique<FixedTimingStrategy>(5));
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Sedan, { 10.0, 50.0, 1.5 }));
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Sedan, { 9.0, 65.0, 1.5 }));
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Motorcycle, { 11.0, 40.0, 0.2 }));
    runTicks(controller, 30, "Test 1: Fixed Timing (5s cycle) & Phase Rotation");

    // ------------------------------------------------------------------------
    // TEST CASE 2: Dynamic ActuatedTimingStrategy Switch
    // ------------------------------------------------------------------------
    controller.setTimingStrategy(std::make_unique<ActuatedTimingStrategy>(4, 2, 15));
    //clearing out vehicle from previous test 
    while (northSensor->getCarCount() > 0) northSensor->processNextVehicle();
    while (eastSensor->getCarCount() > 0) eastSensor->processNextVehicle();
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::PublicTransitBus, { 8.0, 80.0, 12.0 }));
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Truck, { 8.0, 95.0, 18.0 }));
    //northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Motorcycle, { 8.0, 50.0, 0.5 }));
    runTicks(controller, 30, "Test 2: Actuated Timing Strategy (Heavy N-S Traffic)");

    // Clear queued vehicles before dilemma zone test
    while (northSensor->getCarCount() > 0) northSensor->processNextVehicle();
    while (eastSensor->getCarCount() > 0) eastSensor->processNextVehicle();

    // ------------------------------------------------------------------------
    // TEST CASE 3: Dilemma Zone Protection Hold
    // ------------------------------------------------------------------------
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Sedan, { 16.0, 50.0, 1.5 }));
    runTicks(controller, 30, "Test 3: Dilemma Zone Protection Hold");
    northSensor->processNextVehicle();

    // ------------------------------------------------------------------------
    // TEST CASE 4: Pedestrian Priority & Crosswalk Clearance Hold
    // ------------------------------------------------------------------------
    controller.setTimingStrategy(std::make_unique<PedestrianPriorityStrategy>(5, 3, 12));
    southSensor->detectPedestrianWaiting();
    //southSensor->notifyObservers();
    runTicks(controller, 30, "Test 4a: Pedestrian Cross Requested");

    southSensor->startPedestrianCrossing();
    //southSensor->notifyObservers();
    runTicks(controller, 30, "Test 4b: Pedestrian Mid-Crosswalk Hold");

    southSensor->completePedestrianCrossing();
    //southSensor->notifyObservers();
    runTicks(controller, 30, "Test 4c: Pedestrian Cleared -> Phase Rotates");

    // ------------------------------------------------------------------------
    // TEST CASE 5: Emergency Vehicle Preemption & Recovery
    // ------------------------------------------------------------------------
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::EmergencyVehicle, { 20.0, 55.0, 3.5 }));
    //eastSensor->notifyObservers();
    runTicks(controller, 30, "Test 5a: Ambulance Approaching on EAST Lane");

    eastSensor->processNextVehicle(); // Ambulance clears the lane
    //eastSensor->notifyObservers();
    runTicks(controller, 30, "Test 5b: Ambulance Cleared -> Normal Flow Restored");

    // ------------------------------------------------------------------------
    // TEST CASE 6: Manual Night Mode Override
    // ------------------------------------------------------------------------
    controller.setNightMode(true);
    runTicks(controller, 30, "Test 6a: Night Mode Enabled (Flashing Yellow)");

    controller.setNightMode(false);
    runTicks(controller, 30, "Test 6b: Night Mode Disabled (Back to Daytime)");

    // ------------------------------------------------------------------------
    // TEST CASE 7: Sensor Failure Exception & Fail-Safe Mode Lock
    // ------------------------------------------------------------------------
    westSensor->setFunctional(false);
    //westSensor->notifyObservers();
    runTicks(controller, 30, "Test 7: Sensor Failure -> Fail-Safe Flashing Red");

    std::cout << "\n====================================================\n";
    std::cout << "  ALL TESTS COMPLETED - CHECK logs/simulation.log   \n";
    std::cout << "====================================================\n";
}

void runLiveSimulation() {
    // ------------------------------------------------------------------------
    // SETUP: Build TrafficLights, Intersection, Phases, and Sensors
    // ------------------------------------------------------------------------
    // Parameters: (redDuration, yellowDuration, greenDuration)
    auto northLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto southLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto eastLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto westLight = std::make_unique<TrafficLight>(30, 3, 27);

    auto intersection = std::make_unique<Intersection>("INT_LIVE_01");

    auto nsPhase = std::make_unique<Phase>("NORTH-SOUTH");
    nsPhase->addLight(northLight.get());
    nsPhase->addLight(southLight.get());

    auto ewPhase = std::make_unique<Phase>("EAST-WEST");
    ewPhase->addLight(eastLight.get());
    ewPhase->addLight(westLight.get());

    // Phase 0: North-South (Main Street) | Phase 1: East-West (Cross Street)
    intersection->addPhase(std::move(nsPhase));
    intersection->addPhase(std::move(ewPhase));

    auto northSensorPtr = std::make_unique<Sensor>("NORTH");
    auto southSensorPtr = std::make_unique<Sensor>("SOUTH");
    auto eastSensorPtr = std::make_unique<Sensor>("EAST");
    auto westSensorPtr = std::make_unique<Sensor>("WEST");

    Sensor* sensors[4] = {
        northSensorPtr.get(),
        southSensorPtr.get(),
        eastSensorPtr.get(),
        westSensorPtr.get()
    };

    intersection->addSensor(std::move(northSensorPtr));
    intersection->addSensor(std::move(southSensorPtr));
    intersection->addSensor(std::move(eastSensorPtr));
    intersection->addSensor(std::move(westSensorPtr));

    Controller controller(std::move(intersection));
    // Base = 5s, Step = 2s per car, Max = 20s
    controller.setTimingStrategy(std::make_unique<ActuatedTimingStrategy>(5, 2, 20));

    // ------------------------------------------------------------------------
    // SIMULATION: Setup Random Generators & Continuous Loop
    // ------------------------------------------------------------------------
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> laneDist(0, 3);
    std::uniform_int_distribution<int> rollDist(1, 100);
    std::uniform_real_distribution<double> speedDist(8.0, 18.0);
    std::uniform_real_distribution<double> distDist(20.0, 90.0);

    std::cout << "\n====================================================\n";
    std::cout << "  LIVE RANDOM TRAFFIC SIMULATION STARTED            \n";
    std::cout << "  Press ANY KEY in the console to stop safely...    \n";
    std::cout << "====================================================\n\n";

    int tick = 0;

    while (!_kbhit()) {
        ++tick;
        std::cout << "[Tick " << tick << "] ";

        // 45% chance per tick to inject a random vehicle into a random lane
        if (rollDist(rng) <= 45) {
            int laneIdx = laneDist(rng);
            Sensor* chosenSensor = sensors[laneIdx];
            int typeRoll = rollDist(rng);
            VehicleType vType = VehicleType::Sedan;
            double weight = 1.5;
            std::string typeName = "Sedan";
            if (typeRoll <= 5) { // 5% chance: Emergency Vehicle
                vType = VehicleType::EmergencyVehicle;
                weight = 3.5;
                typeName = "EMERGENCY";
            }
            else if (typeRoll <= 20) { // 15% chance: Truck
                vType = VehicleType::Truck;
                weight = 18.0;
                typeName = "Truck";
            }
            else if (typeRoll <= 35) { // 15% chance: Bus
                vType = VehicleType::PublicTransitBus;
                weight = 12.0;
                typeName = "Bus";
            }
            else if (typeRoll <= 55) { // 20% chance: Motorcycle
                vType = VehicleType::Motorcycle;
                weight = 0.2;
                typeName = "Motorcycle";
            }
            VehicleTelemetry tel{ speedDist(rng), distDist(rng), weight };
            chosenSensor->addVehicleToLane(VehicleFactory::createVehicle(vType, tel));
            //chosenSensor->notifyObservers();
            std::cout << "+ Spawned " << typeName << " on " << chosenSensor->getLaneID() << " | ";
        }
        // 15% chance per tick to simulate a pedestrian pressing the button or crossing
        int pedLaneIdx = laneDist(rng);
        Sensor* pedSensor = sensors[pedLaneIdx];
        if (pedSensor->isPedestrianCrossing()) {
            pedSensor->completePedestrianCrossing();
            //pedSensor->notifyObservers();
            std::cout << "Pedestrian cleared " << pedSensor->getLaneID() << " | ";
        }
        else if (pedSensor->hasPedestrianWaiting()) {
            pedSensor->startPedestrianCrossing();
            //pedSensor->notifyObservers();
            std::cout << "Pedestrian crossing " << pedSensor->getLaneID() << " | ";
        }
        else if (rollDist(rng) <= 15) {
            pedSensor->detectPedestrianWaiting();
            //pedSensor->notifyObservers();
            std::cout << "+ Pedestrian waiting at " << pedSensor->getLaneID() << " | ";
        }
        // 50% chance per tick to clear 1 vehicle from a random non-empty lane
        int clearIdx = laneDist(rng);
        if (sensors[clearIdx]->getCarCount() > 0 && rollDist(rng) <= 50) {
            sensors[clearIdx]->processNextVehicle();
            //sensors[clearIdx]->notifyObservers();
            std::cout << "- Cleared 1 vehicle on " << sensors[clearIdx]->getLaneID() << " | ";
        }
        std::cout << "\n";
        // Advance Controller clock by 1 second
        controller.stepSimulationClock();
        // Pause 1 second between ticks (lower to 250ms for faster testing)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    // Consume the key press cleanly so it doesn't leak into the terminal
    (void)_getch();
    std::cout << "\n====================================================\n";
    std::cout << "  SIMULATION STOPPED BY USER AT TICK " << tick << "\n";
    std::cout << "  Full telemetry saved to logs/simulation.log       \n";
    std::cout << "====================================================\n";
}

int main() {
    std::filesystem::create_directories("logs");
    int choice = 0;
    std::cout << "====================================================\n";
    std::cout << "  SMART TRAFFIC INTERSECTION CONTROL SYSTEM         \n";
    std::cout << "====================================================\n";
    std::cout << "  [1] Run Hardcoded Verification Suite (Tests 1-7)  \n";
    std::cout << "  [2] Run Live Self-Sustaining Simulation           \n";
    std::cout << "====================================================\n";
    std::cout << "Select mode (1 or 2): ";
    std::cin >> choice;
    if (choice == 1) {
        runHardcodedTests();
    }
    else if (choice == 2) {
        runLiveSimulation();
    }
    else {
        std::cout << "Invalid selection. Exiting.\n";
    }
    return 0;
}