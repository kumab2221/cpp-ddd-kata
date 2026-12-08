#pragma once
#include "domain/money.hpp"
#include "domain/order_id.hpp"

namespace cafe::domain {

// ドメインイベント: 過去形で命名する。「起きた事実」なので不変の値。
struct OrderPlaced {
  OrderId orderId;
  Money total;
};

}  // namespace cafe::domain
