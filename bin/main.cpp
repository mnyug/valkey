#include <iostream>
#include <stdexcept>
#include <string>

#include "valkey/core/lexer.hpp"
#include "valkey/database/database.hpp"
#include "valkey/commands/command_registry.hpp"

static size_t ParseMaxMemory(const std::string& s) {
  size_t i = 0;
  size_t value = std::stoull(s, &i);
  std::string suffix = s.substr(i);

  if (suffix == "b"  || suffix == "B"  || suffix.empty()) { return value; }
  if (suffix == "kb" || suffix == "KB") { return value * 1024; }
  if (suffix == "mb" || suffix == "MB") { return value * 1024 * 1024; }
  if (suffix == "gb" || suffix == "GB") { return value * 1024 * 1024 * 1024; }

  throw std::invalid_argument("unknown suffix: " + suffix);
}

int main(int argc, char* argv[]) {
  DataBase db;
  CommandRegistry registry(db);
  Lexer lexer;

  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--maxmemory" && i + 1 < argc) {
      try {
        size_t limit = ParseMaxMemory(argv[++i]);
        db.ConfigSet("maxmemory", std::to_string(limit));
      } catch (...) {
        std::cerr << "invalid --maxmemory value\n";
        return 1;
      }
    }
  }

  std::string line;
  while (std::getline(std::cin, line)) {
    if (line.empty()) { continue; }
    Command cmd = lexer.ParseLine(line);
    if (cmd.com.empty()) { continue; }
    if (cmd.com == "EXIT") { break; }
    Result result = [&]() -> Result {
      try {
        return registry.DetectCommand(cmd);
      } catch (const std::exception& e) {
        return Result(true, std::string("(error) internal error: ") + e.what());
      } catch (...) {
        return Result(true, "(error) internal error");
      }
    }();
    if (result.is_error_) {
      std::cerr << result.message_ << "\n";
    } else {
      std::cout << result.message_ << "\n";
    }
  }

  return 0;
}
