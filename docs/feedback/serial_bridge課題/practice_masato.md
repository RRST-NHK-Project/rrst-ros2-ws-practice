# serial_bridge 課題フィードバック（`practice/masato`）

対象：コミット `48fbf54`（2026年11月13日時点）

## 全体

コミットメッセージは「サーボモーター制御ノードの作成とデバッグ」ですが、**サーボのコードが GitHub に上がっていません**。`servo_example` は中身のファイルではなく「別リポジトリのこのコミット」という参照だけが登録された状態で、ほかの人（講師も含む）からはコードが見えません。今回はサーボのノードをレビューできなかったので、まずこれを直して push し直してください。

一方で、turtle 課題の `PS4_Turtle_Teleop_task4.cpp` では、前回のフィードバックを反映して `boost` の名前を変え、演算子のスペースや閉じ括弧の位置を直せています。指摘を読んで手を動かせているのは良いことです。

## 最優先：`servo_example` の中身を commit する

### 何が起きているか

`servo_example/` の中に `.git` フォルダがある（`ros2 pkg create` の後に `git init` した、またはどこかから `git clone` した）状態で、外側から `git add servo_example` すると、Git は中のファイルではなく「このフォルダは別のリポジトリで、そのコミットは `acf9c56`」という参照だけを記録します。しかも `.gitmodules` に登録がないので、サブモジュールとしても取得できません。GitHub 上では、クリックしても開けないフォルダとして表示されます。

### 直し方

自分のPCの `servo_example/` にファイルが残っていることを確かめてから、次を実行します。

```bash
cd ~/ros2_ws/src
ls servo_example                  # ファイルがあることを確認
git rm --cached servo_example     # 参照だけを Git から外す（ファイルは消えない）
rm -rf servo_example/.git         # 内側のリポジトリをやめる（中の履歴は消える）
git add servo_example
git commit -m "サーボ制御ノードを追加"
git push
```

`servo_example/.git` に残しておきたい履歴がある場合は、`rm -rf` の前にフォルダごと別の場所にコピーしておきましょう。push したら、GitHub のブラウザ画面で `servo_example/` を開き、`.cpp` が見えることを確かめてください。

上げ直す前に、雛形の `teleop_tools/src/Serial_Bridge_Host.cpp` と見比べてみてください。雛形をコピーすれば、PSコンの受け取りと 20ms ごとの送信はすでにできていて、`PacketController` を使えば `setServo(SERVO1, 角度)` の1行でサーボを動かせます（[雛形の使い方](雛形の使い方.md)）。

## ファイル別の改善案

### `turtle_teleop/src/PS4_Turtle_Teleop _task5.cpp`（L84, L88, L97, L99-106）

問題5（リセット）に挑戦した跡です。講習資料の解答例を貼った形ですが、このままではコンパイルできません（`CMakeLists.txt` は task4 を指しているので、今はビルドに影響しません）。

- **L100：** `reset_client_` をメンバ変数として宣言していないので、`'reset_client_' was not declared in this scope` のエラーになります
- **L99-101：** クライアントの作成（`create_client`）は、スライドのコメントどおり**コンストラクタ**に書きます。コールバックに書くと、`joy` が届くたびに作り直されます
- **L103-106：** 押した瞬間かどうかを確かめずに `/reset` を呼んでいるので、`joy` が届くたびに（1秒に何十回も）リセットされ続けます。問題4の ○ と同じ立ち上がり検出を使います
- **L88：** `LS_Y * DEADZONE_L` が前回の指摘のまま残っています（最大 0.10 m/s になる）
- **L84, L97：** `PS` と `scale` を作って使っていないので、警告が出ます
- **ファイル名：** `PS4_Turtle_Teleop _task5.cpp` の `Teleop` の後ろにスペースが入っています

改善案（問題5に関係する部分）：

```cpp
// コンストラクタ
reset_client_ = this->create_client<std_srvs::srv::Empty>("reset");

// コールバック
bool PS = msg->buttons[10];
static bool last_ps = false;
if (PS && !last_ps) {
    auto req = std::make_shared<std_srvs::srv::Empty::Request>();
    reset_client_->async_send_request(req);
}
last_ps = PS;

// メンバ変数
rclcpp::Client<std_srvs::srv::Empty>::SharedPtr reset_client_;
```

`CMakeLists.txt` と `package.xml` に `std_srvs` を足す手順は、turtle_teleop 講習資料の問題5の解答例のとおりです。

### `turtle_teleop/src/PS4_Turtle_Teleop_task4.cpp`

- **良い点：** `boost` → `slow` の名前の変更、`LS_Y * MAX_LINEAR` のスペース、閉じ括弧の位置がすべて直っています
- **改善：**
  - ファイル全体が「`{` を次の行に書く」形（Allman スタイル）に変わり、雛形の「`{` を同じ行に書く」形と違ってしまいました。前回のフィードバックで書いた「VS Code の既定のままだと括弧が改行される形式になる」状態です。`.vscode/settings.json` に `"C_Cpp.clang_format_fallbackStyle": "{ BasedOnStyle: LLVM, IndentWidth: 4, ColumnLimit: 0 }"` を入れてから、もう一度「ドキュメントのフォーマット」をかけると雛形の形に戻ります
  - `slow` は「遅い」という意味なので、`1.0`（通常の速さ）が入っているときに読み違えやすいです。速さの倍率なので `scale` のような名前がおすすめです

## コード以外

- `PS4_Turtle_Teleop.cpp.` や `PS4_Turtle_Teleop_task4 .cpp.backup` など、前回指摘したファイル名の問題はまだ残っています。今回の `_task5` のスペースも含めて整理しましょう
- 1コミットに「サーボ」と「turtle の整形」と「turtle の問題5」が入っています。内容ごとにコミットを分けると、あとで戻すのが楽になります

## 次にやること

1. `servo_example` の中身を commit し直して push し、GitHub 上でファイルが見えることを確かめる（雛形を使う形に書き直してからでも構いません）
2. 見えるようになったら、講師にもう一度レビューを依頼する
3. turtle の問題5は、上の改善案のとおり宣言・作成・立ち上がり検出の3か所を直す

## 確認方法について

`servo_example` は GitHub 上に中身がないため確認できていません。turtle のファイルは `rclcpp` の検証用スタブでコンパイル（`-Wall -Wextra -Wpedantic`）し、`_task5` で上のエラー1つと警告2つが出ることを確かめました。実機・`colcon build` では確かめていないので、自分の環境でも動かして確かめてください。
