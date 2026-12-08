#pragma once
#include "domain/domain_error.hpp"
#include "domain/quantity.hpp"

namespace cafe::domain {

// 値オブジェクト: 円・非負・不変。演算は新しい値を返す。
class Money {
 public:
  explicit Money(long long yen) : yen_(yen) {
    if (yen < 0) throw DomainError("money must be non-negative");
  }

  static Money zero() { return Money(0); }

  long long yen() const noexcept { return yen_; }

  Money operator+(const Money& other) const { return Money(yen_ + other.yen_); }
  Money times(const Quantity& q) const { return Money(yen_ * q.value()); }

  friend bool operator==(const Money&, const Money&) = default;

 private:
  long long yen_;
};

}  // namespace cafe::domain
