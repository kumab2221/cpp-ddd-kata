#pragma once
#include <string>
#include <utility>

#include "domain/domain_error.hpp"

namespace cafe::domain {

// 識別子も値オブジェクトにする（std::string の取り違えを型で防ぐ）
class OrderId {
 public:
  explicit OrderId(std::string value) : value_(std::move(value)) {
    if (value_.empty()) throw DomainError("order id must not be empty");
  }

  const std::string& value() const noexcept { return value_; }

  friend bool operator==(const OrderId&, const OrderId&) = default;

 private:
  std::string value_;
};

}  // namespace cafe::domain
