/*
serial_bridge のホスト側 最小テンプレート（クラスを使わない版）。
Publish に必要な最小限の骨組みだけを用意してあるので、
timer_callback 相当のループ内に自分の制御を書き足して使う。

servo1_example.cpp との違い:
- rclcpp::Node を継承せず make_shared で直接生成
- timer ではなく WallRate の while ループ
- subscribe しないので spin() も不要

注意:
- data は必ず 24 要素送ること。24 未満だと serial_bridge の tx_callback が
  無言で return するため、ログも出ずに何も起きない。
- index 0 はデバッグ用で未使用。SERVO1 は slot 9（マイコン側 Rx_16Data[9]）。
- ファームにシリアル途絶時のフェイルセーフは無く、最後に受信した指令を保持し
  続ける。終了時に初期値へ戻したい場合は自分で送ってから抜けること。
*/

#include "rclcpp/rclcpp.hpp"
#include <std_msgs/msg/int16_multi_array.hpp>

// 以下マイコンに合わせて設定
#define TX_DEVICE_ID 2   // firmware の config.hpp の DEVICE_ID

#define SLOT_NUM 24 // serial_bridge のスロット数（固定）

#define PUBLISH_RATE_HZ 20 // publish周期(Hz), 速くしすぎるとマイコンが処理しきれなくなるので注意

// スロット割り当て（使うものを追加していく）
#define SLOT_SERVO1 9 // SERVO1 の slot index

#define STEP_INTERVAL_SEC 5.0 // 角度を切り替える間隔[秒]


static const int kStepAngles[] = {0, 90, 180};
static const size_t kStepNum = sizeof(kStepAngles) / sizeof(kStepAngles[0]);

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);

    auto node = rclcpp::Node::make_shared("serial_bridge_example_servo1_min");
    auto pub = node->create_publisher<std_msgs::msg::Int16MultiArray>(
        "serial_tx_" + std::to_string(TX_DEVICE_ID), 10);

    // 送信スロット。常に24要素、使わないスロットは0のまま
    std_msgs::msg::Int16MultiArray msg;
    msg.data.resize(SLOT_NUM, 0);

    RCLCPP_INFO(node->get_logger(), "serial_tx_%d started (SERVO1 step every %.1f s).",
                TX_DEVICE_ID, STEP_INTERVAL_SEC);

    const rclcpp::Time start_time = node->now();
    size_t last_index = kStepNum; // 直前に送った角度の番号（初回は必ずログを出すため範囲外で初期化）

    rclcpp::WallRate rate(PUBLISH_RATE_HZ);
    while (rclcpp::ok()) {
        // ======================================================
        // ここに制御を書く
        // msg.data[SLOT_NUM] を更新しトピック発行

       
        const double t = (node->now() - start_time).seconds();
        const size_t index = static_cast<size_t>(t / STEP_INTERVAL_SEC) % kStepNum;

        msg.data[SLOT_SERVO1] = kStepAngles[index];

        // 角度が切り替わったときだけログを出す
        if (index != last_index) {
            RCLCPP_INFO(node->get_logger(), "SERVO1 = %d deg", kStepAngles[index]);
            last_index = index;
        }
        // ======================================================

        pub->publish(msg); // 角度が変わらない間も送り続ける
        rate.sleep();
    }

    rclcpp::shutdown();
    return 0;
}
