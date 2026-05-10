#pragma once

#include <cstddef>

#include "valkey/commands/icommand.hpp"
#include "valkey/database/interfaces.hpp"


//impl logger
//impl class may be in logger which prove what type(for all type) and exists

class StringCommand : public ICommand {
public:
  StringCommand(IStringDatabase& db, size_t args_count)
      : db_(db), args_count_(args_count) {}

  Result Execute(const Command& command) override {
    if (command.args.size() != args_count_) {
      return Result(true, "(error) wrong number of arguments");
    } else if (auto err = CheckType(command.args[0]) ) { return *err; }

    return ExecuteImpl(command);
  }

protected:
  IStringDatabase& db_;

  std::optional<Result> CheckOom() {
    if (db_.ExceedsLimit()) { return Result(true, "(error) OOM command not allowed when used memory > 'maxmemory'"); }
    return std::nullopt;
  }

  std::optional<Result> CheckType(const std::string& key) {
    if (db_.Exists(key) && !db_.IsString(key)) { return Result(true, "(error) wrongtype"); }
    return std::nullopt;
  }   

private:
  size_t args_count_;

  virtual Result ExecuteImpl(const Command& command) = 0;
};

class GetCommand: public StringCommand {
public:
  using DatabaseType = IStringDatabase;
  GetCommand(IStringDatabase& db): StringCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override {
    auto val = db_.Get(command.args[0]);
    return Result(false, val.value_or("nil"));
  }
};

class SetCommand : public StringCommand {
public:
  using DatabaseType = IStringDatabase;
  SetCommand(IStringDatabase& db) : StringCommand(db, 2) {}
private:
  Result ExecuteImpl(const Command& command) override {
    if (auto err = CheckOom()) { return *err; }
    db_.Set(command.args[0], command.args[1]);
    return Result(false, "OK");
  }
};

class StrlenCommand : public StringCommand {
public:
  using DatabaseType = IStringDatabase;
  StrlenCommand(IStringDatabase& db) : StringCommand(db, 1) {}
private:
  Result ExecuteImpl(const Command& command) override {
    std::string key = command.args[0];

    return Result(false, std::to_string(db_.Strlen(key)));
  }
};

class AppendCommand : public StringCommand {
public:
  using DatabaseType = IStringDatabase;
  AppendCommand(IStringDatabase& db) : StringCommand(db, 2) {}
private:
  Result ExecuteImpl(const Command& command) override {
    if (auto err = CheckOom()) { return *err; }
    return Result(false, std::to_string(db_.Append(command.args[0], command.args[1])));
  }
};