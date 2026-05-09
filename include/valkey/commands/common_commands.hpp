#pragma once

#include <cstddef>

#include "valkey/commands/icommand.hpp"
#include "valkey/database/interfaces.hpp"

class CommonCommand : public ICommand {
public:
  CommonCommand(ICommonDatabase& db, size_t min_args_count)
      : db_(db), min_args_count_(min_args_count) {}

  Result Execute(const Command& command) override {
    if (command.args.size() < min_args_count_) {
      return Result(true, "(error) wrong number of arguments");
    }
    return ExecuteImpl(command);
  }

protected:
  ICommonDatabase& db_;

private:
  size_t min_args_count_;

  virtual Result ExecuteImpl(const Command& command) = 0;
};

class ExpireCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  ExpireCommand(ICommonDatabase& db) : CommonCommand(db, 2) {}

private:
  Result ExecuteImpl(const Command& command) override {
    long long seconds;
    try {
      seconds = std::stoll(command.args[1]);
    } catch (const std::invalid_argument&) {
      return Result(true, "(error) value is not an integer");
    }
    return Result(false, db_.Expire(command.args[0], seconds) ? "1" : "0");
  }
};

class TtlCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  TtlCommand(ICommonDatabase& db) : CommonCommand(db, 1) {}

private:
  Result ExecuteImpl(const Command& command) override {
    return Result(false, std::to_string(db_.Ttl(command.args[0])));
  }
};

class ConfigCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  ConfigCommand(ICommonDatabase& db) : CommonCommand(db, 2) {}

private:
  Result ExecuteImpl(const Command& command) override {
    const std::string& sub   = command.args[0];
    const std::string& param = command.args[1];

    if (sub == "GET") {
      std::string val = db_.ConfigGet(param);
      if (val.empty()) { return Result(true, "(error) unknown option '" + param + "'"); }
      return Result(false, param + "\n" + val);
    }

    if (sub == "SET") {
      if (command.args.size() < 3) { return Result(true, "(error) wrong number of arguments"); }
      try {
        db_.ConfigSet(param, command.args[2]);
      } catch (const std::invalid_argument&) {
        return Result(true, "(error) value is not an integer");
      }
      return Result(false, "OK");
    }

    return Result(true, "(error) unknown subcommand '" + sub + "'");
  }
};

class MemoryCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  MemoryCommand(ICommonDatabase& db) : CommonCommand(db, 2) {}

private:
  Result ExecuteImpl(const Command& command) override {
    if (command.args[0] != "USAGE") {
      return Result(true, "(error) unknown subcommand '" + command.args[0] + "'");
    }
    return Result(false, std::to_string(db_.MemoryUsage(command.args[1])));
  }
};

class DbSizeCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  DbSizeCommand(ICommonDatabase& db) : CommonCommand(db, 0) {}

private:
  Result ExecuteImpl(const Command&) override {
    return Result(false, std::to_string(db_.DbSize()));
  }
};

class FlushDbCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  FlushDbCommand(ICommonDatabase& db) : CommonCommand(db, 0) {}

private:
  Result ExecuteImpl(const Command&) override {
    db_.FlushDb();
    return Result(false, "OK");
  }
};

class KeysCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  KeysCommand(ICommonDatabase& db) : CommonCommand(db, 1) {}

private:
  Result ExecuteImpl(const Command& command) override {
    return Result(false, db_.Keys(command.args[0]));
  }
};

class ExistsCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  ExistsCommand(ICommonDatabase& db) : CommonCommand(db, 1) {}

private:
  Result ExecuteImpl(const Command& command) override {
    return Result(false, std::to_string(db_.Exists(command.args)));
  }
};

class DelCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  DelCommand(ICommonDatabase& db) : CommonCommand(db, 1) {}

private:
  Result ExecuteImpl(const Command& command) override {
    return Result(false, std::to_string(db_.Del(command.args)));
  }
};

class TypeCommand : public CommonCommand {
public:
  using DatabaseType = ICommonDatabase;

  TypeCommand(ICommonDatabase& db) : CommonCommand(db, 1) {}

private:
  Result ExecuteImpl(const Command& command) override {
    return Result(false, db_.Type(command.args[0]));
  }
};
