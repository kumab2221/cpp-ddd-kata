// [回帰: Cycle 1] S1: 値オブジェクト (Money, Quantity)
#include "check.hpp"
#include "domain/domain_error.hpp"
#include "domain/money.hpp"
#include "domain/quantity.hpp"

using namespace cafe::domain;

TEST(c1_s1_money_rejects_negative) {
  CHECK_THROWS_AS(Money(-1), DomainError);
  CHECK(Money(0).yen() == 0);
}

TEST(c1_s1_money_equality_is_by_value) {
  CHECK(Money(450) == Money(450));
  CHECK(!(Money(450) == Money(500)));
}

TEST(c1_s1_money_add_returns_new_value) {
  const Money a(450);
  const Money b(a + Money(50));
  CHECK(b.yen() == 500);
  CHECK(a.yen() == 450);  // 不変
}

TEST(c1_s1_money_zero) { CHECK(Money::zero() == Money(0)); }

TEST(c1_s1_quantity_range_1_to_99) {
  CHECK_THROWS_AS(Quantity(0), DomainError);
  CHECK_THROWS_AS(Quantity(100), DomainError);
  CHECK(Quantity(1).value() == 1);
  CHECK(Quantity(99).value() == 99);
}

TEST(c1_s1_quantity_add_respects_range) {
  CHECK((Quantity(2) + Quantity(3)) == Quantity(5));
  CHECK_THROWS_AS(Quantity(90) + Quantity(10), DomainError);
}

TEST(c1_s1_money_times_quantity) { CHECK(Money(450).times(Quantity(3)) == Money(1350)); }
