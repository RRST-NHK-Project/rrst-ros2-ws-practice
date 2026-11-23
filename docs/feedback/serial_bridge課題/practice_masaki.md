# serial_bridge 課題フィードバック（`practice/masaki`）

対象：コミット `786cbd6`（2026年11月13日時点）

## 全体

`serial_tx_1` にサーボの角度を送り、1秒ごとに 90° と 0° を往復させるノードができています。1行ごとに「何をしているか」をコメントで書いていて、読む人にとても親切です。コミットメッセージも「サーボモータ1sごとに回転 servo2は途中」と、何ができて何が途中かが分かる良い書き方です。

直したいのは送信のタイミングです。今のコードは `sleep` で待つため、**送信が1秒に1回しか起きていません**。雛形の `teleop_tools/src/Serial_Bridge_Host.cpp` を使えば、一定周期の送信はすでにできているので、角度を切り替える数行を足すだけで済みます。

## 最優先：雛形を使って、送信を一定周期にする

### `sarvo_pracctice/src/sarvo.cpp`（L10, L25-40）

- **良い点：** ID・スロット数・スロット番号を `#define` にまとめていて、どこを変えればよいかが分かりやすいです
- **改善：** L10 には「40Hzで送信」とありますが、実際は L30・L33 の `sleep_for(1000ms)` で待つので、送信は1秒に1回です。L25 の `rate` も作っただけで使われていません（L39 がコメントアウト）。実機のノードは「値が変わらなくても一定周期で送り続ける」のが基本で、雛形はそのように作ってあります

現在のコード（抜粋、先頭の数字は行番号）：

```cpp
25         rclcpp::WallRate rate(PUBLISH_RATE_HZ);
26         while(rclcpp::ok()){
29             msg.data[SLOT_SERVO1] = 90;  //サーボ1に90を送信 90degへ
30             std::this_thread::sleep_for(std::chrono::milliseconds(1000));
31             pub->publish(msg); //送信
32             msg.data[SLOT_SERVO1] = 0;   //サーボ1に0を送信 0degへ
33             std::this_thread::sleep_for(std::chrono::milliseconds(1000));
34             pub->publish(msg); //送信
38             //pub->publish(msg); //送信
39             //rate.sleep();
40         }
```

改善案：雛形 `Serial_Bridge_Host.cpp` を自分のパッケージにコピーし、[雛形の使い方](雛形の使い方.md) の手順2で `PacketController` を使えるようにしてから、20ms ごとに呼ばれる `publisher_timer_callback` を次のようにします。

```cpp
void publisher_timer_callback() {
    // 20ms × 50回 = 1秒ごとに 90° と 0° を切り替える
    static int tick = 0;
    static int angle = 90;
    if (++tick >= 50) {
        tick = 0;
        angle = (angle == 90) ? 0 : 90;
    }
    ctrlPkt_.setServo(SERVO1, angle);

    std_msgs::msg::Int16MultiArray msg;
    msg.data = ctrlPkt_.toVector();
    publisher_->publish(msg);
}
```

送信は 20ms（50Hz）ごとに続き、角度だけが 1 秒ごとに切り替わります。`CMakeLists.txt` と `package.xml` には、雛形が使う `common`・`rclcpp`・`std_msgs`・`sensor_msgs` を書きます（書き方は [雛形の使い方](雛形の使い方.md) の手順1）。

## `servo2.cpp` について

### `sarvo_pracctice/src/servo2.cpp`（L1, L5, L9）

途中とのことなので、続きを書くときのポイントです。今の中身は serial_bridge 講習の「自作ノードから使う」のスライドを貼った状態で、クラスの外に `pub_ = ...` が書かれているなど、このままではコンパイルできません（`CMakeLists.txt` に入っていないので、今はビルドに影響しません）。スライドのコードは雛形の一部を抜き出したものなので、雛形をコピーして使うのが近道です。

- **L1：** `/home/kobatake-ubuntu/...` という自分のPCのフルパスで include しています。ほかの人のPCや GitHub Actions ではファイルが見つかりません。`#include "common/PacketController.hpp"` と書き、`common` パッケージへの依存を追加すれば、どのPCでもビルドできます
- **L5：** トピックが `serial_tx_3` になっています（スライドの例の ID のまま）。`sarvo.cpp` と同じマイコン（ID 1）に送るなら `serial_tx_1` です。雛形なら `TX_DEVICE_ID` を変えるだけです
- **全体：** 上の改善案の `publisher_timer_callback` に `ctrlPkt_.setServo(SERVO2, ...);` を1行足せば、SERVO2 も同じノードから動かせます。ファイルを分ける必要はありません

## ファイル別の改善案（細かい点）

| 場所 | 内容 | 直し方 |
| --- | --- | --- |
| パッケージ名 | `sarvo_pracctice` は `servo_practice` のつづり違いです。パッケージ名は後から変えるほど直す場所が増えます | 今のうちにフォルダ名・`CMakeLists.txt` の `project()`・`package.xml` の `<name>` をそろえて直す |
| L17 | ノード名 `serial_bride_example_servo_min` は `bridge` のつづり違いで、サンプルの名前のままです | 役割が分かる名前にする（雛形なら `hardware_control_1` のように ID 付きで自動で付きます） |
| L24 | ログが `seria_tx_%d` になっています | `serial_tx_%d` |
| L21-40 | 字下げが1段深くなっています | エディタの自動整形でそろえる |
| L18, L24 | `node -> create_publisher`、`node ->get_logger` と、`->` の前後にスペースがあります | `node->create_publisher` |
| `package.xml` L6-7 | maintainer が `Your Name`・`your_email@example.com`、ライセンスが `Apache-2.0` です | 自分の名前に直し、ライセンスはリポジトリに合わせて `MIT` にする |

## コード以外

- 前回の turtle 課題の改善（1ファイルにまとめる、`.backup` を消す）はまだ手つかずのようです。余裕があるときに片付けましょう

## 次にやること

1. 雛形をコピーし、`PacketController` を使って、今と同じ往復ができることを確かめる。`ros2 topic hz /serial_tx_1` で約 50Hz になっていれば一定周期で送れています
2. パッケージ名とノード名のつづりを直す
3. `servo2.cpp` の内容は雛形のほうにまとめ、SERVO2 も動かす
4. 次は PSコンで角度を変えてみる。雛形には `joy` の受け取りがすでにあるので、[雛形の使い方](雛形の使い方.md) の例1のとおり数行で動きます

## 確認方法について

コードは抜粋です。現在のコードと改善案を `rclcpp` の検証用スタブでコンパイル（`-Wall -Wextra -Wpedantic`）しました。現在のコードは警告が出ません。改善案（雛形に4か所と上のタイマー処理を足したもの）は、雛形自体にある `unused parameter 'msg'` 以外の警告は出ず、角度が 1 秒ごとに 90 と 0 で切り替わることを確かめました。`servo2.cpp` は自分のPCのフルパスを include しているため、検証環境ではコンパイルできませんでした。実機・`colcon build` では確かめていないので、自分の環境でも動かして確かめてください。
