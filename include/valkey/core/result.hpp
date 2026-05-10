#pragma once

#include <optional>
#include <string>
#include <vector>

class Result {
public:
  bool is_error_ = false;
  std::string message_;
  Result(bool is_err, const std::string msg): is_error_(is_err), message_(msg) {}
  Result(bool is_err, const std::vector<std::string>& vec): is_error_(is_err) {
    for (size_t i = 0; i < vec.size(); ++i) {
      if (i > 0) { message_ += "\n"; }
      message_ += vec[i];
    }
  }

  template<typename T>
  Result(bool is_err, const std::vector<std::optional<T>>& vec) : is_error_(is_err) {
    for (size_t i = 0; i < vec.size(); ++i) {
      if (i > 0) { message_ += "\n"; }
      message_ += vec[i] ? vec[i]->ToString() : "nil";
    }
  }

  static Result Ok(const std::string& text) { return {false, text}; }

  static Result Error(const std::string& text) { return {true, text}; }
};