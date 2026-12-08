// Cycle 2 S2: 支払い集約がドメインイベント PaymentCompleted を記録する
#include "check.hpp"
#include "domain/domain_error.hpp"
#include "domain/money.hpp"
#include "domain/order_id.hpp"
#include "domain/payment.hpp"

using namespace cafe::domain;

TEST(s2_pay_records_payment_completed) {
  Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  (void)p.pay(Money(1000));
  const auto events = p.pullEvents();
  CHECK(events.size() == 1);
  if (events.size() != 1) return;  // 以降の [0] アクセスで落ちないように
  CHECK(events[0].paymentId == PaymentId("PAY-0001"));
  CHECK(events[0].orderId == OrderId("ORD-0001"));
  CHECK(events[0].amount == Money(900));  // 預かり金ではなく請求額
}

TEST(s2_pull_events_clears_buffer) {
  Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  (void)p.pay(Money(900));
  (void)p.pullEvents();
  CHECK(p.pullEvents().empty());
}

TEST(s2_no_event_when_pay_fails) {
  Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  CHECK_THROWS_AS(p.pay(Money(100)), DomainError);
  CHECK(p.pullEvents().empty());
}
