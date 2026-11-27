/*
serial_bridge のホスト側最小サンプルプログラム。
SERVO1 のみを STEP_INTERVAL_SEC ごとに次の角度へ切り替える。

serial_bridge は serial_tx_[DEVICE_ID] を Subscribe してマイコンへ中継するので、
こちらは同名トピックへ Int16MultiArray を Publish するだけでよい。

注意:
- data は必ず 24 要素送ること。24 未満だと serial_bridge の tx_callback が
  無言で return するため、ログも出ずに何も起きない。
- SERVO1 は slot 9（マイコン側 Rx_16Data[9]）。index 0 はデバッグ用で未使用。
- 接続中のマイコンは DEVICE_ID=2 (stm32_serial_bridge, MODE_FULL_IO)。
  SERVO1 は Rx_16Data[9] → ピン PA_0、可動範囲 0〜180deg、初期角 90deg。
- サーボを駆動するのは MODE_FULL_IO / MODE_IO / MODE_OUTPUT のファームのみ。
  esp32_serial_bridge (DEVICE_ID=3) は MODE_ROBOMAS_PLUS_IO で Servo_Output() が
  コメントアウトされているため動かない。
*/

#include <chrono>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include <std_msgs/msg/int16_multi_array.hpp>

// 以下マイコンに合わせて設定
#define TX_DEVICE_ID 2 // firmware の config.hpp の DEVICE_ID

#define PUBLISH_RATE_MS 50 // publish周期(ms), 短くしすぎるとマイコンが処理しきれなくなるので注意

#define SLOT_NUM 24  // serial_bridge のスロット数（固定）
#define SLOT_SERVO1 9 // SERVO1 の slot index

#define SERVO1_MIN_DEG 0   // firmware defs.hpp の SERVO1_MIN_DEG と揃える
#define SERVO1_MAX_DEG 180 // firmware defs.hpp の SERVO1_MAX_DEG と揃える

#define STEP_INTERVAL_SEC 5.0 // 角度を切り替える間隔[秒]

// 順番に切り替える角度[deg]。末尾まで行ったら先頭へ戻る
// SERVO1_MIN_DEG ~ SERVO1_MAX_DEG の範囲内にすること
static const int kStepAngles[] = {0, 90, 180};
static const size_t kStepNum = sizeof(kStepAngles) / sizeof(kStepAngles[0]);

class Servo1Example : public rclcpp::Node {
public:
    explicit Servo1Example(uint8_t tx_device_id)
        : Node("serial_bridge_example_servo1"),
          tx_device_id_(tx_device_id),
          tx_(SLOT_NUM, 0) {

        publisher_ = create_publisher<std_msgs::msg::Int16MultiArray>(
            "serial_tx_" + std::to_string(tx_device_id_), 10);

        timer_ = create_wall_timer(
            std::chrono::milliseconds(PUBLISH_RATE_MS),
            std::bind(&Servo1Example::timer_callback, this));

        start_time_ = now();

        // firmware側にシリアル途絶時のフェイルセーフは無く、最後に受信した指令を
        // 保持し続ける。ノード終了時はSERVO1を初期角へ戻す。
        rclcpp::on_shutdown([this]() { send_init_angle(); });

        RCLCPP_INFO(get_logger(), "serial_tx_%u started (SERVO1 step every %.1f s).",
                    static_cast<unsigned>(tx_device_id_), STEP_INTERVAL_SEC);
    }

private:
    void timer_callback() {
        const double t = (now() - start_time_).seconds();

        // 経過時間を STEP_INTERVAL_SEC で割って、今どの角度の番かを決める
        const size_t index = static_cast<size_t>(t / STEP_INTERVAL_SEC) % kStepNum;
        const int deg = kStepAngles[index];

        set_slot(SLOT_SERVO1, deg);
        publish(); // 角度が変わらない間も送り続ける（通信途絶の検知用）

        // 角度が切り替わったときだけログを出す
        if (index != last_index_) {
            RCLCPP_INFO(get_logger(), "SERVO1 = %d deg", deg);
            last_index_ = index;
        }
    }

    // SERVO1を初期角に戻して送信する
    void send_init_angle() {
        set_slot(SLOT_SERVO1, SERVO1_MIN_DEG);
        publish();
    }

    void set_slot(size_t index, int value) {
        if (index < tx_.size())
            tx_[index] = static_cast<int16_t>(value);
    }

    void publish() {
        std_msgs::msg::Int16MultiArray msg;
        msg.data = tx_; // 常に24要素
        publisher_->publish(msg);
    }

    uint8_t tx_device_id_;
    std::vector<int16_t> tx_;  // 送信スロット（24要素、未使用スロットは0のまま）
    size_t last_index_{kStepNum}; // 直前に送った角度の番号（初回は必ずログを出すため範囲外で初期化）

    rclcpp::Publisher<std_msgs::msg::Int16MultiArray>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Time start_time_;
};

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);

    auto node = std::make_shared<Servo1Example>(TX_DEVICE_ID);
    rclcpp::spin(node);

    rclcpp::shutdown();
    return 0;
}
