// Cycle 2 S1: 支払い集約 Payment（Order とは別の集約、OrderId で参照）
#include "check.hpp"
#include "domain/domain_error.hpp"
#include "domain/money.hpp"
#include "domain/order_id.hpp"
#include "domain/payment.hpp"

using namespace cafe::domain;

TEST(s1_payment_starts_pending_and_refers_order_by_id) {
  const Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  CHECK(p.status() == PaymentStatus::Pending);
  CHECK(p.orderId() == OrderId("ORD-0001"));
  CHECK(p.amount() == Money(900));
  CHECK_THROWS_AS(PaymentId(""), DomainError);
}

TEST(s1_pay_returns_change_and_becomes_paid) {
  Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  CHECK(p.pay(Money(1000)) == Money(100));
  CHECK(p.status() == PaymentStatus::Paid);
}

TEST(s1_insufficient_tender_is_rejected_and_state_unchanged) {
  Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  CHECK_THROWS_AS(p.pay(Money(899)), DomainError);
  CHECK(p.status() == PaymentStatus::Pending);
  CHECK(p.pay(Money(900)) == Money(0));  // ちょうどは OK
}

TEST(s1_cannot_pay_twice) {
  Payment p(PaymentId("PAY-0001"), OrderId("ORD-0001"), Money(900));
  (void)p.pay(Money(1000));
  CHECK_THROWS_AS(p.pay(Money(1000)), DomainError);
}
