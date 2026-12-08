// コンポジションルート: 具象クラスを組み立ててよい唯一の場所
#include <iostream>

#include "application/order_application_service.hpp"
#include "infrastructure/in_memory_order_repository.hpp"
#include "ui/cli.hpp"

int main() {
  cafe::infrastructure::InMemoryOrderRepository repo;
  cafe::application::OrderApplicationService app(repo, [](const cafe::domain::OrderPlaced& e) {
    std::cerr << "[event] OrderPlaced " << e.orderId.value() << " total=" << e.total.yen() << "\n";
  });
  std::cout << "commands: new | add <id> <product> <price> <qty> | place <id> | show <id> | quit\n";
  cafe::ui::runCli(std::cin, std::cout, app);
  return 0;
}
