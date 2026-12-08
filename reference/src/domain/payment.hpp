#pragma once
#include <string>
#include <utility>
#include <vector>

#include "domain/domain_error.hpp"
#include "domain/money.hpp"
#include "domain/order_id.hpp"

namespace cafe::domain {

class PaymentId {
 public:
  explicit PaymentId(std::string value) : value_(std::move(value)) {
    if (value_.empty()) throw DomainError("payment id must not be empty");
  }

  const std::string& value() const noexcept { return value_; }

  friend bool operator==(const PaymentId&, const PaymentId&) = default;

 private:
  std::string value_;
};

enum class PaymentStatus { Pending, Paid };

// ドメインイベント: 支払いが完了した（S2）
struct PaymentCompleted {
  PaymentId paymentId;
  OrderId orderId;
  Money amount;
};

// 支払い集約。Order とは別の集約で、Order を「持たず」OrderId で参照する。
// 不変条件:
//  - 生成直後は Pending
//  - 預かり金が請求額に足りなければ支払えない
//  - 支払いは1回だけ（Paid 後は DomainError）
//  - 失敗したら状態は一切変わらない
class Payment {
 public:
  Payment(PaymentId id, OrderId orderId, Money amount)
      : id_(std::move(id)), orderId_(std::move(orderId)), amount_(amount) {}

  const PaymentId& id() const noexcept { return id_; }
  const OrderId& orderId() const noexcept { return orderId_; }
  Money amount() const noexcept { return amount_; }
  PaymentStatus status() const noexcept { return status_; }

  // おつりを返す
  Money pay(Money tendered) {
    if (status_ != PaymentStatus::Pending) throw DomainError("payment already completed");
    if (tendered.yen() < amount_.yen()) throw DomainError("tendered amount is insufficient");
    status_ = PaymentStatus::Paid;
    events_.push_back(PaymentCompleted{id_, orderId_, amount_});
    return Money(tendered.yen() - amount_.yen());
  }

  std::vector<PaymentCompleted> pullEvents() { return std::exchange(events_, {}); }

  friend bool operator==(const Payment& a, const Payment& b) { return a.id_ == b.id_; }

 private:
  PaymentId id_;
  OrderId orderId_;
  Money amount_;
  PaymentStatus status_ = PaymentStatus::Pending;
  std::vector<PaymentCompleted> events_;
};

}  // namespace cafe::domain
