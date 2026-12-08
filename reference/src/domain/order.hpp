#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "domain/domain_error.hpp"
#include "domain/money.hpp"
#include "domain/order_events.hpp"
#include "domain/order_id.hpp"
#include "domain/order_line.hpp"
#include "domain/quantity.hpp"

namespace cafe::domain {

enum class OrderStatus { Draft, Placed };

// 集約ルート。不変条件:
//  - Draft のときだけ明細を追加できる
//  - 同一商品は1明細に統合し、単価が違えば拒否する
//  - 明細は最大10行
//  - 空の注文は確定できない / 確定は1回だけ
class Order {
 public:
  static constexpr std::size_t kMaxLines = 10;

  explicit Order(OrderId id) : id_(std::move(id)) {}

  const OrderId& id() const noexcept { return id_; }
  OrderStatus status() const noexcept { return status_; }
  const std::vector<OrderLine>& lines() const noexcept { return lines_; }

  void addItem(const std::string& product, Money unitPrice, Quantity quantity) {
    if (status_ != OrderStatus::Draft) throw DomainError("cannot modify a placed order");

    auto it = std::find_if(lines_.begin(), lines_.end(),
                           [&](const OrderLine& l) { return l.product() == product; });
    if (it != lines_.end()) {
      if (!(it->unitPrice() == unitPrice)) throw DomainError("unit price differs for the same product");
      *it = it->withAdded(quantity);  // 例外なら代入前に抜けるので状態は壊れない
      return;
    }
    if (lines_.size() >= kMaxLines) throw DomainError("too many lines");
    lines_.emplace_back(product, unitPrice, quantity);
  }

  Money total() const {
    Money sum = Money::zero();
    for (const auto& l : lines_) sum = sum + l.subtotal();
    return sum;
  }

  void place() {
    if (status_ != OrderStatus::Draft) throw DomainError("order already placed");
    if (lines_.empty()) throw DomainError("cannot place an empty order");
    status_ = OrderStatus::Placed;
    events_.push_back(OrderPlaced{id_, total()});
  }

  // 溜まったイベントを取り出して空にする（発行はアプリ層の責務）
  std::vector<OrderPlaced> pullEvents() { return std::exchange(events_, {}); }

  // エンティティの同一性はIDのみで決まる
  friend bool operator==(const Order& a, const Order& b) { return a.id_ == b.id_; }

 private:
  OrderId id_;
  OrderStatus status_ = OrderStatus::Draft;
  std::vector<OrderLine> lines_;
  std::vector<OrderPlaced> events_;
};

}  // namespace cafe::domain
