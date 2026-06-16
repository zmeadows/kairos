#pragma once

#include <cstdio>
#include <format>
#include <print>
#include <utility>

#ifndef KAIROS_ENABLE_LOGGING
#  define KAIROS_ENABLE_LOGGING 1
#endif

namespace kairos::engine::log {

template <typename... Args>
void info(std::format_string<Args...> fmt, Args&&... args)
{
  std::print(stderr, "[info] ");
  std::println(stderr, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void warn(std::format_string<Args...> fmt, Args&&... args)
{
  std::print(stderr, "[warn] ");
  std::println(stderr, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void error(std::format_string<Args...> fmt, Args&&... args)
{
  std::print(stderr, "[error] ");
  std::println(stderr, fmt, std::forward<Args>(args)...);
}

} // namespace kairos::engine::log

#if KAIROS_ENABLE_LOGGING

#  define KAIROS_LOG_INFO(...)                                                                     \
    do {                                                                                           \
      ::kairos::engine::log::info(__VA_ARGS__);                                                    \
    } while (false)

#  define KAIROS_LOG_WARN(...)                                                                     \
    do {                                                                                           \
      ::kairos::engine::log::warn(__VA_ARGS__);                                                    \
    } while (false)

#  define KAIROS_LOG_ERROR(...)                                                                    \
    do {                                                                                           \
      ::kairos::engine::log::error(__VA_ARGS__);                                                   \
    } while (false)

#else

#  define KAIROS_LOG_INFO(...)                                                                     \
    do {                                                                                           \
    } while (false)

#  define KAIROS_LOG_WARN(...)                                                                     \
    do {                                                                                           \
    } while (false)

#  define KAIROS_LOG_ERROR(...)                                                                    \
    do {                                                                                           \
    } while (false)

#endif
