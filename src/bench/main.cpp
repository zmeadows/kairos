#include "perft.h"
#include "perft_extra.h"
#include "prelude.h"
#include "sliders_pext.h"

#include <array>
#include <chrono>
#include <string_view>
#include <vector>

namespace kairos::bench {

using kairos::engine::Game;
using kairos::engine::PerftStats;
using kairos::engine::U64;
using kairos::engine::game_from_fen;
using kairos::engine::perft;
using kairos::engine::to_stderr;
using kairos::engine::to_stdout;

struct PerftBenchCase {
  std::string_view name;
  std::string_view fen;
  U64              depth;
  U64              iterations;
};

[[nodiscard]] U64 total_nodes_traversed(const std::vector<PerftStats>& stats) noexcept
{
  U64 result = 0;

  for (const PerftStats& stat : stats) {
    if (stat.node_count == 0) {
      break;
    }

    result += stat.node_count;
  }

  return result;
}

[[nodiscard]] double perft_benchmark(const PerftBenchCase& bench_case)
{
  const auto maybe_game = game_from_fen(bench_case.fen);

  if (!maybe_game.has_value()) {
    to_stderr("{}: invalid FEN: {}\n", bench_case.name, bench_case.fen);
    return 0.0;
  }

  const Game& game = *maybe_game;

  double total_seconds = 0.0;
  U64    total_nodes   = 0;

  for (U64 i = 0; i < bench_case.iterations; ++i) {
    const auto start = std::chrono::steady_clock::now();
    const auto stats = perft(game, bench_case.depth);
    const auto stop  = std::chrono::steady_clock::now();

    total_nodes += total_nodes_traversed(stats);
    total_seconds += std::chrono::duration<double>(stop - start).count();
  }

  const double mnodes_per_second = total_seconds > 0.0 ? (static_cast<double>(total_nodes) / total_seconds) / 1e6 : 0.0;

  to_stdout("{}: {}\n", bench_case.name, bench_case.fen);
  to_stdout("\tDepth: {}\n", bench_case.depth);
  to_stdout("\tIterations: {}\n", bench_case.iterations);
  to_stdout("\tMNodes Traversed: {:.2f}\n", static_cast<double>(total_nodes) / 1e6);
  to_stdout("\tTotal Time: {:.2f} seconds\n", total_seconds);
  to_stdout("\tMNodes/sec: {:.2f}\n\n", mnodes_per_second);

  return mnodes_per_second;
}

} // namespace kairos::bench

int main()
{
  kairos::engine::init_pext_tables();

  if (!kairos::engine::pext_tables_initialized()) {
    kairos::engine::to_stderr("Failed to initialize PEXT slider tables.\n");
    return 1;
  }

  using kairos::bench::PerftBenchCase;

  constexpr std::array BENCHMARKS = {
    PerftBenchCase{
      .name       = "Starting Position",
      .fen        = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
      .depth      = 7,
      .iterations = 2,
    },
    PerftBenchCase{
      .name       = "Kiwipete",
      .fen        = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
      .depth      = 5,
      .iterations = 25,
    },
    PerftBenchCase{
      .name       = "RookPawnEndGame",
      .fen        = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
      .depth      = 7,
      .iterations = 14,
    },
    PerftBenchCase{
      .name       = "Position4",
      .fen        = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
      .depth      = 6,
      .iterations = 4,
    },
    PerftBenchCase{
      .name       = "BugCatcher",
      .fen        = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
      .depth      = 5,
      .iterations = 30,
    },
    PerftBenchCase{
      .name       = "StevenEdwards",
      .fen        = "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
      .depth      = 5,
      .iterations = 30,
    },
  };

  double total_mnodes_per_second = 0.0;

  for (const PerftBenchCase& bench_case : BENCHMARKS) {
    total_mnodes_per_second += kairos::bench::perft_benchmark(bench_case);
  }

  kairos::engine::to_stdout(
    "AVERAGE MNODES/SEC = {:.2f}\n", total_mnodes_per_second / static_cast<double>(BENCHMARKS.size()));

  return 0;
}
