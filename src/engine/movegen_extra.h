#pragma once

#include "game.h"
#include "move.h"
#include "movegen.h"
#include "notation.h"
#include "prelude.h"

#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace kairos::engine {

namespace detail {

[[nodiscard]] inline std::optional<Move> move_from_uci(const MoveBuffer& moves, std::string_view uci)
{
  for (const Move move : moves) {
    const std::string move_uci = move_to_uci(move);
    if (std::string_view{move_uci} == uci) {
      return move;
    }
  }

  return std::nullopt;
}

} // namespace detail

inline void debug_print_movegen(const Game& game)
{
  MoveBuffer moves;
  generate_moves(game, moves);

  for (const Move move : moves) {
    const std::string uci = move_to_uci(move);
    std::puts(uci.c_str());
  }
}

template <bool UPDATE_HASH = true>
bool make_moves_uci(
  Game& game, std::vector<std::string>::const_iterator moves_begin, std::vector<std::string>::const_iterator moves_end)
{
  MoveBuffer moves;

  for (auto it = moves_begin; it != moves_end; ++it) {
    generate_moves(game, moves);

    const std::optional<Move> move = detail::move_from_uci(moves, *it);
    if (!move.has_value()) {
      return false;
    }

    make_move<UPDATE_HASH>(game, *move);
  }

  return true;
}

} // namespace kairos::engine
