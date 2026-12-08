#pragma once
#include <stdexcept>

namespace cafe::domain {

// ドメインルール違反。UI/アプリ層はこれを「ユーザー入力の誤り」として扱える。
class DomainError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

}  // namespace cafe::domain
