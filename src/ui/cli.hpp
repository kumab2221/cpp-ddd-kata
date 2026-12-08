#pragma once
#include <exception>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>

#include "application/order_application_service.hpp"

namespace cafe::ui {

// UIアダプタ: 入力をユースケース呼び出しに変換し、結果を表示するだけ。
// domain:: を直接触らない（DTOと例外メッセージだけを見る）。
inline void runCli(std::istream& in, std::ostream& out, application::OrderApplicationService& app) {
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream args(line);
    std::string cmd;
    if (!(args >> cmd)) continue;
    if (cmd == "quit") break;

    try {
      if (cmd == "new") {
        out << "created " << app.createOrder() << "\n";
      } else if (cmd == "add") {
        std::string id, product;
        long long price = 0;
        int qty = 0;
        if (!(args >> id >> product >> price >> qty)) {
          out << "error: usage: add <id> <product> <price> <qty>\n";
          continue;
        }
        app.addItem(id, product, price, qty);
        out << "ok\n";
      } else if (cmd == "place") {
        std::string id;
        args >> id;
        app.placeOrder(id);
        out << "placed " << id << "\n";
      } else if (cmd == "show") {
        std::string id;
        args >> id;
        const auto s = app.getOrder(id);
        out << s.id << " " << s.status << " lines=" << s.lineCount << " total=" << s.totalYen << "\n";
      } else {
        out << "error: unknown command: " << cmd << "\n";
      }
    } catch (const std::exception& e) {
      out << "error: " << e.what() << "\n";
    }
  }
}

}  // namespace cafe::ui
