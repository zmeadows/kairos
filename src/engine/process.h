#pragma once

#include "compiler.h"

#include <array>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>

#if defined(_WIN32)
#  include <cstdio>
#else
#  include <sys/wait.h>
#endif

namespace kairos::engine {

namespace internal {

[[nodiscard]] KAIROS_FORCE_INLINE FILE* process_popen(const char* command) noexcept
{
#if defined(_WIN32)
  return _popen(command, "r");
#else
  return popen(command, "r");
#endif
}

[[nodiscard]] int process_pclose(FILE* pipe) noexcept
{
#if defined(_WIN32)
  return _pclose(pipe);
#else
  return pclose(pipe);
#endif
}

} // namespace internal

template <typename Callable>
[[nodiscard]] int for_each_line_in_process_stdout(std::string_view command, Callable&& callback)
{
  constexpr std::size_t BUFFER_SIZE = 256;

  // popen/_popen require a null-terminated command string.
  const std::string command_string{command};

  FILE* pipe = internal::process_popen(command_string.c_str());

  if (pipe == nullptr) {
    return -1;
  }

  std::array<char, BUFFER_SIZE> buffer{};
  std::string                   line;

  while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
    line += buffer.data();

    while (!line.empty() && line.back() == '\n') {
      line.pop_back();

      if (!line.empty() && line.back() == '\r') {
        line.pop_back();
      }

      const bool keep_going = std::invoke(callback, std::string_view{line});

      line.clear();

      if (!keep_going) {
        return internal::process_pclose(pipe);
      }
    }
  }

  if (!line.empty()) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }

    static_cast<void>(std::invoke(callback, std::string_view{line}));
  }

  return internal::process_pclose(pipe);
}

} // namespace kairos::engine
