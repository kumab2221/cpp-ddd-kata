#pragma once
#include <string>
#include <variant>

#include "domain/order_events.hpp"
#include "domain/payment.hpp"

namespace cafe::domain {

// このコンテキストで起きうるイベントの「閉じた集合」。
// 種類を増やしたら std::visit している箇所がコンパイルエラーで教えてくれる。
using DomainEvent = std::variant<OrderPlaced, PaymentCompleted>;

namespace detail {
template <class... Ts>
struct Overloaded : Ts... {
  using Ts::operator()...;
};
}  // namespace detail

inline std::string eventName(const DomainEvent& event) {
  return std::visit(detail::Overloaded{
                        [](const OrderPlaced&) { return std::string("OrderPlaced"); },
                        [](const PaymentCompleted&) { return std::string("PaymentCompleted"); },
                    },
                    event);
}

}  // namespace cafe::domain
