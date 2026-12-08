#pragma once
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>

#include "domain/order.hpp"
#include "domain/order_repository.hpp"

namespace cafe::infrastructure {

class InMemoryOrderRepository final : public domain::OrderRepository {
 public:
  domain::OrderId nextId() override {
    std::ostringstream os;
    os << "ORD-" << std::setw(4) << std::setfill('0') << ++seq_;
    return domain::OrderId(os.str());
  }

  void save(const domain::Order& order) override { store_.insert_or_assign(order.id().value(), order); }

  // コピーを返す: 呼び出し側の変更は save するまで反映されない（DBと同じ振る舞い）
  std::optional<domain::Order> findById(const domain::OrderId& id) const override {
    auto it = store_.find(id.value());
    if (it == store_.end()) return std::nullopt;
    return it->second;
  }

 private:
  int seq_ = 0;
  std::map<std::string, domain::Order> store_;
};

}  // namespace cafe::infrastructure
