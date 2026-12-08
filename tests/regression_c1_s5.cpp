// [回帰: Cycle 1] S5: アプリケーションサービス（ユースケース）
#include <string>
#include <vector>

#include "application/order_application_service.hpp"
#include "check.hpp"
#include "infrastructure/in_memory_order_repository.hpp"

using cafe::application::OrderApplicationService;
using cafe::application::OrderNotFound;
using cafe::domain::DomainError;
using cafe::domain::OrderPlaced;
using cafe::infrastructure::InMemoryOrderRepository;

TEST(c1_s5_create_add_place_flow) {
  InMemoryOrderRepository repo;
  OrderApplicationService app(repo);
  const std::string id = app.createOrder();
  app.addItem(id, "coffee", 450, 2);
  app.placeOrder(id);

  const auto s = app.getOrder(id);
  CHECK(s.id == id);
  CHECK(s.status == "Placed");
  CHECK(s.totalYen == 900);
  CHECK(s.lineCount == 1);
}

TEST(c1_s5_changes_are_persisted_via_repository) {
  InMemoryOrderRepository repo;
  OrderApplicationService app(repo);
  const std::string id = app.createOrder();
  app.addItem(id, "coffee", 450, 1);
  CHECK(repo.findById(cafe::domain::OrderId(id))->lines().size() == 1);
}

TEST(c1_s5_unknown_order_throws_not_found) {
  InMemoryOrderRepository repo;
  OrderApplicationService app(repo);
  CHECK_THROWS_AS(app.addItem("ORD-9999", "coffee", 450, 1), OrderNotFound);
  CHECK_THROWS_AS(app.getOrder("ORD-9999"), OrderNotFound);
}

TEST(c1_s5_domain_rule_violation_propagates) {
  InMemoryOrderRepository repo;
  OrderApplicationService app(repo);
  const std::string id = app.createOrder();
  CHECK_THROWS_AS(app.addItem(id, "coffee", -1, 1), DomainError);
  CHECK_THROWS_AS(app.placeOrder(id), DomainError);
}

TEST(c1_s5_placed_event_is_published_after_save) {
  InMemoryOrderRepository repo;
  std::vector<OrderPlaced> published;
  std::string statusSeenByHandler;
  OrderApplicationService* appPtr = nullptr;
  OrderApplicationService app(repo, [&](const OrderPlaced& e) {
    published.push_back(e);
    statusSeenByHandler = appPtr->getOrder(e.orderId.value()).status;  // 保存済みであること
  });
  appPtr = &app;

  const std::string id = app.createOrder();
  app.addItem(id, "coffee", 450, 2);
  app.placeOrder(id);

  CHECK(published.size() == 1);
  CHECK(published[0].total.yen() == 900);
  CHECK(statusSeenByHandler == "Placed");
}
