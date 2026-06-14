#pragma once

#include "bitboard.h"
#include "prelude.h"

#include <cassert>
#include <cstddef>
#include <optional>

namespace kairos::engine {

// =============================================================================
// Board layout
// =============================================================================
// Board[0]  = White Pawns
// Board[1]  = Black Pawns
// Board[2]  = White Knights
// Board[3]  = Black Knights
// Board[4]  = White Bishops
// Board[5]  = Black Bishops
// Board[6]  = White Rooks
// Board[7]  = Black Rooks
// Board[8]  = White Queens
// Board[9]  = Black Queens
// Board[10] = White King
// Board[11] = Black King
// Board[12] = White Occupied
// Board[13] = Black Occupied

inline constexpr std::size_t PIECE_TYPE_COUNT = 6;
inline constexpr std::size_t COLOR_COUNT      = 2;

inline constexpr std::size_t BOARD_PIECE_BB_COUNT = PIECE_TYPE_COUNT * COLOR_COUNT;
inline constexpr std::size_t BOARD_WHITE_OCC_IDX  = BOARD_PIECE_BB_COUNT;
inline constexpr std::size_t BOARD_BLACK_OCC_IDX  = BOARD_PIECE_BB_COUNT + 1;
inline constexpr std::size_t BOARD_SIZE           = BOARD_PIECE_BB_COUNT + COLOR_COUNT;

using Board = Bitboard[BOARD_SIZE]; // NOLINT(modernize-avoid-c-arrays)

constexpr void clear_board(Board& board) noexcept
{
  for (Bitboard& bb : board) {
    bb = BITBOARD_EMPTY;
  }
}

// =============================================================================
// Board indexing
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE std::size_t board_piece_index(
  PieceType piece_type, Color color) noexcept
{
  return (static_cast<std::size_t>(piece_type) * COLOR_COUNT) + static_cast<std::size_t>(color);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE std::size_t board_occupied_index(Color color) noexcept
{
  return BOARD_PIECE_BB_COUNT + static_cast<std::size_t>(color);
}

// =============================================================================
// Board accessors
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard get_pieces(
  const Board& board, PieceType piece_type, Color color) noexcept
{
  return board[board_piece_index(piece_type, color)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard& get_pieces_mut(
  Board& board, PieceType piece_type, Color color) noexcept
{
  return board[board_piece_index(piece_type, color)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard get_occupied(
  const Board& board, Color color) noexcept
{
  return board[board_occupied_index(color)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard& get_occupied_mut(
  Board& board, Color color) noexcept
{
  return board[board_occupied_index(color)];
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard get_occupied(const Board& board) noexcept
{
  return get_occupied(board, Color::White) | get_occupied(board, Color::Black);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard get_unoccupied(const Board& board) noexcept
{
  return ~get_occupied(board);
}

// =============================================================================
// Board validation
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Bitboard recompute_occupied(
  const Board& board, Color color) noexcept
{
  Bitboard occupied = 0;

  for (const PieceType piece_type : PIECE_TYPES) {
    occupied |= get_pieces(board, piece_type, color);
  }

  return occupied;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool board_is_valid(const Board& board) noexcept
{
  const Bitboard white_occupied = get_occupied(board, Color::White);
  const Bitboard black_occupied = get_occupied(board, Color::Black);

  if (recompute_occupied(board, Color::White) != white_occupied) {
    return false;
  }

  if (recompute_occupied(board, Color::Black) != black_occupied) {
    return false;
  }

  if ((white_occupied & black_occupied) != 0) {
    return false;
  }

  // TODO[@zmeadows][P0]: check number of each piece? other checks?
  return true;
}

// =============================================================================
// Square queries
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_empty_at(const Board& board, Square sq) noexcept
{
  return (get_occupied(board) & square_bitrep(sq)) == 0;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool has_piece_at(
  const Board& board, Square sq) noexcept
{
  return !is_empty_at(board, sq);
}

[[nodiscard]] std::optional<Piece> get_piece_at(const Board& board, Square sq) noexcept;

constexpr void put_piece(Board& board, PieceType piece_type, Color color, Square sq) noexcept
{
  get_pieces_mut(board, piece_type, color) |= square_bitrep(sq);
  get_occupied_mut(board, color) |= square_bitrep(sq);
}

} // namespace kairos::engine
