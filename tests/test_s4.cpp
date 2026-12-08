// Cycle 2 S4: イベントを std::variant で1つの型 DomainEvent にまとめる
#include <string>
#include <variant>

#include "check.hpp"
#include "domain/domain_event.hpp"
#include "domain/money.hpp"
#include "domain/order_events.hpp"
#include "domain/order_id.hpp"
#include "domain/payment.hpp"

using namespace cafe::domain;

TEST(s4_domain_event_holds_either_event) {
  const DomainEvent a = OrderPlaced{OrderId("ORD-0001"), Money(900)};
  const DomainEvent b = PaymentCompleted{PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900)};
  CHECK(std::holds_alternative<OrderPlaced>(a));
  CHECK(std::holds_alternative<PaymentCompleted>(b));
  CHECK(std::variant_size_v<DomainEvent> == 2);
}

TEST(s4_event_name_uses_visit) {
  CHECK(eventName(OrderPlaced{OrderId("ORD-0001"), Money(900)}) == "OrderPlaced");
  CHECK(eventName(PaymentCompleted{PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900)}) ==
        "PaymentCompleted");
}

TEST(s4_get_if_extracts_only_matching_type) {
  const DomainEvent e = OrderPlaced{OrderId("ORD-0001"), Money(900)};
  const auto* placed = std::get_if<OrderPlaced>(&e);
  CHECK(placed != nullptr);
  CHECK(placed->total == Money(900));
  CHECK(std::get_if<PaymentCompleted>(&e) == nullptr);
}
