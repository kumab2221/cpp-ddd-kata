#pragma once
#include <string>
#include <utility>

#include "domain/domain_error.hpp"
#include "domain/money.hpp"
#include "domain/quantity.hpp"

namespace cafe::domain {

// 明細は集約内部の値オブジェクト。外部から直接変更させない（Order経由のみ）。
class OrderLine {
 public:
  OrderLine(std::string product, Money unitPrice, Quantity quantity)
      : product_(std::move(product)), unitPrice_(unitPrice), quantity_(quantity) {
    if (product_.empty()) throw DomainError("product must not be empty");
  }

  const std::string& product() const noexcept { return product_; }
  Money unitPrice() const noexcept { return unitPrice_; }
  Quantity quantity() const noexcept { return quantity_; }
  Money subtotal() const { return unitPrice_.times(quantity_); }

  OrderLine withAdded(Quantity more) const { return OrderLine(product_, unitPrice_, quantity_ + more); }

  friend bool operator==(const OrderLine&, const OrderLine&) = default;

 private:
  std::string product_;
  Money unitPrice_;
  Quantity quantity_;
};

}  // namespace cafe::domain
