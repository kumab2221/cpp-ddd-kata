// [回帰: Cycle 1] S4: ドメインイベント + リポジトリ(ポートとインメモリ実装)
#include "check.hpp"
#include "domain/order.hpp"
#include "domain/order_events.hpp"
#include "domain/order_repository.hpp"
#include "infrastructure/in_memory_order_repository.hpp"

using namespace cafe::domain;
using cafe::infrastructure::InMemoryOrderRepository;

TEST(c1_s4_place_records_order_placed_event) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(2));
  order.place();
  const auto events = order.pullEvents();
  CHECK(events.size() == 1);
  CHECK(events[0].orderId == OrderId("ORD-0001"));
  CHECK(events[0].total == Money(900));
}

TEST(c1_s4_pull_events_clears_buffer) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(1));
  order.place();
  (void)order.pullEvents();
  CHECK(order.pullEvents().empty());
}

TEST(c1_s4_no_event_when_place_fails) {
  Order order(OrderId("ORD-0001"));
  CHECK_THROWS_AS(order.place(), DomainError);
  CHECK(order.pullEvents().empty());
}

TEST(c1_s4_repository_next_id_is_unique) {
  InMemoryOrderRepository repo;
  const OrderId a = repo.nextId();
  const OrderId b = repo.nextId();
  CHECK(!(a == b));
  CHECK(a.value() == "ORD-0001");
}

TEST(c1_s4_repository_save_and_find) {
  InMemoryOrderRepository repo;
  OrderRepository& port = repo;  // ポート(抽象)経由で使えること
  Order order(port.nextId());
  order.addItem("coffee", Money(450), Quantity(1));
  port.save(order);

  const auto found = port.findById(order.id());
  CHECK(found.has_value());
  CHECK(found->total() == Money(450));
  CHECK(!port.findById(OrderId("ORD-9999")).has_value());
}

TEST(c1_s4_repository_returns_copy_not_alias) {
  InMemoryOrderRepository repo;
  Order order(repo.nextId());
  repo.save(order);
  auto loaded = repo.findById(order.id());
  loaded->addItem("coffee", Money(450), Quantity(1));  // save していない変更
  CHECK(repo.findById(order.id())->lines().empty());
}
