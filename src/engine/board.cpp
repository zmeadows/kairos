#include "board.h"

namespace kairos::engine {

std::optional<Piece> get_piece_at(const Board& board, Square sq) noexcept
{
  assert(is_valid_square(sq));

  const Bitboard bit = square_bitrep(sq);

  Color color{};

  if ((bit & get_occupied(board, Color::White)) != 0) {
    color = Color::White;
  }
  else if ((bit & get_occupied(board, Color::Black)) != 0) {
    color = Color::Black;
  }
  else {
    return std::nullopt;
  }

  for (const PieceType piece_type : PIECE_TYPES) {
    if ((bit & get_pieces(board, piece_type, color)) != 0) {
      return Piece{.color = color, .type = piece_type};
    }
  }

  // Occupancy said a piece exists here, but no matching piece bitboard was found.
  // The board is internally inconsistent.
  assert(false);
  return std::nullopt;
}

} // namespace kairos::engine
