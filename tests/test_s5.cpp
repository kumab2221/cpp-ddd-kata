// Cycle 2 S5: 型で振り分ける同期イベントバス
#include <string>
#include <vector>

#include "application/event_bus.hpp"
#include "check.hpp"
#include "domain/domain_event.hpp"
#include "domain/money.hpp"
#include "domain/order_events.hpp"
#include "domain/order_id.hpp"
#include "domain/payment.hpp"

using cafe::application::EventBus;
using namespace cafe::domain;

TEST(s5_subscriber_receives_its_event_type) {
  EventBus bus;
  std::vector<long long> totals;
  bus.subscribe<OrderPlaced>([&](const OrderPlaced& e) { totals.push_back(e.total.yen()); });
  bus.publish(OrderPlaced{OrderId("ORD-0001"), Money(900)});
  CHECK(totals.size() == 1);
  if (totals.size() != 1) return;
  CHECK(totals[0] == 900);
}

TEST(s5_subscriber_ignores_other_event_types) {
  EventBus bus;
  int placedCount = 0;
  bus.subscribe<OrderPlaced>([&](const OrderPlaced&) { ++placedCount; });
  bus.publish(PaymentCompleted{PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900)});
  CHECK(placedCount == 0);
}

TEST(s5_multiple_subscribers_called_in_subscription_order) {
  EventBus bus;
  std::string log;
  bus.subscribe<OrderPlaced>([&](const OrderPlaced&) { log += "A"; });
  bus.subscribe<PaymentCompleted>([&](const PaymentCompleted&) { log += "x"; });
  bus.subscribe<OrderPlaced>([&](const OrderPlaced&) { log += "B"; });
  bus.publish(OrderPlaced{OrderId("ORD-0001"), Money(900)});
  CHECK(log == "AB");
}

TEST(s5_publish_without_subscribers_is_noop) {
  const EventBus bus;  // publish は const で呼べる
  bus.publish(OrderPlaced{OrderId("ORD-0001"), Money(900)});
  CHECK(true);
}
