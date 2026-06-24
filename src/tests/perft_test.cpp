#include "perft.h"

#include <doctest/doctest.h>

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace kairos::engine {
namespace {

struct PerftCase {
  std::string_view name;
  std::string_view fen;
  std::vector<U64> expected_nodes_by_depth;
};

void check_perft_case(const PerftCase& test_case)
{
  CAPTURE(test_case.name);
  CAPTURE(test_case.fen);

  const std::vector<PerftStats> stats = perft(test_case.fen, test_case.expected_nodes_by_depth.size());
  REQUIRE(stats.size() == test_case.expected_nodes_by_depth.size());

  for (std::size_t idx = 0; idx < test_case.expected_nodes_by_depth.size(); ++idx) {
    CAPTURE(idx + 1);
    CHECK(stats[idx].node_count == test_case.expected_nodes_by_depth[idx]);
  }
}

} // namespace

TEST_CASE("perft handles depth zero and invalid FEN without recursing")
{
  CHECK(perft("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 0).empty());
  CHECK(perft("not a fen", 3).empty());
  CHECK(perft_divide("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 0).empty());
}

TEST_CASE("perft matches standard CPW node counts at modest unit-test depths")
{
  const std::array cases = {
    PerftCase{
      .name                    = "starting position",
      .fen                     = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
      .expected_nodes_by_depth = {20ULL, 400ULL, 8902ULL, 197281ULL},
    },
    PerftCase{
      .name                    = "Kiwipete",
      .fen                     = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -",
      .expected_nodes_by_depth = {48ULL, 2039ULL, 97862ULL},
    },
    PerftCase{
      .name                    = "rook-pawn endgame",
      .fen                     = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -",
      .expected_nodes_by_depth = {14ULL, 191ULL, 2812ULL, 43238ULL},
    },
    PerftCase{
      .name                    = "position four white",
      .fen                     = "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
      .expected_nodes_by_depth = {6ULL, 264ULL, 9467ULL},
    },
    PerftCase{
      .name                    = "position four black mirror",
      .fen                     = "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1",
      .expected_nodes_by_depth = {6ULL, 264ULL, 9467ULL},
    },
    PerftCase{
      .name                    = "bug catcher",
      .fen                     = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
      .expected_nodes_by_depth = {44ULL, 1486ULL, 62379ULL},
    },
  };

  for (const PerftCase& test_case : cases) {
    check_perft_case(test_case);
  }
}

TEST_CASE("perft_divide returns one node for every legal root move at depth one")
{
  const std::map<std::string, U64> divide = perft_divide("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 1);

  REQUIRE(divide.size() == 20);

  for (const auto& [move, nodes] : divide) {
    CAPTURE(move); // NOLINT
    CHECK(nodes == 1);
  }
}

TEST_CASE("perft_divide matches start-position depth-two root counts")
{
  const std::map<std::string, U64> divide = perft_divide("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2);

  const std::map<std::string, U64> expected = {
    {"a2a3", 20ULL},
    {"a2a4", 20ULL},
    {"b1a3", 20ULL},
    {"b1c3", 20ULL},
    {"b2b3", 20ULL},
    {"b2b4", 20ULL},
    {"c2c3", 20ULL},
    {"c2c4", 20ULL},
    {"d2d3", 20ULL},
    {"d2d4", 20ULL},
    {"e2e3", 20ULL},
    {"e2e4", 20ULL},
    {"f2f3", 20ULL},
    {"f2f4", 20ULL},
    {"g1f3", 20ULL},
    {"g1h3", 20ULL},
    {"g2g3", 20ULL},
    {"g2g4", 20ULL},
    {"h2h3", 20ULL},
    {"h2h4", 20ULL},
  };

  CHECK(divide == expected);
}

TEST_CASE("perft final-depth node count agrees with summed divide counts")
{
  constexpr std::string_view FEN   = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -";
  constexpr U64              DEPTH = 3;

  const std::vector<PerftStats> stats = perft(FEN, DEPTH);
  REQUIRE(stats.size() == DEPTH);

  const std::map<std::string, U64> divide = perft_divide(std::string{FEN}, DEPTH);

  U64 divided_node_count = 0;
  for (const auto& [_, nodes] : divide) {
    divided_node_count += nodes;
  }

  CHECK(divided_node_count == stats.back().node_count);
}

} // namespace kairos::engine
