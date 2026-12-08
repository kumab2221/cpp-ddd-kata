// Cycle 2 S3: 支払いリポジトリ（ポート + インメモリ実装）。注文IDで引き当てる。
#include "check.hpp"
#include "domain/money.hpp"
#include "domain/order_id.hpp"
#include "domain/payment.hpp"
#include "domain/payment_repository.hpp"
#include "infrastructure/in_memory_payment_repository.hpp"

using namespace cafe::domain;
using cafe::infrastructure::InMemoryPaymentRepository;

TEST(s3_next_id_is_unique_and_prefixed) {
  InMemoryPaymentRepository repo;
  const PaymentId a = repo.nextId();
  const PaymentId b = repo.nextId();
  CHECK(a.value() == "PAY-0001");
  CHECK(b.value() == "PAY-0002");
}

TEST(s3_save_and_find_by_order_id_via_port) {
  InMemoryPaymentRepository repo;
  PaymentRepository& port = repo;  // ポート経由で使えること
  port.save(Payment(port.nextId(), OrderId("ORD-0001"), Money(900)));

  const auto found = port.findByOrderId(OrderId("ORD-0001"));
  CHECK(found.has_value());
  CHECK(found->id() == PaymentId("PAY-0001"));
  CHECK(found->amount() == Money(900));
  CHECK(!port.findByOrderId(OrderId("ORD-9999")).has_value());
}

TEST(s3_find_returns_copy_not_alias) {
  InMemoryPaymentRepository repo;
  repo.save(Payment(repo.nextId(), OrderId("ORD-0001"), Money(900)));
  auto loaded = repo.findByOrderId(OrderId("ORD-0001"));
  (void)loaded->pay(Money(1000));  // save していない変更
  CHECK(repo.findByOrderId(OrderId("ORD-0001"))->status() == PaymentStatus::Pending);
}
