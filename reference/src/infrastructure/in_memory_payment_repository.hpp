#pragma once
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>

#include "domain/order_id.hpp"
#include "domain/payment.hpp"
#include "domain/payment_repository.hpp"

namespace cafe::infrastructure {

class InMemoryPaymentRepository final : public domain::PaymentRepository {
 public:
  domain::PaymentId nextId() override {
    std::ostringstream os;
    os << "PAY-" << std::setw(4) << std::setfill('0') << ++seq_;
    return domain::PaymentId(os.str());
  }

  // キーは注文ID（1注文1支払い）
  void save(const domain::Payment& payment) override {
    store_.insert_or_assign(payment.orderId().value(), payment);
  }

  std::optional<domain::Payment> findByOrderId(const domain::OrderId& orderId) const override {
    auto it = store_.find(orderId.value());
    if (it == store_.end()) return std::nullopt;
    return it->second;  // コピーを返す
  }

 private:
  int seq_ = 0;
  std::map<std::string, domain::Payment> store_;
};

}  // namespace cafe::infrastructure
