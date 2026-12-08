#pragma once
#include <optional>

#include "domain/order_id.hpp"
#include "domain/payment.hpp"

namespace cafe::domain {

// 支払い集約のポート。1注文につき支払いは1件なので、引き当ては OrderId で行う。
class PaymentRepository {
 public:
  virtual ~PaymentRepository() = default;
  virtual PaymentId nextId() = 0;  // "PAY-0001", "PAY-0002", ...
  virtual void save(const Payment& payment) = 0;
  virtual std::optional<Payment> findByOrderId(const OrderId& orderId) const = 0;
};

}  // namespace cafe::domain
