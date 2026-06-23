#pragma once

#include "compiler.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <string_view>

#if defined(_WIN32)
#  include <cstdio>
#else
#  include <sys/wait.h>
#endif

namespace kairos::engine {

struct ProcessResult {
  bool started             = false;
  int  raw_status          = -1;
  bool exited              = false;
  int  exit_code           = -1;
  bool signaled            = false;
  int  terminating_signal  = -1;
  bool stopped_by_callback = false;

  [[nodiscard]] constexpr bool success() const noexcept
  {
    return started && exited && exit_code == 0;
  }
};

[[nodiscard]] KAIROS_FORCE_INLINE ProcessResult decode_process_status(
  const int raw_status, const bool started, const bool stopped_by_callback = false) noexcept
{
  ProcessResult result{};
  result.started             = started;
  result.raw_status          = raw_status;
  result.stopped_by_callback = stopped_by_callback;

  if (!result.started || raw_status == -1) {
    return result;
  }

#if defined(_WIN32)
  result.exited    = true;
  result.exit_code = raw_status;
#else
  if (WIFEXITED(raw_status)) {
    result.exited    = true;
    result.exit_code = WEXITSTATUS(raw_status);
  }
  else if (WIFSIGNALED(raw_status)) {
    result.signaled           = true;
    result.terminating_signal = WTERMSIG(raw_status);
  }
#endif

  return result;
}

namespace internal {

[[nodiscard]] KAIROS_FORCE_INLINE FILE* process_popen(const char* command) noexcept
{
#if defined(_WIN32)
  return _popen(command, "r");
#else
  return popen(command, "r");
#endif
}

[[nodiscard]] KAIROS_FORCE_INLINE int process_pclose(FILE* pipe) noexcept
{
#if defined(_WIN32)
  return _pclose(pipe);
#else
  return pclose(pipe);
#endif
}

template <typename Callable>
[[nodiscard]] bool dispatch_process_line(std::string& line, Callable&& callback)
{
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }

  return std::invoke(callback, std::string_view{line});
}

} // namespace internal

template <typename Callable>
[[nodiscard]] ProcessResult for_each_line_in_process_stdout(
  std::string_view command, Callable&& callback)
{
  constexpr std::size_t BUFFER_SIZE = 256;

  // popen/_popen require a null-terminated command string.
  const std::string command_string{command};

  FILE* pipe = internal::process_popen(command_string.c_str());

  if (pipe == nullptr) {
    return decode_process_status(-1, false);
  }

  std::array<char, BUFFER_SIZE> buffer{};
  std::string                   line;
  bool                          stopped_by_callback = false;

  while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
    const char* cursor = buffer.data();

    while (*cursor != '\0') {
      const char* newline = std::strchr(cursor, '\n');

      if (newline == nullptr) {
        line += cursor;
        break;
      }

      line.append(cursor, static_cast<std::size_t>(newline - cursor));

      if (!internal::dispatch_process_line(line, callback)) {
        stopped_by_callback = true;
        return decode_process_status(internal::process_pclose(pipe), true, stopped_by_callback);
      }

      line.clear();
      cursor = newline + 1;
    }
  }

  if (!line.empty()) {
    if (!internal::dispatch_process_line(line, callback)) {
      stopped_by_callback = true;
    }
  }

  return decode_process_status(internal::process_pclose(pipe), true, stopped_by_callback);
}

} // namespace kairos::engine
