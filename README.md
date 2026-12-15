# Traffic Intersection Simulation (ISO C++17)

Đồ án kết thúc học phần môn Lập trình hướng đối tượng (OOP) chủ đề 25. Mô phỏng đèn giao thông, xây dựng dựa trên mẫu thiết kế **State**, **Observer**, **Strategy** và **Factory**

---

## Kiến trúc hệ thống và Mẫu thiết kế

Hệ thống được chia thành các module độc lập thông qua giao diện chung (Common.hpp) và quản lý bộ nhớ an toàn bằng con trỏ thông minh (std::unique_ptr):
 * **Common & Core Interfaces (include/Common.hpp, ConsoleInput.hpp):** Định nghĩa các kiểu liệt kê (LightStateEnum, StrategyType, VehicleType), cấu trúc dữ liệu VehicleTelemetry, giao diện Observer (ISubject, IObserver), ngoại lệ tùy chỉnh (SensorFailureException, InvalidPhaseException) và tiện ích nhập liệu console.
 * **Signaling Infrastructure (include/signaling/, src/signaling/):** Áp dụng State Pattern (LightState → ConcreteLightStates) để quản lý chuyển đổi trạng thái đèn (RED, YELLOW, GREEN, FLASHING_YELLOW, FLASHING_RED, PEDESTRIAN_WALK,...) thông qua TrafficLight và đồng bộ theo từng pha (Phase).
 * **Sensing & Vehicle Inputs (include/sensing/, include/vehicle/, src/sensing/):** Áp dụng Factory Pattern (VehicleFactory khởi tạo SedanVehicle, BusVehicle, MotorcycleVehicle, TruckVehicle, EmergencyVehicle) kết hợp Observer Subject (Sensor) để theo dõi hàng đợi xe, trạng thái người đi bộ sang đường và tình trạng phần cứng cảm biến.
 * **Orchestration & Strategies (include/orchestration/, src/orchestration/):**
	 * **Controller:** Trung tâm điều phối (Observer Listener) thực thi thang ưu tiên 4 cấp độ (Fail-Safe → Xe ưu tiên → Chế độ đêm → Chu kỳ ngày).
	 * **TimingStrategy:** Áp dụng Strategy Pattern (FixedTimingStrategy, ActuatedTimingStrategy, PedestrianPriorityStrategy) tính toán thời gian đèn xanh linh hoạt theo lưu lượng xe.
	 * **DilemmaZoneProtectionStrategy:** Tính toán vật lý khoảng cách phanh để giữ đèn xanh khi xe chạy nhanh/tải trọng lớn rơi vào vùng lưỡng nan.
	 * **EmergencyPriorityHandler:** Chiếm quyền điều khiển khẩn cấp cho xe cứu thương/cứu hỏa và khôi phục pha cũ sau khi xe đi qua.
	 * **SimulationClock & MetricsLogger:** Quản lý đồng hồ mô phỏng 24h và xuất nhật ký sự kiện ra file logs/simulation.log.

## Cấu trúc thư mục của dự án

```text
├── .docs/
|   ├── architecture.png
|   ├── architecture.puml
├── include/
│   ├── Common.hpp
│   ├── ConsoleInput.hpp
│   ├── orchestration/
│   │   ├── Controller.hpp
│   │   ├── Intersection.hpp
│   │   ├── SafetyAndPriority.hpp
│   │   ├── SimulationUtils.hpp
│   │   └── TimingStrategy.hpp
│   ├── sensing/
│   │   └── Sensor.hpp
│   ├── signaling/
│   │   ├── ConcreteLightStates.hpp
│   │   ├── LightState.hpp
│   │   ├── Phase.hpp
│   │   └── TrafficLight.hpp
│   └── vehicle/
│       ├── BusVehicle.h
│       ├── EmergencyVehicle.h
│       ├── MotorcycleVehicle.h
│       ├── SedanVehicle.h
│       ├── TruckVehicle.h
│       ├── Vehicle.h
│       └── VehicleFactory.h
├── src/
│   ├── main.cpp
│   ├── orchestration/
│   │   ├── Controller.cpp
│   │   ├── Intersection.cpp
│   │   ├── SafetyAndPriority.cpp
│   │   ├── SimulationUtils.cpp
│   │   └── TimingStrategy.cpp
│   ├── sensing/
│   │   ├── BusVehicle.cpp
│   │   ├── EmergencyVehicle.cpp
│   │   ├── MotorcycleVehicle.cpp
│   │   ├── SedanVehicle.cpp
│   │   ├── Sensor.cpp
│   │   ├── TruckVehicle.cpp
│   │   ├── Vehicle.cpp
│   │   └── VehicleFactory.cpp
│   └── signaling/
│       ├── ConcreteLightStates.cpp
│       ├── Phase.cpp
│       └── TrafficLight.cpp
└── logs/
    └── simulation.log
```

## Hướng dẫn build và chạy bằng Bash (g++/clang++)

Yêu cầu môi trường
 * Trình biên dịch GCC (g++ 9+) hoặc Clang (clang++ 10+) hỗ trợ chuẩn ISO C++17 (-std=c++17)
 * Terminal Bash

Biên dịch với g++
 * Mở Terminal Bash tại thư mục gốc và chạy lệnh:
```bash
mkdir -p logs
g++ -std=c++17 -pthread -Wall -Wextra -Iinclude -Iinclude/orchestration -Iinclude/sensing -Iinclude/signaling -Iinclude/vehicle src/main.cpp src/orchestration/*.cpp src/sensing/*.cpp src/signaling/*.cpp -o TrafficLightSim.exe
```

Hoặc biên dịch với clang++
```bash
mkdir -p logs
clang++ -std=c++17 -pthread -Wall -Wextra -Iinclude -Iinclude/orchestration -Iinclude/sensing -Iinclude/signaling -Iinclude/vehicle src/main.cpp src/orchestration/*.cpp src/sensing/*.cpp src/signaling/*.cpp -o TrafficLightSim.exe
```

Chạy chương trình mô phỏng
```bash
./TrafficLightSim.exe
```

## Kiểm thử & Nhật ký chẩn đoán (Diagnostics)

Sau khi chạy chương trình, toàn bộ dữ liệu mô phỏng theo từng giây (Tick) và các cảnh báo lỗi phần cứng đều được tự động ghi vào file logs/simulation.log:
 * Chu kỳ đèn cố định & linh hoạt: Kiểm tra xoay vòng pha (Phase rotated) và tự động kéo dài đèn xanh khi mật độ xe tăng cao.
 * Bảo vệ vùng lưỡng nan (Dilemma Zone): Giữ đèn xanh khi xe tải hoặc xe tốc độ cao tiến sát vạch dừng.
 * Ưu tiên người đi bộ: Chờ người đi bộ qua hết vạch sang đường mới chuyển pha đèn.
 * Ưu tiên xe khẩn cấp: Mở luồng xanh ngay lập tức cho EmergencyVehicle và khôi phục pha trước đó sau khi xe thoát giao lộ.
 * Chế độ ban đêm & Fail-Safe: Tự động chuyển sang đèn vàng nhấp nháy vào ban đêm và khóa đèn đỏ nhấp nháy toàn giao lộ khi phát hiện cảm biến hỏng ([Fault #1]).

## Về nhóm làm đồ án

| **Thành viên** | **Module phụ trách** | **Phân vai** |
| :--- | :--- | :--- |
| **Phạm Tài Minh** - CNTT4 (https://github.com/oguri-cappu) | **Orchestration & Strategy** | **Phụ trách điều phối & tích hợp mã** |
| **Huỳnh Đình Phong** - CNTT3 (https://github.com/DinhPhong06) | **Sensing & Traffic Inputs** | **Phụ trách thiết kế & UML** |
| **Lê Văn Hải** - CNTT4 (https://github.com/hai07ghub) | **Signaling Infrastructure** | **Phụ trách lõi nghiệp vụ** |
