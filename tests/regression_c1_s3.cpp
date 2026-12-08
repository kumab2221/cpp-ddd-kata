// [回帰: Cycle 1] S3: 集約の不変条件
#include "check.hpp"
#include "domain/order.hpp"

using namespace cafe::domain;

TEST(c1_s3_same_product_merges_quantity) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(1));
  order.addItem("coffee", Money(450), Quantity(2));
  CHECK(order.lines().size() == 1);
  CHECK(order.lines()[0].quantity() == Quantity(3));
}

TEST(c1_s3_same_product_with_different_price_is_rejected) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(1));
  CHECK_THROWS_AS(order.addItem("coffee", Money(500), Quantity(1)), DomainError);
}

TEST(c1_s3_merge_overflow_keeps_state_unchanged) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(90));
  CHECK_THROWS_AS(order.addItem("coffee", Money(450), Quantity(10)), DomainError);
  CHECK(order.lines()[0].quantity() == Quantity(90));  // 失敗時に状態が壊れない
}

TEST(c1_s3_max_10_lines) {
  Order order(OrderId("ORD-0001"));
  for (int i = 0; i < 10; ++i) order.addItem("item" + std::to_string(i), Money(100), Quantity(1));
  CHECK_THROWS_AS(order.addItem("item10", Money(100), Quantity(1)), DomainError);
  CHECK(order.lines().size() == 10);
}

TEST(c1_s3_cannot_place_empty_order) {
  Order order(OrderId("ORD-0001"));
  CHECK_THROWS_AS(order.place(), DomainError);
  CHECK(order.status() == OrderStatus::Draft);
}

TEST(c1_s3_place_moves_to_placed) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(1));
  order.place();
  CHECK(order.status() == OrderStatus::Placed);
}

TEST(c1_s3_placed_order_is_frozen) {
  Order order(OrderId("ORD-0001"));
  order.addItem("coffee", Money(450), Quantity(1));
  order.place();
  CHECK_THROWS_AS(order.addItem("cake", Money(500), Quantity(1)), DomainError);
  CHECK_THROWS_AS(order.place(), DomainError);
}
