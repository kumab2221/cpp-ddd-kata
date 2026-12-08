// [回帰: Cycle 1] S6: UI アダプタ (CLI)。UIは application だけを知る。
#include <sstream>

#include "application/order_application_service.hpp"
#include "check.hpp"
#include "infrastructure/in_memory_order_repository.hpp"
#include "ui/cli.hpp"

using cafe::application::OrderApplicationService;
using cafe::infrastructure::InMemoryOrderRepository;

static std::string runScript(const std::string& script) {
  InMemoryOrderRepository repo;
  OrderApplicationService app(repo);
  std::istringstream in(script);
  std::ostringstream out;
  cafe::ui::runCli(in, out, app);
  return out.str();
}

TEST(c1_s6_happy_path) {
  const std::string out = runScript(
      "new\n"
      "add ORD-0001 coffee 450 2\n"
      "add ORD-0001 cake 500 1\n"
      "place ORD-0001\n"
      "show ORD-0001\n");
  CHECK(out ==
        "created ORD-0001\n"
        "ok\n"
        "ok\n"
        "placed ORD-0001\n"
        "ORD-0001 Placed lines=2 total=1400\n");
}

TEST(c1_s6_errors_are_reported_not_crashing) {
  const std::string out = runScript(
      "new\n"
      "place ORD-0001\n"
      "show ORD-9999\n"
      "add ORD-0001 coffee\n"
      "dance\n");
  std::istringstream lines(out);
  std::string line;
  int errors = 0;
  while (std::getline(lines, line))
    if (line.rfind("error: ", 0) == 0) ++errors;
  CHECK(errors == 4);
}

TEST(c1_s6_quit_stops_reading) {
  const std::string out = runScript("new\nquit\nnew\n");
  CHECK(out == "created ORD-0001\n");
}

TEST(c1_s6_blank_lines_are_ignored) {
  const std::string out = runScript("\n\nnew\n");
  CHECK(out == "created ORD-0001\n");
}
