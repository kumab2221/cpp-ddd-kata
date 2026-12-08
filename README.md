# C++ DDD Kata — Cycle 1「カフェの注文」

1日10分 × 6回 = 1サイクル。DDD（ドメイン駆動設計）の**設計判断はこのREADMEに答えとして書いてある**。
悩むのはC++の書き方だけに限定し、「テストが緑になる」ことを1回の完了条件にする。

## 10分の進め方（毎回同じ）

| 時間 | やること |
|---|---|
| 0–2分 | 該当セッションの節を読む（答えのシグネチャとルール） |
| 2–8分 | `src/` に書く |
| 8–10分 | ビルド→テスト→`git commit`。緑でなくても止める |

**打ち切りルール**：8分で緑にならなければ `reference/src/` の該当ファイルを見て**手で打ち直す**（コピペ禁止）。翌日はその差分から始める。悩む時間を練習時間に入れないため。

## ビルド

```bash
# 例: S3 まで有効にする（SESSION を毎回 +1 する）
cmake -S . -B build -DSESSION=3
cmake --build build
./build/kata_tests            # Windows(MSVC): build\Debug\kata_tests.exe

# 答え合わせ: 模範解答に対して同じテストを回す
cmake -S . -B build-ref -DSESSION=6 -DUSE_REFERENCE=ON && cmake --build build-ref && ./build-ref/kata_tests

# 依存方向の検査（S6 以降）
python tools/check_deps.py src
```

ヘッダオンリー構成（`.hpp` のみ）なので、ファイルを作るたびに CMake を編集する必要はない。C++20 / g++ 13・MSVC 2022 想定。

## レイヤ構成（最初からクリーンアーキテクチャの形で置く）

```
src/
  domain/          ← 何にも依存しない（標準ライブラリのみ）
  application/     ← domain だけを知る
  infrastructure/  ← domain のポートを実装する
  ui/              ← application だけを知る（domain を直接 include しない）
  main.cpp         ← コンポジションルート：具象を組み立てる唯一の場所
```

依存は常に**内側（domain）へ**向かう。`tools/check_deps.py` が `#include` から機械的に検査する。

---

## S1 値オブジェクト：Money / Quantity

**DDDの答え**：金額と数量は「識別子を持たず、値が同じなら同じもの」なので値オブジェクト。範囲チェックをコンストラクタに閉じ込め、**不正な値が存在できない型**にする。演算は自分を書き換えず新しい値を返す。

作るファイル：`domain/domain_error.hpp`, `domain/quantity.hpp`, `domain/money.hpp`（名前空間 `cafe::domain`）

```cpp
class DomainError : public std::runtime_error { using std::runtime_error::runtime_error; };

class Quantity {            // 1..99、範囲外は DomainError
  explicit Quantity(int value);
  int value() const noexcept;
  Quantity operator+(const Quantity&) const;   // 結果が99超なら DomainError
  friend bool operator==(const Quantity&, const Quantity&) = default;
};

class Money {               // 円、非負、範囲外は DomainError
  explicit Money(long long yen);
  static Money zero();
  long long yen() const noexcept;
  Money operator+(const Money&) const;
  Money times(const Quantity&) const;
  friend bool operator==(const Money&, const Money&) = default;
};
```

## S2 識別子・明細・エンティティ

**DDDの答え**：`OrderId` も値オブジェクトにする（`std::string` の取り違えを型で防ぐ）。`OrderLine`（明細）は値オブジェクト。`Order` はエンティティで、**同一性はIDだけで決まる**（中身が違っても同じIDなら同じ注文）。

作るファイル：`domain/order_id.hpp`, `domain/order_line.hpp`, `domain/order.hpp`

```cpp
class OrderId { explicit OrderId(std::string); const std::string& value() const; /* 空なら DomainError, == は値比較 */ };

class OrderLine {           // product が空なら DomainError
  OrderLine(std::string product, Money unitPrice, Quantity quantity);
  const std::string& product() const; Money unitPrice() const; Quantity quantity() const;
  Money subtotal() const;
  OrderLine withAdded(Quantity more) const;    // 新しい明細を返す
};

enum class OrderStatus { Draft, Placed };

class Order {
  explicit Order(OrderId id);                  // 生成直後は Draft・明細なし
  const OrderId& id() const; OrderStatus status() const;
  const std::vector<OrderLine>& lines() const; // const参照で公開し、外から書き換えさせない
  void addItem(const std::string& product, Money unitPrice, Quantity quantity);
  Money total() const;
  friend bool operator==(const Order& a, const Order& b);   // id だけで比較
};
```

S2 の `addItem` は単純に末尾追加でよい（統合は S3）。

## S3 集約の不変条件

**DDDの答え**：`Order` が**集約ルート**。明細の整合性は Order だけが守る。不変条件は以下の5つ。

1. `Draft` のときだけ `addItem` できる（`Placed` 後は DomainError）
2. 同じ商品名は1明細に**統合**して数量を足す。単価が違えば DomainError
3. 明細は最大10行（`kMaxLines = 10`）
4. 空の注文は `place()` できない／`place()` は1回だけ
5. **失敗したら状態は一切変わらない**（統合で99超になっても元の数量のまま）

追加するメソッド：`void place();`（Draft → Placed）

ヒント：5 は「新しい値を作ってから代入する」順序にすれば自然に満たせる。`*it = it->withAdded(q);` は `withAdded` が例外を投げれば代入されない。

## S4 ドメインイベント + リポジトリ

**DDDの答え**：
- 「注文が確定した」はドメインで起きた**事実**なのでイベント `OrderPlaced`（過去形）。集約は**記録するだけ**で、発行はしない（発行はアプリ層の責務）。
- リポジトリの**インタフェース（ポート）は domain** に置き、実装は infrastructure。リポジトリは**集約単位**（OrderLine 単体のリポジトリは作らない）。
- `findById` は**コピー**を返す。保存しない変更は反映されない（本物のDBと同じ振る舞いにしておくと、後で差し替えても挙動が変わらない）。

作るファイル：`domain/order_events.hpp`, `domain/order_repository.hpp`, `infrastructure/in_memory_order_repository.hpp`

```cpp
struct OrderPlaced { OrderId orderId; Money total; };

// Order に追加
std::vector<OrderPlaced> pullEvents();   // 溜めたイベントを返して空にする（std::exchange が便利）

class OrderRepository {                  // cafe::domain
 public:
  virtual ~OrderRepository() = default;
  virtual OrderId nextId() = 0;          // "ORD-0001", "ORD-0002", ...
  virtual void save(const Order&) = 0;
  virtual std::optional<Order> findById(const OrderId&) const = 0;
};

class InMemoryOrderRepository final : public domain::OrderRepository { /* std::map<std::string, Order> */ };  // cafe::infrastructure
```

## S5 アプリケーションサービス（ユースケース）

**DDDの答え**：アプリ層は **「取得 → ドメインに委譲 → 保存 → イベント発行」** の手順だけを書く。`if` でビジネスルールを書きたくなったら、それはドメインに移すべきもの。境界では**プリミティブを受け取り、ここで値オブジェクトに変換**する。UIへはドメインオブジェクトではなく**DTO（データ転送用の単純な構造体）**を返す。

作るファイル：`application/order_application_service.hpp`（名前空間 `cafe::application`）

```cpp
class OrderNotFound : public std::runtime_error { explicit OrderNotFound(const std::string& id); };

struct OrderSummary { std::string id; std::string status; long long totalYen; std::size_t lineCount; };  // status は "Draft" / "Placed"

class OrderApplicationService {
 public:
  using PlacedHandler = std::function<void(const domain::OrderPlaced&)>;
  explicit OrderApplicationService(domain::OrderRepository& repo, PlacedHandler onPlaced = {});
  std::string  createOrder();
  void         addItem(const std::string& orderId, const std::string& product, long long unitPriceYen, int quantity);
  void         placeOrder(const std::string& orderId);   // 保存してからイベント発行
  OrderSummary getOrder(const std::string& orderId) const;
};
```

## S6 UIアダプタ（CLI）+ コンポジションルート

**DDDの答え（クリーンアーキテクチャ側）**：UIは入力を**ユースケース呼び出しに変換して結果を表示するだけ**。`domain/` を include しない。具象クラス（`InMemoryOrderRepository`）を `new`／生成してよいのは `main.cpp` だけ。

作るファイル：`ui/cli.hpp`, `main.cpp`

```cpp
namespace cafe::ui {
void runCli(std::istream& in, std::ostream& out, application::OrderApplicationService& app);
}
```

| 入力 | 出力 |
|---|---|
| `new` | `created ORD-0001` |
| `add <id> <product> <price> <qty>` | `ok` |
| `place <id>` | `placed <id>` |
| `show <id>` | `<id> <Draft|Placed> lines=<n> total=<yen>` |
| `quit` | （読み取り終了） |
| 例外・引数不足・未知コマンド | `error: ...` で1行出して継続 |
| 空行 | 無視 |

完了条件：テスト緑 ＋ `python tools/check_deps.py src` が OK。

---

## 次のサイクル（同じプロダクトを育てる）

| Cycle | テーマ | 練習するDDD/設計要素 |
|---|---|---|
| 2 | 支払い `Payment` を別集約で追加 | 集約間は**IDで参照**、`OrderPlaced` を受けて支払い待ちを作る（結果整合性）、イベントを `std::variant` 化するリファクタ |
| 3 | 取消・返金と状態遷移 | 状態遷移の網羅、ポリシー（ドメインサービス）、仕様（Specification）パターン |
| 4 | ファイル永続化リポジトリ | **インフラ差し替え**：domain/application を1行も変えずに CSV/JSON 実装へ。同じテストを両実装に流す（契約テスト） |
| 5 | Qt Widgets の UI | Presenter/ViewModel を application と UI の間に置き、CLI と Qt を並存させる |
| 6 | 別コンテキスト「在庫」 | 境界づけられたコンテキスト、腐敗防止層（ACL：外部モデルを自ドメインの言葉に翻訳する層） |

各サイクルの冒頭（S1の最初の2分）に、そのサイクルの「答え」を README に追記してから始める。
"# cpp-ddd-kata" 
