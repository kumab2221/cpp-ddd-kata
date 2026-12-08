#pragma once
#include <optional>

#include "domain/order.hpp"
#include "domain/order_id.hpp"

namespace cafe::domain {

// リポジトリのインタフェース(ポート)はドメイン側に置く。
// 実装(アダプタ)は infrastructure 側。依存は infrastructure -> domain の一方向。
class OrderRepository {
 public:
  virtual ~OrderRepository() = default;
  virtual OrderId nextId() = 0;
  virtual void save(const Order& order) = 0;
  virtual std::optional<Order> findById(const OrderId& id) const = 0;
};

}  // namespace cafe::domain
