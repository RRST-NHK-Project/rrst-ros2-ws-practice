// servo_practice.cpp
// Serial bridge 越しに SERVO1 を 0 → 90 → 180 度と順番に動かすノード
//
// ループは 2 つ
//   ① 角度を変えるループ … 5 秒ごとに「今の角度」を書き換える（別スレッド）
//   ② 送信ループ       … 0.05 秒ごとに、今の角度を配列の 9 番に入れて Publish し続ける
// 角度が変わらない間も ② が送り続けるので、信号が途切れない

#include <atomic>
#include <thread>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int16_multi_array.hpp"

using namespace std::chrono_literals;

std::atomic<int> angle{0};  // 今の角度（① が書き、② が読む）

// ① 角度を変えるループ
void change_loop()
{
    int angles[] = {0, 90, 180};
    int n = 0;
    while (rclcpp::ok()) {
        angle = angles[n];
        RCLCPP_INFO(rclcpp::get_logger("servo_practice"), "SERVO1 = %d", angles[n]);
        std::this_thread::sleep_for(5s);
        n = (n + 1) % 3;
    }
}

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = rclcpp::Node::make_shared("servo_practice");

    // 送り先のトピック（serial_tx_ の後ろはマイコンの ID に書き換える）
    auto pub = node->create_publisher<std_msgs::msg::Int16MultiArray>("serial_tx_2", 10);

    // 送る配列：24 個、はじめは全部 0
    std_msgs::msg::Int16MultiArray msg;
    msg.data.resize(24, 0);

    // ① を別のスレッドで動かす
    std::thread t(change_loop);

    // ② 送信ループ（20 回/秒）
    rclcpp::WallRate rate(20);
    while (rclcpp::ok()) {
        msg.data[9] = angle;  // 9 番 = SERVO1
        pub->publish(msg);
        rate.sleep();
    }

    t.join();
    rclcpp::shutdown();
    return 0;
}
