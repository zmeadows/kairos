#ifndef KAIROS_ENABLE_LOGGING
#  define KAIROS_ENABLE_LOGGING 0
#endif

#include "movegen.h"

#include "notation.h"

#include <doctest/doctest.h>

#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace kairos::engine {
namespace {

[[nodiscard]] Game require_game(std::string_view fen)
{
  const std::optional<Game> game = game_from_fen(fen);
  REQUIRE(game.has_value());
  return *game;
}

[[nodiscard]] std::set<std::string> move_uci_set(const Game& game)
{
  MoveBuffer moves;
  generate_moves(game, moves);

  std::set<std::string> result;
  for (const Move move : moves) {
    result.insert(move_to_uci(move));
  }

  CHECK(result.size() == moves.length());
  return result;
}

[[nodiscard]] std::set<std::string> capture_move_uci_set(const Game& game)
{
  MoveBuffer moves;
  generate_moves<MoveGenFlags{.CAPTURES_ONLY = true}>(game, moves);

  std::set<std::string> result;
  for (const Move move : moves) {
    CHECK(move_is_capture(move));
    result.insert(move_to_uci(move));
  }

  CHECK(result.size() == moves.length());
  return result;
}

void check_exact_moves(const Game& game, const std::set<std::string>& expected)
{
  const std::set<std::string> actual = move_uci_set(game);
  CHECK(actual == expected);
}

} // namespace

TEST_CASE("movegen returns the exact starting-position move set for White")
{
  const Game game = require_game("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

  check_exact_moves(game,
    {
      "a2a3",
      "a2a4",
      "b1a3",
      "b1c3",
      "b2b3",
      "b2b4",
      "c2c3",
      "c2c4",
      "d2d3",
      "d2d4",
      "e2e3",
      "e2e4",
      "f2f3",
      "f2f4",
      "g1f3",
      "g1h3",
      "g2g3",
      "g2g4",
      "h2h3",
      "h2h4",
    });
}

TEST_CASE("movegen dispatches by side to move")
{
  const Game game = require_game("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1");

  check_exact_moves(game,
    {
      "a7a5",
      "a7a6",
      "b7b5",
      "b7b6",
      "b8a6",
      "b8c6",
      "c7c5",
      "c7c6",
      "d7d5",
      "d7d6",
      "e7e5",
      "e7e6",
      "f7f5",
      "f7f6",
      "g7g5",
      "g7g6",
      "g8f6",
      "g8h6",
      "h7h5",
      "h7h6",
    });
}

TEST_CASE("captures-only movegen excludes quiet moves but keeps en-passant captures")
{
  const Game game = require_game("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");

  CHECK(move_uci_set(game).contains("e5d6"));
  CHECK(move_uci_set(game).contains("e5e6"));
  CHECK(capture_move_uci_set(game) == std::set<std::string>{"e5d6"});
}

TEST_CASE("movegen does not generate moves for an absolutely pinned knight")
{
  const Game                  game  = require_game("k3r3/8/8/8/8/8/4N3/4K3 w - - 0 1");
  const std::set<std::string> moves = move_uci_set(game);

  const std::set<std::string> expected_moves = {"e1d1", "e1d2", "e1f1", "e1f2"};
  CHECK(moves == expected_moves);

  for (const std::string& move : moves) {
    CHECK(move.substr(0, 2) != "e2");
  }
}

TEST_CASE("movegen generates castling and ordinary rook captures in an open rook-and-king position")
{
  const Game                  game  = require_game("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
  const std::set<std::string> moves = move_uci_set(game);

  CHECK(moves.contains("e1g1"));
  CHECK(moves.contains("e1c1"));
  CHECK(moves.contains("a1a8"));
  CHECK(moves.contains("h1h8"));

  const std::set<std::string> expected_captures = {"a1a8", "h1h8"};
  CHECK(capture_move_uci_set(game) == expected_captures);
}

TEST_CASE("movegen emits all quiet and capture promotion choices")
{
  const Game                  game  = require_game("r1n1k3/1P6/8/8/8/8/8/4K3 w - - 0 1");
  const std::set<std::string> moves = move_uci_set(game);

  const std::set<std::string> expected_promotions = {
    "b7a8b",
    "b7a8n",
    "b7a8q",
    "b7a8r",
    "b7b8b",
    "b7b8n",
    "b7b8q",
    "b7b8r",
    "b7c8b",
    "b7c8n",
    "b7c8q",
    "b7c8r",
  };

  for (const std::string& move : expected_promotions) {
    CAPTURE(move);
    CHECK(moves.contains(move));
  }

  const std::set<std::string> expected_capture_promotions = {
    "b7a8b",
    "b7a8n",
    "b7a8q",
    "b7a8r",
    "b7c8b",
    "b7c8n",
    "b7c8q",
    "b7c8r",
  };
  CHECK(capture_move_uci_set(game) == expected_capture_promotions);
}

TEST_CASE("movegen leaves generated moves playable with make_move")
{
  const Game game = require_game("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");

  MoveBuffer moves;
  generate_moves(game, moves);
  REQUIRE(moves.length() == 48);

  for (const Move move : moves) {
    CAPTURE(move_to_uci(move));

    Game child = game;
    make_move<false>(child, move);

    CHECK(board_is_valid(child.board));
    CHECK(child.to_move == Color::Black);
  }
}

} // namespace kairos::engine
