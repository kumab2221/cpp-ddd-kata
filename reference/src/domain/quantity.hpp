#pragma once
#include "domain/domain_error.hpp"

namespace cafe::domain {

// 値オブジェクト: 1..99 の範囲を「型」で保証する
class Quantity {
 public:
  static constexpr int kMin = 1;
  static constexpr int kMax = 99;

  explicit Quantity(int value) : value_(value) {
    if (value < kMin || value > kMax) throw DomainError("quantity must be between 1 and 99");
  }

  int value() const noexcept { return value_; }

  Quantity operator+(const Quantity& other) const { return Quantity(value_ + other.value_); }

  friend bool operator==(const Quantity&, const Quantity&) = default;

 private:
  int value_;
};

}  // namespace cafe::domain
