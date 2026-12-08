#pragma once
#include <functional>
#include <utility>
#include <variant>
#include <vector>

#include "domain/domain_event.hpp"

namespace cafe::application {

// 同期型のイベントバス。購読者は「自分の型」のイベントだけを受け取る。
// 内部では DomainEvent(variant) を受ける関数として保持し、型で振り分ける。
class EventBus {
 public:
  template <class E>
  void subscribe(std::function<void(const E&)> handler) {
    handlers_.push_back([h = std::move(handler)](const domain::DomainEvent& event) {
      if (const E* e = std::get_if<E>(&event)) h(*e);
    });
  }

  void publish(const domain::DomainEvent& event) const {
    for (const auto& h : handlers_) h(event);
  }

 private:
  std::vector<std::function<void(const domain::DomainEvent&)>> handlers_;
};

}  // namespace cafe::application
