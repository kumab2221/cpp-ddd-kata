# C++ DDD Kata — Cycle 2「カフェの注文：支払い」

**前サイクルの `src/` をコピーして開始する。** Cycle 1 で作った注文（`Order`）はそのまま残し、横に「支払い」を足していく。
Cycle 1 のテストは `tests/regression_c1_*.cpp` として**毎回必ず**ビルドされる。新しいコードで古い機能を壊したら、そこで気づける。

```bash
# 例: Cycle 1 の作業フォルダが ../cycle1 にある場合
cp -r ../cycle1/src/. src/                 # Windows: robocopy ..\cycle1\src src /E
cmake -S . -B build -DSESSION=0 && cmake --build build && ./build/kata_tests   # 回帰テストだけ。全部緑なら準備完了
```

今サイクルは**1回あたり作るファイル1個・テスト3〜4個**に絞っている（Cycle 1 は6回とも8分を超えたため）。例外は S3 で、ポート（インタフェース）を写すファイルが1個増える。

## このサイクルの答え（最初に読む）

- **`Payment`（支払い）は `Order` とは別の集約にする。** 理由：注文の確定はお客さん、支払いの完了はレジ係が行うので、変わるタイミングと守るべきルールが違う。1回の操作で更新する集約は1つだけにすると、整合性の範囲が小さく保てる。
- **集約どうしは ID で参照する。** `Payment` は `Order` オブジェクトを持たず、`OrderId` だけを持つ。相手の中身が必要なら、イベントやユースケースで値を受け取る。
- **結果整合性**（あとから整合する設計）：注文を確定した瞬間に支払いを同じ処理で作るのではなく、`OrderPlaced` イベントを受けた側が「支払い待ち」を作る。確定と支払い待ち作成は別々の処理なので、その間はわずかに不整合な時間がある（それを許す設計）。
- **イベントは「同じものが2回届くかもしれない」前提で受ける。** 受け側は**冪等**（何回処理しても結果が同じ）にする。
- **イベントの種類は `std::variant` で閉じた集合にする。** 新しいイベントを足したら、`std::visit` している箇所がコンパイルエラーで漏れを教えてくれる。
- 既存の `OrderApplicationService` は**変更しない**。コールバック `PlacedHandler` に「バスに流す」関数を渡すだけで新しい経路に乗る（回帰テストもそのまま通る）。

## 10分の進め方（毎回同じ）

| 時間 | やること |
|---|---|
| 0–2分 | 該当セッションの節を読む（答えのシグネチャとルール） |
| 2–8分 | `src/` に書く |
| 8–10分 | ビルド→テスト→`git commit`。緑でなくても止める |

**打ち切りルール**：8分で緑にならなければ `reference/src/` の該当ファイルを見て**手で打ち直す**（コピペ禁止）。翌日はその差分から始める。

## ビルド

```bash
# 例: S3 まで有効にする（SESSION を毎回 +1 する。0 なら回帰テストだけ）
cmake -S . -B build -DSESSION=3
cmake --build build
./build/kata_tests            # Windows(MSVC): build\Debug\kata_tests.exe

# 答え合わせ: 模範解答に対して同じテストを回す
cmake -S . -B build-ref -DSESSION=6 -DUSE_REFERENCE=ON && cmake --build build-ref && ./build-ref/kata_tests

# 依存方向の検査（S6）
python tools/check_deps.py src
```

`src/main.cpp`（Cycle 1 の CLI）も毎回ビルドされる。C++20 / g++ 13・MSVC 2022 想定。

## レイヤ構成（★が今サイクルで増えるファイル）

```
src/
  domain/
    payment.hpp                ★ S1, S2  PaymentId / Payment / PaymentCompleted
    payment_repository.hpp     ★ S3      ポート
    domain_event.hpp           ★ S4      DomainEvent = std::variant<...>
  application/
    event_bus.hpp              ★ S5
    payment_application_service.hpp ★ S6
  infrastructure/
    in_memory_payment_repository.hpp ★ S3
  ui/ , main.cpp               （今サイクルは変更しない）
```

---

## S1 支払い集約 Payment

**DDDの答え**：`Payment` はエンティティで集約ルート。注文は `OrderId` で参照し、請求額は生成時に `Money` で受け取る（注文の中身は見に行かない）。不変条件は4つ。

1. 生成直後は `Pending`
2. 預かり金が請求額に足りなければ `DomainError`（ちょうどは OK）
3. 支払いは1回だけ（`Paid` 後は `DomainError`）
4. 失敗したら状態は一切変わらない

作るファイル：`domain/payment.hpp`（名前空間 `cafe::domain`）

```cpp
class PaymentId { explicit PaymentId(std::string); const std::string& value() const; /* 空なら DomainError, == は値比較 */ };

enum class PaymentStatus { Pending, Paid };

class Payment {
 public:
  Payment(PaymentId id, OrderId orderId, Money amount);   // Pending で生成
  const PaymentId& id() const; const OrderId& orderId() const;
  Money amount() const; PaymentStatus status() const;
  Money pay(Money tendered);                               // おつりを返す
  friend bool operator==(const Payment& a, const Payment& b);   // id だけで比較
};
```

ヒント：`Money` に引き算は無い。チェックを通った後なら `Money(tendered.yen() - amount_.yen())` で作れる。

## S2 支払い完了イベント

**DDDの答え**：「支払いが完了した」は事実なので `PaymentCompleted`（過去形）。`Order` と同じく、集約は**記録するだけ**で、発行はアプリ層が行う。イベントに入れる金額は預かり金ではなく**請求額**（おつりはレジの都合で、ドメインの事実ではない）。

変更するファイル：`domain/payment.hpp`

```cpp
struct PaymentCompleted { PaymentId paymentId; OrderId orderId; Money amount; };

// Payment に追加
std::vector<PaymentCompleted> pullEvents();   // 溜めたイベントを返して空にする
```

`pay()` が成功したときだけ1件記録する。

## S3 支払いリポジトリ

**DDDの答え**：リポジトリは集約単位なので `Payment` 用を別に作る。「1注文につき支払いは1件」なので、引き当ては **`OrderId` で行う**（`findByOrderId`）。ID の形式は `PAY-0001` から連番。`findByOrderId` は**コピー**を返す（Cycle 1 と同じ理由）。

作るファイル：`infrastructure/in_memory_payment_repository.hpp`（`cafe::infrastructure`）
写すファイル：`domain/payment_repository.hpp`（下のポートをそのまま書く。設計判断は済んでいるので悩まない）

```cpp
class PaymentRepository {                 // cafe::domain
 public:
  virtual ~PaymentRepository() = default;
  virtual PaymentId nextId() = 0;         // "PAY-0001", "PAY-0002", ...
  virtual void save(const Payment& payment) = 0;
  virtual std::optional<Payment> findByOrderId(const OrderId& orderId) const = 0;
};

class InMemoryPaymentRepository final : public domain::PaymentRepository { /* std::map<std::string, Payment>（キーは注文ID） */ };
```

## S4 イベントを std::variant にまとめる

**DDDの答え**：このコンテキストで起きるイベントは `OrderPlaced` と `PaymentCompleted` の2種類だけ。継承（基底クラス `Event` + 仮想関数）ではなく `std::variant` で**閉じた集合**として表す。種類を足したとき、`std::visit` の場所がすべてコンパイルエラーになり、対応漏れが起きない。

作るファイル：`domain/domain_event.hpp`

```cpp
using DomainEvent = std::variant<OrderPlaced, PaymentCompleted>;

std::string eventName(const DomainEvent& event);   // "OrderPlaced" / "PaymentCompleted"（std::visit で書く）
```

ヒント：C++20 の定番の書き方。

```cpp
template <class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
std::visit(Overloaded{ [](const OrderPlaced&) { ... }, [](const PaymentCompleted&) { ... } }, event);
```

ヘッダに関数本体を書くので `inline` を付ける。

## S5 イベントバス

**DDDの答え**：イベントを配るのはアプリ層の仕組み（ドメインではない）なので `application/` に置く。今回は**同期型**（`publish` の中で購読者を順に呼ぶ）。購読者は自分の型のイベントだけを受け取る。購読者を呼ぶ順番は購読した順。

作るファイル：`application/event_bus.hpp`（`cafe::application`）

```cpp
class EventBus {
 public:
  template <class E>
  void subscribe(std::function<void(const E&)> handler);
  void publish(const domain::DomainEvent& event) const;
 private:
  std::vector<std::function<void(const domain::DomainEvent&)>> handlers_;
};
```

ヒント：`subscribe` で「`DomainEvent` を受け取り、`std::get_if<E>` で中身が E のときだけ `handler` を呼ぶ」ラムダに包んで `handlers_` に入れる。

## S6 支払いユースケース

**DDDの答え**：手順は Cycle 1 の S5 と同じ「取得 → ドメインに委譲 → 保存 → イベント発行」。加えて、`OrderPlaced` を受けて支払い待ちを作る `onOrderPlaced` を持つ。これは**冪等**にする（その注文の支払いが既にあれば何もしない。`nextId()` も呼ばない）。
配線（`OrderPlaced` → バス → `onOrderPlaced`）はコンポジションルートの仕事。テストでは `Wiring` 構造体がその役をする。`main.cpp` への配線と CLI の `pay` コマンドは次サイクルで行う。

作るファイル：`application/payment_application_service.hpp`（`cafe::application`）

```cpp
class PaymentNotFound : public std::runtime_error { explicit PaymentNotFound(const std::string& orderId); };

struct PaymentSummary { std::string paymentId; std::string orderId; std::string status; long long amountYen; };  // status は "Pending" / "Paid"

class PaymentApplicationService {
 public:
  PaymentApplicationService(domain::PaymentRepository& repo, EventBus& bus);
  void           onOrderPlaced(const domain::OrderPlaced& e);                     // 支払い待ちを作る（冪等）
  long long      pay(const std::string& orderId, long long tenderedYen);         // おつり。保存してから PaymentCompleted を bus に発行
  PaymentSummary getByOrderId(const std::string& orderId) const;                 // 無ければ PaymentNotFound
};
```

完了条件：テスト緑 ＋ `python tools/check_deps.py src` が OK。

---

## 次のサイクル（同じプロダクトを育てる）

| Cycle | テーマ | 練習するDDD/設計要素 |
|---|---|---|
| 3 | 取消・返金と状態遷移 | 状態遷移の網羅、ポリシー（ドメインサービス）、仕様（Specification）パターン、例外から `std::expected` への置換。CLI に `pay` を追加し `main.cpp` で支払いを配線 |
| 4 | ファイル永続化リポジトリ | **インフラ差し替え**：domain/application を1行も変えずに CSV/JSON 実装へ。同じテストを両実装に流す（契約テスト） |
| 5 | Qt Widgets の UI | Presenter/ViewModel を application と UI の間に置き、CLI と Qt を並存させる |
| 6 | 別コンテキスト「在庫」 | 境界づけられたコンテキスト、腐敗防止層（ACL：外部モデルを自ドメインの言葉に翻訳する層） |
