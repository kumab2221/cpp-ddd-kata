// [回帰: Cycle 1] S2: 識別子・明細(値オブジェクト)・エンティティ(Order)の骨格
#include "check.hpp"
#include "domain/order.hpp"
#include "domain/order_id.hpp"
#include "domain/order_line.hpp"

using namespace cafe::domain;

TEST(c1_s2_order_id_must_not_be_empty) {
  CHECK_THROWS_AS(OrderId(""), DomainError);
  CHECK(OrderId("ORD-0001").value() == "ORD-0001");
}

TEST(c1_s2_order_line_subtotal) {
  const OrderLine line("coffee", Money(450), Quantity(2));
  CHECK(line.product() == "coffee");
  CHECK(line.subtotal() == Money(900));
}

TEST(c1_s2_order_line_rejects_empty_product) {
  CHECK_THROWS_AS(OrderLine("", Money(450), Quantity(1)), DomainError);
}

TEST(c1_s2_order_line_with_added_returns_new_line) {
  const OrderLine line("coffee", Money(450), Quantity(2));
  const OrderLine more = line.withAdded(Quantity(1));
  CHECK(more.quantity() == Quantity(3));
  CHECK(line.quantity() == Quantity(2));  // 元は不変
}

TEST(c1_s2_new_order_is_empty_draft) {
  const Order order(OrderId("ORD-0001"));
  CHECK(order.status() == OrderStatus::Draft);
  CHECK(order.lines().empty());
  CHECK(order.total() == Money::zero());
}

TEST(c1_s2_add_item_and_total) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(2));
  order.addItem("cake", Money(500), Quantity(1));
  CHECK(order.lines().size() == 2);
  CHECK(order.total() == Money(1400));
}

TEST(c1_s2_entity_equality_is_by_id) {
  Order a(OrderId("ORD-0001"));
  const Order b(OrderId("ORD-0001"));
  a.addItem("coffee", Money(450), Quantity(1));
  CHECK(a == b);  // 中身が違っても同一ID = 同一エンティティ
  CHECK(!(a == Order(OrderId("ORD-0002"))));
}
