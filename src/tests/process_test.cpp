#include "process.h"

#include <doctest/doctest.h>

#include <csignal>
#include <string>
#include <string_view>
#include <vector>

namespace kairos::engine {

namespace {

std::vector<std::string> collect_stdout_lines(std::string_view command, ProcessResult& result)
{
  std::vector<std::string> lines;

  result = for_each_line_in_process_stdout(command, [&](const std::string_view line) {
    lines.emplace_back(line);
    return true;
  });

  return lines;
}

} // namespace

TEST_CASE("process reports success for a zero-exit command")
{
  ProcessResult result{};

  const std::vector<std::string> lines = collect_stdout_lines("true", result);

  CHECK(lines.empty());
  CHECK(result.started);
  CHECK(result.exited);
  CHECK(result.exit_code == 0);
  CHECK_FALSE(result.signaled);
  CHECK(result.terminating_signal == -1);
  CHECK_FALSE(result.stopped_by_callback);
  CHECK(result.success());
}

TEST_CASE("process decodes nonzero exit code")
{
  ProcessResult result{};

  const std::vector<std::string> lines =
    collect_stdout_lines("printf 'before\\n'; exit 17", result);

  REQUIRE(lines.size() == 1);
  CHECK(lines[0] == "before");
  CHECK(result.started);
  CHECK(result.exited);
  CHECK(result.exit_code == 17);
  CHECK_FALSE(result.signaled);
  CHECK(result.terminating_signal == -1);
  CHECK_FALSE(result.stopped_by_callback);
  CHECK_FALSE(result.success());
}

TEST_CASE("process splits multiple lines returned in one read buffer")
{
  ProcessResult result{};

  const std::vector<std::string> lines =
    collect_stdout_lines("printf 'alpha\\nbeta\\ngamma\\n'", result);

  REQUIRE(lines.size() == 3);
  CHECK(lines[0] == "alpha");
  CHECK(lines[1] == "beta");
  CHECK(lines[2] == "gamma");
  CHECK(result.success());
}

TEST_CASE("process preserves empty stdout lines")
{
  ProcessResult result{};

  const std::vector<std::string> lines =
    collect_stdout_lines("printf 'alpha\\n\\ngamma\\n'", result);

  REQUIRE(lines.size() == 3);
  CHECK(lines[0] == "alpha");
  CHECK(lines[1].empty());
  CHECK(lines[2] == "gamma");
  CHECK(result.success());
}

TEST_CASE("process strips carriage return before newline")
{
  ProcessResult result{};

  const std::vector<std::string> lines =
    collect_stdout_lines("printf 'alpha\\r\\nbeta\\r\\n'", result);

  REQUIRE(lines.size() == 2);
  CHECK(lines[0] == "alpha");
  CHECK(lines[1] == "beta");
  CHECK(result.success());
}

TEST_CASE("process delivers final unterminated line")
{
  ProcessResult result{};

  const std::vector<std::string> lines = collect_stdout_lines("printf 'unterminated'", result);

  REQUIRE(lines.size() == 1);
  CHECK(lines[0] == "unterminated");
  CHECK(result.success());
}

TEST_CASE("process handles lines longer than the internal read buffer")
{
  const std::string long_line(600, 'x');
  const std::string command = "printf '" + long_line + "\\n'";

  ProcessResult result{};

  const std::vector<std::string> lines = collect_stdout_lines(command, result);

  REQUIRE(lines.size() == 1);
  CHECK(lines[0] == long_line);
  CHECK(result.success());
}

TEST_CASE("process stops reading when callback returns false")
{
  std::vector<std::string> lines;

  const ProcessResult result = for_each_line_in_process_stdout(
    "printf 'first\\nsecond\\nthird\\n'", [&](const std::string_view line) {
      lines.emplace_back(line);
      return false;
    });

  REQUIRE(lines.size() == 1);
  CHECK(lines[0] == "first");
  CHECK(result.started);
  CHECK(result.stopped_by_callback);
}

TEST_CASE("process records callback stop on final unterminated line")
{
  std::vector<std::string> lines;

  const ProcessResult result =
    for_each_line_in_process_stdout("printf 'only'", [&](const std::string_view line) {
      lines.emplace_back(line);
      return false;
    });

  REQUIRE(lines.size() == 1);
  CHECK(lines[0] == "only");
  CHECK(result.started);
  CHECK(result.exited);
  CHECK(result.exit_code == 0);
  CHECK(result.stopped_by_callback);
}

#if !defined(_WIN32)
TEST_CASE("process decodes signal termination on Linux")
{
  ProcessResult result{};

  const std::vector<std::string> lines = collect_stdout_lines("kill -TERM $$ 2>/dev/null", result);

  CHECK(lines.empty());
  CHECK(result.started);
  CHECK_FALSE(result.exited);
  CHECK(result.exit_code == -1);
  CHECK(result.signaled);
  CHECK(result.terminating_signal == SIGTERM);
  CHECK_FALSE(result.stopped_by_callback);
  CHECK_FALSE(result.success());
}
#endif

} // namespace kairos::engine
