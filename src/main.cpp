#include <iostream>
#include <memory>
#include <filesystem>
#include <random>
#include <thread>
#include <chrono>
#include <functional>
#include <fstream>
#include <conio.h>
#include "ConsoleInput.hpp"

#include "Common.hpp"
#include "signaling/TrafficLight.hpp"
#include "signaling/Phase.hpp"
#include "sensing/Sensor.hpp"
#include "vehicle/Vehicle.h"
#include "vehicle/VehicleFactory.h"
#include "orchestration/Intersection.hpp"
#include "orchestration/TimingStrategy.hpp"
#include "orchestration/Controller.hpp"

//hàm này dùng để log bài test nào đã hoàn thành cho dễ nhìn
void logTestMessage(const int testIndex, const std::string followUp) {
    std::ofstream outFile("logs/simulation.log", std::ios::app);
    if (!outFile.is_open()) {
        std::cerr << "Loi: Khong mo duoc tep\n";
        exit(36);
    }

    outFile << "Test #" + std::to_string(testIndex) + followUp + " hoan thanh\n\n";

    outFile.close();
}

//hàm này dùng để log hiện tại đang là pha nào xanh trong khi test để chứng minh việc chuyển pha là đúng
void logCurrentPhase(bool onNS) {
    std::ofstream outFile("logs/simulation.log", std::ios::app);
    if (!outFile.is_open()) std::cerr << "Loi: Khong mo duoc tep\n";
    else {
        if (onNS) outFile << "Pha hien tai la NS\n";
        else outFile << "Pha hien tai la EW\n";
    }
    outFile.close();
}

/*
    hàm runUntil mục đích là cho controller nhích từng tick cho đến khi
    std::function<bool> condition (cái này là loại tham số trả về cho biểu thức lambda được dùng trong các lời gọi)
    trả về true; hoặc số ticks trôi qua đạt maxTicks (ngăn vòng lặp vô hạn trong trường hợp có bug)
    (nếu condition vẫn là false khi đạt maxTicks thì test này là hỏng)
*/
int runUntil(Controller& controller, std::function<bool()> condition, int maxTicks, const std::string& label) {
    std::cout << "\n--- " << label << " (tham do, gioi han " << maxTicks << " ticks) ---\n";
    for (int i = 0; i < maxTicks; ++i) {
        if (condition()) {
            std::cout << "[NGHIEM DUNG] Dieu kien duoc thoa man sau " << i << " tick(s): " << label << "\n";
            return i;
        }
        controller.stepSimulationClock();
    }
    if (condition()) {
        std::cout << "[NGHIEM DUNG] Dieu kien duoc thoa man sau " << maxTicks << " tick(s): " << label << "\n";
        return maxTicks;
    }
    std::cout << "[NGHIEM SAI] Qua han sau " << maxTicks << " ticks trong khi doi: " << label << "\n";
    return maxTicks;
}

/*
    hàm này cũng nhích từng tick và kiểm tra invariant (cùng kiểu logic với cái condition ở hàm ngay trên)
    mỗi khi sang tick mới cho đến khi đạt maxTicks. Hàm này vận dụng trong các bài test nơi mà 1 điều gì
    đó CHƯA NÊN xảy ra (ví dụ như pha đổi trong khi có xe đang trong yellow dilemma): nếu nó dừng
    vì invariant tức là test hỏng. Giới hạn maxTicks được đặt dựa trên trường hợp xấu nhất có thể xảy ra
*/
void runWhile(Controller& controller, std::function<bool()> invariant, int maxTicks, const std::string& label) {
    std::cout << "\n--- " << label << " (dieu kien bat bien, khoang thoi gian " << maxTicks << " ticks) ---\n";
    for (int i = 0; i < maxTicks; ++i) {
        if (!invariant()) {
            std::cout << "[NGHIEM SAI] Dieu kien bat bien bi vi pham o tick thu " << i << ": " << label << "\n";
            return;
        }
        controller.stepSimulationClock();
    }
    std::cout << "[NGHIEM DUNG] Dieu kien bat bien khong doi trong " << maxTicks << "-khoang thoi gian: " << label << "\n";
}

void runHardcodedTests() {
    std::cout << "====================================================\n";
    std::cout << "  CAC KICH BAN KIEM THU HE THONG DIEU KHIEN GIAO LO  \n";
    std::cout << "====================================================\n";

    // ------------------------------------------------------------------------
    // setup: khởi tạo đèn, ngã tư, các pha và cảm biến
    // ------------------------------------------------------------------------
    // đưa vào các tham số: thời gian xanh vàng đỏ
    auto northLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto southLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto eastLight = std::make_unique<TrafficLight>(30, 3, 27);
    auto westLight = std::make_unique<TrafficLight>(30, 3, 27);
    //tạo cái ngã tư đang xét
    auto intersection = std::make_unique<Intersection>("INT_MAIN_01");
    //đưa đèn vào pha tương ứng
    auto nsPhase = std::make_unique<Phase>("NORTH-SOUTH");
    nsPhase->addLight(northLight.get());
    nsPhase->addLight(southLight.get());

    auto ewPhase = std::make_unique<Phase>("EAST-WEST");
    ewPhase->addLight(eastLight.get());
    ewPhase->addLight(westLight.get());

    //cho phases[0] là NS và phases[1] là EW, đồng nghĩa với cài luôn 0 là ns, 1 là ew
    intersection->addPhase(std::move(nsPhase));
    intersection->addPhase(std::move(ewPhase));

    //tạo các SensorPtr sở hữu Sensor tương ứng
    auto northSensorPtr = std::make_unique<Sensor>("NORTH");
    auto southSensorPtr = std::make_unique<Sensor>("SOUTH");
    auto eastSensorPtr = std::make_unique<Sensor>("EAST");
    auto westSensorPtr = std::make_unique<Sensor>("WEST");
    //lưu các con trỏ KHÔNG có quyền sở hữu để gọi các phương thức về sau
    Sensor* northSensor = northSensorPtr.get();
    Sensor* southSensor = southSensorPtr.get();
    Sensor* eastSensor = eastSensorPtr.get();
    Sensor* westSensor = westSensorPtr.get();
    //đưa quyền sở hữu các con trỏ unique_ptr cho ngã tư
    intersection->addSensor(std::move(northSensorPtr));
    intersection->addSensor(std::move(southSensorPtr));
    intersection->addSensor(std::move(eastSensorPtr));
    intersection->addSensor(std::move(westSensorPtr));
/*
    note: lí do tại sao lại khởi tạo các cảm biến như vậy
     - tạo các unique_ptr và đưa quyền sở hữu cho intersection đảm bảo ra khỏi scope = tự hủy
     - vẫn có các con trỏ KHÔNG có quyền sở hữu để gọi các phương thức dễ dàng
*/
    //trao lại quyền sở hữu intersection cho controller
    Controller controller(std::move(intersection));

    //cho nhảy trước 1 tick để log in ra tick 1 thay vì tick 0 cho dễ hiểu
    controller.stepSimulationClock();

    // ------------------------------------------------------------------------
    // case 1: FixedTimingStrategy & xoay tua bình thường
    // ------------------------------------------------------------------------
    controller.setTimingStrategy(std::make_unique<FixedTimingStrategy>(5));
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Sedan, { 10.0, 50.0, 1.5 }));
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Sedan, { 9.0, 65.0, 1.5 }));
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Motorcycle, { 11.0, 40.0, 0.2 }));
    {
        //tất cả các case khác đều có 2 dòng code này (hoặc bool khác tùy vào tính chất case) để log phase hiện tại
        bool startedOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
        logCurrentPhase(startedOnNS);

        //vận dụng runUntil để chạy xem chuyển pha có như ý định thiết kế
        //ở đây có thể thấy lambda được viết ở trong, các vận dụng khác của runUntil cũng tương tự vậy
        //note: giải phẫu lambda: [Capture](Tham số){Thân hàm}
        runUntil(controller, [&]() {
            bool nsGreen = northLight->getCurrentColor() == LightStateEnum::GREEN;
            bool ewGreen = eastLight->getCurrentColor() == LightStateEnum::GREEN;
            return startedOnNS ? ewGreen : nsGreen; //biểu thức if rút gọn check xem đèn đã nhảy sang pha ngược lại chưa
            }, 60, "Test 1: Timing co dinh (chu ki 5s) -> chuyen pha");
    }
        //log lại cái tên test cho dễ phân biệt, mọi test đều có
        logTestMessage(1, "");

    // ------------------------------------------------------------------------
    // case 2: thay đổi linh hoạt dựa trên lưu lượng
    // nhằm mục đích thể hiện hoạt động thì ở đây ta xét 4 xe trên đường EAST
    // ------------------------------------------------------------------------
    controller.setTimingStrategy(std::make_unique<ActuatedTimingStrategy>(4, 2, 15));
    //giải tán xe từ test trước. Nhằm đơn giản hóa các kịch bản, 2 lệnh while này được chạy trước mọi test case
    while (northSensor->getCarCount() > 0) northSensor->processNextVehicle();
    while (eastSensor->getCarCount() > 0) eastSensor->processNextVehicle();
    
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::PublicTransitBus, { 8.0, 80.0, 12.0 }));
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Truck, { 8.0, 95.0, 18.0 }));
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Motorcycle, { 8.0, 50.0, 0.5 }));
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Motorcycle, { 8.0, 50.0, 0.5 }));

    {
        bool startedOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
        logCurrentPhase(startedOnNS);

        runUntil(controller, [&]() {
            bool nsGreen = northLight->getCurrentColor() == LightStateEnum::GREEN;
            bool ewGreen = eastLight->getCurrentColor() == LightStateEnum::GREEN;
            return startedOnNS ? ewGreen : nsGreen;
            }, 60, "Test 2: Timing linh hoat (EW luu luong giao thong lon) -> pha van chuyen du den xanh keo dai");
        logTestMessage(2, "");
    }
    //ở bài 3 ta xét xe rơi vào dilemma trên trục NS nên ta đợi nó tự đến:
    runUntil(controller, [&]() { return northLight->getCurrentColor() == LightStateEnum::GREEN; }, 80,
        "Test 2b: chuyen pha ve NS (dieu kien cho Test 3)");
    logTestMessage(2, "b");

    //giải tán xe
    while (northSensor->getCarCount() > 0) northSensor->processNextVehicle();
    while (eastSensor->getCarCount() > 0) eastSensor->processNextVehicle();

    // ------------------------------------------------------------------------
    // case 3: test giữ đèn khi có xe rơi vào dilemma
    // ------------------------------------------------------------------------
    bool startedOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(startedOnNS);

    //vòng for này mục đích để đẩy thời gian đèn xanh đến gần kết thúc trước khi thêm xe
    for (int i = 0; i < 4; i++) controller.stepSimulationClock();
    northSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::Sedan, { 16.0, 50.0, 1.5 }));
    {
        LightStateEnum nsColorAtInjection = northLight->getCurrentColor();
        LightStateEnum ewColorAtInjection = eastLight->getCurrentColor();
        
        //biến này để xác định thời gian cần để xe đi qua đường
        int clearanceTime = (int)(northSensor->getIncomingVehicles()[0]->getTelemetry().distanceMeter / northSensor->getIncomingVehicles()[0]->getTelemetry().speedMps);
        runWhile(controller, [&]() {
            return northLight->getCurrentColor() == nsColorAtInjection
                && eastLight->getCurrentColor() == ewColorAtInjection;
            }, clearanceTime,
            "Test 3: Dilemma Zone Protection Hold -> khi xe dang trong vung nguy hiem, khong co su doi pha xay ra");
        logTestMessage(3, ""); 
    }
    northSensor->processNextVehicle();

    // ------------------------------------------------------------------------
    // case 4: người đi bộ
    // ------------------------------------------------------------------------
    controller.setTimingStrategy(std::make_unique<PedestrianPriorityStrategy>(5, 3, 12));
    //cho cảm biến phát hiện có người đứng đợi
    southSensor->detectPedestrianWaiting();
    
    bool isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    runUntil(controller, [&]() { return southLight->getCurrentColor() == LightStateEnum::PEDESTRIAN_WALK; }, 10,
        "Test 4a: Nguoi di bo yeu cau qua duong -> den SOUTH hien cho phep nguoi di bo");
    logTestMessage(4, "a");
    //cho người đi bộ bắt đầu đi qua đường
    southSensor->startPedestrianCrossing();

    isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    runWhile(controller, [&]() { return southLight->getCurrentColor() == LightStateEnum::PEDESTRIAN_WALK; }, 4,
        "Test 4b: Nguoi di bo dang o giua duong -> tin hieu di bo giu nguyen khi van dang qua duong");
    logTestMessage(4, "b");
    //cho người đi bộ đi xong
    southSensor->completePedestrianCrossing();
    
    {
        bool isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
        logCurrentPhase(isOnNS);

        runUntil(controller, [&]() { return southLight->getCurrentColor() != LightStateEnum::PEDESTRIAN_WALK; }, 10,
            "Test 4c: Nguoi di bo da qua duong -> giai phong tin hieu di bo");
        bool nsActiveAtClear = (northLight->getCurrentColor() == LightStateEnum::GREEN);
        logCurrentPhase(nsActiveAtClear);
        runUntil(controller, [&]() {
            bool nsGreen = northLight->getCurrentColor() == LightStateEnum::GREEN;
            bool ewGreen = eastLight->getCurrentColor() == LightStateEnum::GREEN;
            return nsActiveAtClear ? ewGreen : nsGreen;
            }, 60, "Test 4c: Chuyen pha sau khi nguoi di bo da qua duong");
        logTestMessage(4, "c");
    }

    // ------------------------------------------------------------------------
    // case 5: xe khẩn cấp
    // ------------------------------------------------------------------------

    //cho pha chuyển sang NS để kiểm tra ghi đè pha khi có khẩn cấp
    for (int i = 0; i < 13; i++) {
        controller.stepSimulationClock();
    }

    isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    //lưu lại pha đèn nào đang xanh trước khi có xe khẩn cấp
    TrafficLight* activeLightBeforeEmergency =
        (northLight->getCurrentColor() == LightStateEnum::GREEN) ? northLight.get() : eastLight.get();
    //thêm xe vào EAST
    eastSensor->addVehicleToLane(VehicleFactory::createVehicle(VehicleType::EmergencyVehicle, { 20.0, 55.0, 3.5 }));

    isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    runUntil(controller, [&]() { return eastLight->getCurrentColor() == LightStateEnum::GREEN; }, 20,
        "Test 5a: Xe cuu thuong den tu EAST -> pha EAST/WEST chuyen xanh");
    logTestMessage(5, "a");

    eastSensor->processNextVehicle(); //giải tán xe cứu thuơng
    
    isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    runUntil(controller, [&]() { return activeLightBeforeEmergency->getCurrentColor() == LightStateEnum::GREEN; }, 20,
        "Test 5b: Xe cuu thuong da di qua -> tra lai trang thai ban dau");
    logTestMessage(5, "b");

    isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    // ------------------------------------------------------------------------
    // case 6: đặt chế độ đêm
    // ------------------------------------------------------------------------
    controller.setNightMode(true);
    runUntil(controller, [&]() {
        auto c = northLight->getCurrentColor();
        return c == LightStateEnum::FLASHING_YELLOW || c == LightStateEnum::FLASHING_RED;
        }, 10, "Test 6a: Vao che do dem -> nhay den vang");
    logTestMessage(6, "a");

    controller.setNightMode(false);
    runUntil(controller, [&]() {
        auto c = northLight->getCurrentColor();
        return c != LightStateEnum::FLASHING_YELLOW && c != LightStateEnum::FLASHING_RED;
        }, 10, "Test 6b: Ngat che do dem -> quay ve che do ban ngay");
    logTestMessage(6, "b");

    isOnNS = (northLight->getCurrentColor() == LightStateEnum::GREEN);
    logCurrentPhase(isOnNS);

    // ------------------------------------------------------------------------
    // case 7: cảm biến hỏng & khóa luồng all-red
    // ------------------------------------------------------------------------
    westSensor->setFunctional(false);

    runUntil(controller, [&]() { return westLight->getCurrentColor() == LightStateEnum::FLASHING_RED; }, 10,
        "Test 7: Cam bien loi -> vao che do an toan su co");
    logTestMessage(7, "");

    std::cout << "\n====================================================\n";
    std::cout << "  Hoan thanh test: Kiem tra trong logs/simulation.log   \n";
    std::cout << "====================================================\n";
}


//nạp chồng << để in ra vehicleType; cần dùng đến trong mô phỏng tự chạy
std::ostream& operator<<(std::ostream& COUT, VehicleType type) {
    std::string vtype;
    switch (type) {
    case VehicleType::Sedan:
        vtype = "Sedan";
        break;
    case VehicleType::PublicTransitBus:
        vtype = "Public Vehicle";
        break;
    case VehicleType::EmergencyVehicle:
        vtype = "Emergency Vehicle";
        break;
    case VehicleType::Motorcycle:
        vtype = "Motorcycle";
        break;
    case VehicleType::Truck:
        vtype = "Truck";
        break;
    }
    COUT << vtype;
    return COUT;
}
//hàm chạy mô phỏng tự động
void runLiveSimulation() {
    // ------------------------------------------------------------------------
    // setup các con trỏ như phần test cố định ở trên
    // ------------------------------------------------------------------------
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
    //đặt chế độ timing tự động: thời gian cơ bản: 5s, thời gian thêm/xe: 2s, thời gian tối đa: 20s
    controller.setTimingStrategy(std::make_unique<ActuatedTimingStrategy>(5, 2, 20));

    // ------------------------------------------------------------------------
    // mô phỏng: tạo ra các biến số ngẫu nhiên và vòng lặp chạy
    // ------------------------------------------------------------------------

//5 dòng này dùng để tạo các biến ngẫu nhiên
    //dòng 1: dùng mt19937 (đây là một hàm tạo số ngẫu nhiên) mang tên "rng", nhận vào seed là random_device: một số ngẫu nhiên được máy sinh ra
    std::mt19937 rng(std::random_device{}());
    //dòng 2 - 5: std::uniform_int/double_distribution khởi tạo các số ngẫu nhiên trong khoảng cho trước
    //và nhận vào rng từ dòng 1 là máy tạo số ngẫu nhiên
    std::uniform_int_distribution<int> laneDist(0, 3);             //laneDist: chọn làn ngẫu nhiên (0 - 3 lần lượt là n, s, e, w)
    std::uniform_int_distribution<int> rollDist(1, 100);           //rollDist: giả lập % khả năng xảy ra 1 cái gì đây
    std::uniform_real_distribution<double> speedDist(8.0, 18.0);   //speedDist: tạo phương tiện một tốc độ ngẫu nhiên
    std::uniform_real_distribution<double> distDist(20.0, 90.0);   //distDist: cho phương tiện một khoảng cách ban đầu ngẫu nhiên

    std::cout << "\n====================================================\n";
    std::cout << "  MO PHONG GIAO THONG THOI GIAN THUC BAT DAU           \n";
    std::cout << "  Nhan ENTER de dung gia lap    \n";
    std::cout << "====================================================\n\n";

    int tick = 0;

/*
    note: ConsoleInput là header CHỈ dùng để dừng test chứ không liên quan đến thiết kế -> không có trong UML
*/
    ConsoleInput::start();
    
    while (!ConsoleInput::stop()) {
        ++tick;
        std::cout << "[Tick " << tick << "] ";

        //45% sinh ra 1 xe bất kì vào một làn ngẫu nhiên
        if (rollDist(rng) <= 45) {
            int laneIdx = laneDist(rng);
            Sensor* chosenSensor = sensors[laneIdx];
            int typeRoll = rollDist(rng);
            VehicleType vType = VehicleType::Sedan;
            double weight = 1.5;
            std::string typeName = "Sedan";
            if (typeRoll <= 5) { //5% sinh ra 1 xe khẩn cấp
                vType = VehicleType::EmergencyVehicle;
                weight = 3.5;
                typeName = "EMERGENCY";
            }
            else if (typeRoll <= 20) { //15% sinh ra 1 xe tải
                vType = VehicleType::Truck;
                weight = 18.0;
                typeName = "Truck";
            }
            else if (typeRoll <= 35) { //15% sinh ra xe buýt
                vType = VehicleType::PublicTransitBus;
                weight = 12.0;
                typeName = "Bus";
            }
            else if (typeRoll <= 55) { //20% sinh ra xe máy
                vType = VehicleType::Motorcycle;
                weight = 0.2;
                typeName = "Motorcycle";
            }
            VehicleTelemetry tel{ speedDist(rng), distDist(rng), weight };
            chosenSensor->addVehicleToLane(VehicleFactory::createVehicle(vType, tel));

            std::cout << "+ Them " << typeName << " vao " << chosenSensor->getLaneID() << " | ";
        }
        //15% kha nang sinh ra 1 nguoi di bo
        int pedLaneIdx = laneDist(rng);
        Sensor* pedSensor = sensors[pedLaneIdx];
        if (pedSensor->isPedestrianCrossing()) {
            pedSensor->completePedestrianCrossing();
            
            std::cout << "Nguoi qua duong da qua tai " << pedSensor->getLaneID() << " | ";
        }
        else if (pedSensor->hasPedestrianWaiting()) {
            pedSensor->startPedestrianCrossing();
            
            std::cout << "Nguoi qua duong dang qua tai " << pedSensor->getLaneID() << " | ";
        }
        else if (rollDist(rng) <= 15) {
            pedSensor->detectPedestrianWaiting();
           
            std::cout << "+ Nguoi qua duong dang doi tai " << pedSensor->getLaneID() << " | ";
        }
        //70% khả năng giải tán 1 xe từ làn không trống
        /*
            note: về mặt logic thì phải xét tốc độ và khoảng cách xe để tính số tick cần cho xe chạy qua
            tuy nhiên muốn làm vậy thì phải chỉnh sửa thêm bộ đếm vào các class xe tương đối phức tạp
            nên ở đây ta ngẫu nhiên dọn xe trên làn để tránh việc xe không tự giải tán
            tương tự như vậy đối với người đi bộ, đây coi như là sự đơn giản hóa để phục vụ mục đích kiểm thử
        */
        int clearIdx = laneDist(rng);
        if (sensors[clearIdx]->getCarCount() > 0 && rollDist(rng) <= 70) {
            auto clearedCarType = sensors[clearIdx]->getIncomingVehicles()[0]->getType();
            sensors[clearIdx]->processNextVehicle();
            
            std::cout << "- 1 xe " << clearedCarType << " da di qua tai " << sensors[clearIdx]->getLaneID() << " | ";
        }
        std::cout << "\n";
        
        controller.stepSimulationClock();
        //dừng 1 khoảng thời gian trước khi chạy tick tiếp theo (ngay tại đây là 100ms)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    ////ăn phím bấm khi người dùng dừng mô phỏng
    //(void)_getch();
    std::cout << "\n====================================================\n";
    std::cout << "  MO PHONG KET THUC BOI NGUOI DUNG TAI TICK: " << tick << "\n";
    std::cout << "  Lich su mo phong duoc luu tai logs/simulation.log      \n";
    std::cout << "====================================================\n";
}

int main() {
    //dòng này tạo folder logs nêu không có sẵn để tránh lỗi logger, thuộc header <filesystem>
    std::filesystem::create_directories("logs");

    int choice = 0;
    std::cout << "====================================================\n";
    std::cout << "  HE THONG DIEU KHIEN NGA TU THONG MINH        \n";
    std::cout << "====================================================\n";
    std::cout << "  [1] Chay cac bai test co san (1 - 7)  \n";
    std::cout << "  [2] Chay mo phong ngau nhien thoi gian thuc           \n";
    std::cout << "====================================================\n";
    std::cout << "Chon che do (1 hoac 2): ";
    std::cin >> choice;
    if (choice == 1) {
        runHardcodedTests();
    }
    else if (choice == 2) {
        std::cin.get();
        runLiveSimulation();
    }
    else {
        std::cout << "Lua chon khong hop le. Thoat chuong trinh.\n";
    }
    return 0;
}