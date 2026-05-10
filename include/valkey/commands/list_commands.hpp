#pragma once

#include <cstddef>

#include "valkey/commands/icommand.hpp"
#include "valkey/core/parse.hpp"
#include "valkey/database/interfaces.hpp"


class ListCommand: public ICommand {
public:
  ListCommand(IListDatabase& db, size_t min_args_count)
      : db_(db), min_args_count_(min_args_count) {}

  Result Execute(const Command& command) override {
    if (command.args.size() < min_args_count_) {
      return Result(true, "(error) wrong number of arguments");
    } else if (auto err = CheckType(command.args[0]) ) { return *err; }

    return ExecuteImpl(command);
  }

protected:
  IListDatabase& db_;

  std::optional<Result> CheckOom() {
    if (db_.ExceedsLimit()) { return Result(true, "(error) OOM command not allowed when used memory > 'maxmemory'"); }
    return std::nullopt;
  }

  std::optional<Result> CheckType(const std::string& key) {
    if (db_.Exists(key) && !db_.IsList(key)) { return Result(true, "(error) wrongtype"); }
    return std::nullopt;
  }

  std::vector<std::string> GetValues(const Command& command) {
    std::vector<std::string> values;

    for (size_t i = 1; i < command.args.size(); ++i) {
      values.push_back(command.args[i]);
    }

    return values;
  }

private:
  size_t min_args_count_;

  virtual Result ExecuteImpl(const Command& command) = 0;
};

class RPushCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;

  RPushCommand(IListDatabase& db) : ListCommand(db, 2) {}

private:
  Result ExecuteImpl(const Command& command) override {
    if (auto err = CheckOom()) { return *err; }
    return Result(false, std::to_string(db_.RPush(command.args[0], GetValues(command))));
  }
};

class LPushCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;

  LPushCommand(IListDatabase& db) : ListCommand(db, 2) {}
private:
  Result ExecuteImpl(const Command& command) override {
    if (auto err = CheckOom()) { return *err; }
    return Result(false, std::to_string(db_.LPush(command.args[0], GetValues(command))));
  }
};

class RPopCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  RPopCommand(IListDatabase& db) : ListCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override {
    size_t cnt = 1;
    if (command.args.size() >= 2) {
      auto n = ParseUInt(command.args[1]);
      if (!n) { return Result(true, "(error) value is not an integer or out of range"); }
      cnt = static_cast<size_t>(*n);
    }
    return Result(false, db_.RPop(command.args[0], cnt));
  }
};

class LPopCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  LPopCommand(IListDatabase& db) : ListCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override {
    size_t cnt = 1;
    if (command.args.size() >= 2) {
      auto n = ParseUInt(command.args[1]);
      if (!n) { return Result(true, "(error) value is not an integer or out of range"); }
      cnt = static_cast<size_t>(*n);
    }
    return Result(false, db_.LPop(command.args[0], cnt));
  }
};

class LlenCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  LlenCommand(IListDatabase& db) : ListCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override {
    std::string key = command.args[0];
    return Result(false, std::to_string(db_.Llen(key)));
  }
};

class LRangeCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  LRangeCommand(IListDatabase& db) : ListCommand(db, 3) {}
private:
  Result ExecuteImpl(const Command& command) override {
    auto start = ParseInt(command.args[1]);
    auto stop  = ParseInt(command.args[2]);
    if (!start || !stop) { return Result(true, "(error) value is not an integer or out of range"); }
    return Result(false, db_.LRange(command.args[0], *start, *stop));
  }
};

class LIndexCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  LIndexCommand(IListDatabase& db) : ListCommand(db, 2) {}
private:
   Result ExecuteImpl(const Command& command) override {
    auto index = ParseInt(command.args[1]);
    if (!index) { return Result(true, "(error) value is not an integer or out of range"); }
    return Result(false, db_.LIndex(command.args[0], *index));
   }
};

class LSetCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  LSetCommand(IListDatabase& db) : ListCommand(db, 3) {}
private:
  Result ExecuteImpl(const Command& command) override {
    auto index = ParseInt(command.args[1]);
    if (!index) { return Result(true, "(error) value is not an integer or out of range"); }
    std::string value = command.args[2];

    bool f = db_.LSet(command.args[0], *index, value);

    if (!f) { return Result(true, "(error) ERR index out of range"); }

    return Result(false, "OK");
  }
};

class LInsertCommand : public ListCommand {
public:
  using DatabaseType = IListDatabase;
  LInsertCommand(IListDatabase& db) : ListCommand(db, 4) {}
private:
  Result ExecuteImpl(const Command& command) override {
    std::string key = command.args[0];
    std::string side = command.args[1];
    std::string pivot = command.args[2];
    std::string value = command.args[3];

    bool f = db_.LInsert(key, side, pivot, value);

    if (!f) { return Result(false, "-1"); }

    return Result(false, std::to_string(db_.Llen(key)));
  }
};
