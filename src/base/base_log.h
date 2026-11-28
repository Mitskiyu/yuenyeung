#ifndef YUENYEUNG_BASE_LOG_H
#define YUENYEUNG_BASE_LOG_H

#include <cstdio>
#include <cstdlib>
#include <format>
#include <print>
#include <utility>

template <typename... Args>
[[noreturn]] inline void log_fatal(std::format_string<Args...> fmt,
                                   Args &&...args) {
  std::print(stderr, "error: ");
  std::println(stderr, fmt, std::forward<Args>(args)...);
  std::exit(1);
}

#endif
