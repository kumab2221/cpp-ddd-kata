// Cycle 2 S6: 支払いユースケース。OrderPlaced を受けて支払い待ちを作る（結果整合性）。
#include <string>
#include <vector>

#include "application/event_bus.hpp"
#include "application/order_application_service.hpp"
#include "application/payment_application_service.hpp"
#include "check.hpp"
#include "domain/domain_error.hpp"
#include "domain/order_events.hpp"
#include "domain/payment.hpp"
#include "infrastructure/in_memory_order_repository.hpp"
#include "infrastructure/in_memory_payment_repository.hpp"

using cafe::application::EventBus;
using cafe::application::OrderApplicationService;
using cafe::application::PaymentApplicationService;
using cafe::application::PaymentNotFound;
using cafe::domain::DomainError;
using cafe::domain::OrderPlaced;
using cafe::domain::PaymentCompleted;
using cafe::infrastructure::InMemoryOrderRepository;
using cafe::infrastructure::InMemoryPaymentRepository;

// テスト用のコンポジションルート（本番では main.cpp が同じ配線をする）
struct Wiring {
  InMemoryOrderRepository orderRepo;
  InMemoryPaymentRepository paymentRepo;
  EventBus bus;
  OrderApplicationService orders{orderRepo, [this](const OrderPlaced& e) { bus.publish(e); }};
  PaymentApplicationService payments{paymentRepo, bus};
  Wiring() {
    bus.subscribe<OrderPlaced>([this](const OrderPlaced& e) { payments.onOrderPlaced(e); });
  }
};

static std::string placeCoffeeOrder(Wiring& w) {
  const std::string id = w.orders.createOrder();
  w.orders.addItem(id, "coffee", 450, 2);
  w.orders.placeOrder(id);
  return id;
}

TEST(s6_order_placed_creates_pending_payment) {
  Wiring w;
  const std::string id = w.orders.createOrder();
  w.orders.addItem(id, "coffee", 450, 2);
  CHECK_THROWS_AS(w.payments.getByOrderId(id), PaymentNotFound);  // 確定前は支払いがまだ無い

  w.orders.placeOrder(id);
  const auto s = w.payments.getByOrderId(id);
  CHECK(s.paymentId == "PAY-0001");
  CHECK(s.orderId == id);
  CHECK(s.status == "Pending");
  CHECK(s.amountYen == 900);
}

TEST(s6_duplicate_order_placed_is_idempotent) {
  Wiring w;
  const std::string id = placeCoffeeOrder(w);
  w.bus.publish(OrderPlaced{cafe::domain::OrderId(id), cafe::domain::Money(900)});  // 同じ事実が2回届いた
  CHECK(w.payments.getByOrderId(id).paymentId == "PAY-0001");
  CHECK(w.paymentRepo.nextId().value() == "PAY-0002");  // 余分に採番していない
}

TEST(s6_pay_returns_change_and_publishes_after_save) {
  Wiring w;
  const std::string id = placeCoffeeOrder(w);
  std::vector<PaymentCompleted> published;
  std::string statusSeenByHandler;
  w.bus.subscribe<PaymentCompleted>([&](const PaymentCompleted& e) {
    published.push_back(e);
    statusSeenByHandler = w.payments.getByOrderId(e.orderId.value()).status;  // 保存済みであること
  });

  CHECK(w.payments.pay(id, 1000) == 100);
  CHECK(published.size() == 1);
  if (published.size() != 1) return;
  CHECK(published[0].amount.yen() == 900);
  CHECK(statusSeenByHandler == "Paid");
}

TEST(s6_failures_propagate_and_keep_pending) {
  Wiring w;
  const std::string id = placeCoffeeOrder(w);
  CHECK_THROWS_AS(w.payments.pay(id, 500), DomainError);
  CHECK(w.payments.getByOrderId(id).status == "Pending");
  CHECK_THROWS_AS(w.payments.pay("ORD-9999", 1000), PaymentNotFound);
}
