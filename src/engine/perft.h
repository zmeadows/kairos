#pragma once

#include "game.h"
#include "move.h"
#include "movegen.h"
#include "notation.h"
#include "prelude.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace kairos::engine {

struct PerftStats {
  U64 node_count = 0;
};

inline void perft_internal(Game& game, const U64 max_depth, U64 depth, std::vector<PerftStats>& stats)
{
  assert(depth > 0);
  assert(depth <= max_depth);
  assert(stats.size() == max_depth);

  if (depth == 1) {
    U64 count = 0;
    generate_moves(game, [&](Move) { count++; });
    stats[max_depth - depth].node_count += count;
    return;
  }

  const Game game_premove_copy = game;

  generate_moves(game_premove_copy, [&](Move m) {
    make_move<false>(game, m);

    stats[max_depth - depth].node_count++;
    perft_internal(game, max_depth, depth - 1, stats);

    std::memcpy(&game, &game_premove_copy, sizeof(Game));
  });
}

inline std::vector<PerftStats> perft(const Game& game, U64 depth)
{
  std::vector<PerftStats> stats(depth);

  if (depth == 0) {
    return stats;
  }

  Game game_copy = game;
  perft_internal(game_copy, depth, depth, stats);
  return stats;
}

inline std::vector<PerftStats> perft(std::string_view fen, U64 depth)
{
  const auto game = game_from_fen(fen);

  if (!game.has_value()) {
    return {};
  }

  return perft(*game, depth);
}

inline std::map<std::string, U64> perft_divide(const std::string& fen, U64 depth)
{
  std::map<std::string, U64> result;

  if (depth == 0) {
    return result;
  }

  const auto parsed_game = game_from_fen(fen);
  assert(parsed_game.has_value());

  Game game = *parsed_game;

  MoveBuffer moves;
  generate_moves(game, moves);

  const Game game_premove_copy = game;

  for (Move m : moves) {
    if (depth == 1) {
      result[move_to_uci(m)] = 1;
      continue;
    }

    make_move<false>(game, m);

    const auto stats = perft(game, depth - 1);
    assert(!stats.empty());

    result[move_to_uci(m)] = stats.back().node_count;

    std::memcpy(&game, &game_premove_copy, sizeof(Game));
  }

  return result;
}

} // namespace kairos::engine
