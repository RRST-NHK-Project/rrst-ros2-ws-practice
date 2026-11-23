# serial_bridge 課題フィードバック（`practic_maho`）

対象：コミット `7118951`（2026年11月18日時点）

## 全体

サーボを 0° から 180° まで 10° ずつ、1秒ごとに動かすノードができています。「送信は 20Hz で続けながら、角度は 1 秒ごとに変える」と、**送る周期と値を変える周期を分けて考えられている**のがとても良いです。コミットメッセージも「サーボ角度制御」と中身が分かる形になっていて、前回から改善しています。

直したいのは、その2つの周期をスレッドとグローバル変数で一から作っている部分です。雛形の `teleop_tools/src/Serial_Bridge_Host.cpp` を使えば、20ms ごとの送信はすでにできているので、角度を変える数行を足すだけで同じ動きになります。

## 最優先：雛形を使って、スレッドとグローバル変数をなくす

### `serial_bridge_servo_practice/src/servo_practice.cpp`（L17-27, L38, L47-55）

- **良い点：** 送信ループ（L47-53）と角度の更新（L19-27）を別の処理に分けた発想は正しいです
- **改善：** `SLOT_arg1` を2つのスレッドから同時に読み書きしています。C++ では、同期なしに複数のスレッドから同じ変数を触ると**データ競合**になり、動作が保証されません（今は動いていても、最適化やタイミングでおかしくなることがあります）。雛形の送信タイマーの中で回数を数えれば、スレッドを使わずに済み、この心配がなくなります

現在のコード（抜粋、先頭の数字は行番号）：

```cpp
17 int SLOT_arg1 = 0; //サーボ角度
18 int cnt = 0;       //インクリメント用変数
19 void Slot_update(){
20   while (rclcpp::ok()){
22     std::this_thread::sleep_for(std::chrono::seconds(SLOT_changing_interval));
23     SLOT_arg1 = (cnt % 19) * 10;
24     cnt++;
26   }
27 }
38     std::thread t (Slot_update);
47     while (rclcpp::ok()){
49       msg.data[SLOT_servo1] = SLOT_arg1;
50       pub->publish(msg);
51       rate.sleep();
53     }
55     t.join();
```

改善案：雛形 `Serial_Bridge_Host.cpp` を自分のパッケージにコピーし、[雛形の使い方](雛形の使い方.md) の手順2で `PacketController` を使えるようにしてから、`publisher_timer_callback` を次のようにします。

```cpp
void publisher_timer_callback() {
    // 20ms × 50回 = 1秒ごとに10°進める（0〜180°）
    static int tick = 0;
    static int angle = 0;
    if (++tick >= 50) {
        tick = 0;
        angle = (angle >= 180) ? 0 : angle + 10;
    }
    ctrlPkt_.setServo(SERVO1, angle);

    std_msgs::msg::Int16MultiArray msg;
    msg.data = ctrlPkt_.toVector();
    publisher_->publish(msg);
}
```

今の `servo_practice.cpp` と同じく、角度は 0, 10, …, 180, 0, … と進みます。`CMakeLists.txt` と `package.xml` には、雛形が使う `common`・`rclcpp`・`std_msgs`・`sensor_msgs` を書きます（書き方は [雛形の使い方](雛形の使い方.md) の手順1）。

## ファイル別の改善案（細かい点）

雛形に置き換えれば消える部分もありますが、次に一から書くときのために挙げておきます。

| 場所 | 内容 | 直し方 |
| --- | --- | --- |
| L1-2 | `std::thread` と `std::this_thread` を使っているのに `<thread>` を include していません。`rclcpp.hpp` が間接的に読み込んでいるので今はビルドが通りますが、たまたまです | 使うものは自分で include する |
| L43 | `start_time` を作って使っていないので、`unused-but-set-variable` の警告が出ます | 消す |
| L13-16, L21 | ランダムな角度を試した跡のコメントが残っています | 使わないなら消す。試した記録は commit に残っています |
| L10-11, L17 | `SLOT_servo1`（定数）と `SLOT_arg1`（変数）が同じ `SLOT_` で始まり、区別がつきにくいです。`SLOT_changing_interval` も大文字と小文字が混ざっています | マクロは `SERVO_SLOT`・`STEP_INTERVAL_SEC` のように全部大文字、変数は `angle` のように小文字にする。`PacketController` を使えば `SERVO1` で書けます |
| L13 | 「0to90 in sg90」とあります。SG90 は可動範囲が約 180° のサーボで、ファームウェアは値 0〜270 をパルス幅 500〜2500µs に変換します（serial_bridge 講習 17 枚目）。そのため、値の数字と実際の角度は一致しません | 実際の角度を見ながら、使う範囲を決める |
| L19, L33 | 字下げが2スペースと4スペースで混ざっています | エディタの自動整形でそろえる |
| L59-63, `package.xml` L22-24 | ファイル末尾に空行が何行も残っています | 1行にする |
| `package.xml` L6 | `description` が `TODO` のままです | 1行で説明を書く |
| `CMakeLists.txt` L14-16 | 存在しない `include/` フォルダを指定しています（`ros2 pkg create` の雛形の名残） | 使わないなら消す |

## コード以外

- ブランチ名は `practic_maho` のままです。決まりは `practice/maho` の形です（`git branch -m` で変更できます）
- 前回指摘した `turtle_teleop/src/testfile` が残っています。`git rm` で消しましょう

## 次にやること

1. 雛形をコピーし、`PacketController` を使って、今と同じスイープができることを確かめる
2. 次は PSコンで角度を変えてみる。雛形には `joy` の受け取りがすでにあるので、[雛形の使い方](雛形の使い方.md) の例1のとおり数行で動きます
3. 余裕があれば、同じことを ros2can の仮想デバイスでも試す（`serial_tx_[ID]` のトピックはそのまま使えます）

## 確認方法について

コードは抜粋です。現在のコードと改善案を `rclcpp` の検証用スタブでコンパイル（`-Wall -Wextra -Wpedantic`）しました。現在のコードは L43 で警告が1つ出ます。改善案（雛形に4か所と上のタイマー処理を足したもの）は、雛形自体にある `unused parameter 'msg'` 以外の警告は出ず、角度が 1 秒ごとに 10, 20, …, 180, 0 と進むことを確かめました。実機・`colcon build` では確かめていないので、自分の環境でも動かして確かめてください。
