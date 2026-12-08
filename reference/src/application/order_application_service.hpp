#pragma once
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

#include "domain/money.hpp"
#include "domain/order.hpp"
#include "domain/order_events.hpp"
#include "domain/order_id.hpp"
#include "domain/order_repository.hpp"
#include "domain/quantity.hpp"

namespace cafe::application {

class OrderNotFound : public std::runtime_error {
 public:
  explicit OrderNotFound(const std::string& id) : std::runtime_error("order not found: " + id) {}
};

// 読み取り用DTO。UIにドメインオブジェクトを渡さない。
struct OrderSummary {
  std::string id;
  std::string status;
  long long totalYen;
  std::size_t lineCount;
};

// ユースケース層: 「取得 -> ドメインに委譲 -> 保存 -> イベント発行」だけを書く。
// ビジネスルールはここに書かない（書きたくなったらドメインへ移す合図）。
class OrderApplicationService {
 public:
  using PlacedHandler = std::function<void(const domain::OrderPlaced&)>;

  explicit OrderApplicationService(domain::OrderRepository& repo, PlacedHandler onPlaced = {})
      : repo_(repo), onPlaced_(std::move(onPlaced)) {}

  std::string createOrder() {
    domain::Order order(repo_.nextId());
    repo_.save(order);
    return order.id().value();
  }

  // 境界ではプリミティブを受け取り、ここで値オブジェクトに変換する
  void addItem(const std::string& orderId, const std::string& product, long long unitPriceYen, int quantity) {
    domain::Order order = load(orderId);
    order.addItem(product, domain::Money(unitPriceYen), domain::Quantity(quantity));
    repo_.save(order);
  }

  void placeOrder(const std::string& orderId) {
    domain::Order order = load(orderId);
    order.place();
    auto events = order.pullEvents();
    repo_.save(order);  // 保存してから発行する
    if (onPlaced_)
      for (const auto& e : events) onPlaced_(e);
  }

  OrderSummary getOrder(const std::string& orderId) const {
    const domain::Order order = load(orderId);
    return OrderSummary{order.id().value(),
                        order.status() == domain::OrderStatus::Placed ? "Placed" : "Draft",
                        order.total().yen(), order.lines().size()};
  }

 private:
  domain::Order load(const std::string& orderId) const {
    auto found = repo_.findById(domain::OrderId(orderId));
    if (!found) throw OrderNotFound(orderId);
    return std::move(*found);
  }

  domain::OrderRepository& repo_;
  PlacedHandler onPlaced_;
};

}  // namespace cafe::application
