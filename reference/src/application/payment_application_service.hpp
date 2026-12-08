#pragma once
#include <stdexcept>
#include <string>
#include <utility>

#include "application/event_bus.hpp"
#include "domain/money.hpp"
#include "domain/order_events.hpp"
#include "domain/order_id.hpp"
#include "domain/payment.hpp"
#include "domain/payment_repository.hpp"

namespace cafe::application {

class PaymentNotFound : public std::runtime_error {
 public:
  explicit PaymentNotFound(const std::string& orderId)
      : std::runtime_error("payment not found for order: " + orderId) {}
};

struct PaymentSummary {
  std::string paymentId;
  std::string orderId;
  std::string status;  // "Pending" / "Paid"
  long long amountYen;
};

class PaymentApplicationService {
 public:
  PaymentApplicationService(domain::PaymentRepository& repo, EventBus& bus) : repo_(repo), bus_(bus) {}

  // OrderPlaced を受けて支払い待ちを作る。同じイベントが2回届いても1件だけ（冪等）。
  void onOrderPlaced(const domain::OrderPlaced& e) {
    if (repo_.findByOrderId(e.orderId)) return;
    domain::Payment payment(repo_.nextId(), e.orderId, e.total);
    repo_.save(payment);
  }

  // おつりを返す。保存してから PaymentCompleted を発行する。
  long long pay(const std::string& orderId, long long tenderedYen) {
    domain::Payment payment = load(orderId);
    const domain::Money change = payment.pay(domain::Money(tenderedYen));
    auto events = payment.pullEvents();
    repo_.save(payment);
    for (const auto& ev : events) bus_.publish(ev);
    return change.yen();
  }

  PaymentSummary getByOrderId(const std::string& orderId) const {
    const domain::Payment p = load(orderId);
    return PaymentSummary{p.id().value(), p.orderId().value(),
                          p.status() == domain::PaymentStatus::Paid ? "Paid" : "Pending", p.amount().yen()};
  }

 private:
  domain::Payment load(const std::string& orderId) const {
    auto found = repo_.findByOrderId(domain::OrderId(orderId));
    if (!found) throw PaymentNotFound(orderId);
    return std::move(*found);
  }

  domain::PaymentRepository& repo_;
  EventBus& bus_;
};

}  // namespace cafe::application
