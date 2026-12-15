#pragma once

#include <atomic>
#include <iostream>
#include <string>
#include <thread>

/*
    note: header này chỉ để chạy test, không phải một phần của mẫu thiết kế nên không có trong uml
*/

//đặt tất cả các thành phần trong namespace để gọi tường minh hơn
namespace ConsoleInput {
    //std::atomic<bool> ở đây là một bool an toàn luồng: có luồng chính của chương trình và luồng phụ của file này truy cập vào nó
    //an toàn khỏi lỗi tranh chấp dữ liệu (race condition)
    inline std::atomic<bool> stopRequested{ false }; //inline cho phép biến này tồn tại trong file .hpp này mà không gây lỗi khi được #include trong nhiều file .cpp

    inline void start() {                   //inline vì lí do tương tự
        std::thread([]() {                  //tạo 1 thread chạy ngầm mới và cho nó một lambda
            std::string line;               //2 dòng tiếp khởi tạo string line và cho nó nhận vào input người dùng
            std::getline(std::cin, line);   //ở đây, luồng chính chỉ dừng khi nhận được input là ENTER
            stopRequested.store(true);      //khi nhận ENTER, luồng ngầm đặt stopRequested thành false, bool này sẽ được luồng chính dùng
            }).detach();                    //tách luồng phụ và luồng chính -> luồng phụ tự hủy không phụ thuộc luồng chính
    }

    inline bool stop() {
        return stopRequested.load(); //trả về stopRequested đến chỗ gọi (vòng while trong main.cpp) hay là về luồng chính
    }
}
