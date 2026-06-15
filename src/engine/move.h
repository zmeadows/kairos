#pragma once

#include "compiler.h"
#include "prelude.h"

#include <array>
#include <cassert>
#include <cstddef>

namespace kairos::engine {

// =============================================================================
// Move buffer
// =============================================================================

inline constexpr std::size_t MAX_MOVES = 255;

class MoveBuffer {
public:
  constexpr MoveBuffer() noexcept = default;

  constexpr KAIROS_FORCE_INLINE void append(Move move) noexcept
  {
    assert(m_count < MAX_MOVES);
    m_moves[m_count] = move;
    ++m_count;
  }

  [[nodiscard]] constexpr KAIROS_FORCE_INLINE U32 length() const noexcept { return m_count; }

  [[nodiscard]] constexpr KAIROS_FORCE_INLINE bool empty() const noexcept { return m_count == 0; }

  constexpr KAIROS_FORCE_INLINE void clear() noexcept { m_count = 0; }

  [[nodiscard]] constexpr KAIROS_FORCE_INLINE const Move* begin() const noexcept
  {
    return m_moves.data();
  }

  [[nodiscard]] constexpr KAIROS_FORCE_INLINE const Move* end() const noexcept
  {
    return m_moves.data() + m_count;
  }

  [[nodiscard]] constexpr KAIROS_FORCE_INLINE Move operator[](std::size_t idx) const noexcept
  {
    assert(idx < m_count);
    return m_moves[idx];
  }

private:
  std::array<Move, MAX_MOVES> m_moves{};
  U32                         m_count = 0;
};

// =============================================================================
// Move encoding
// =============================================================================
//
// bits  0..5   = to square
// bits  6..11  = from square
// bits 12..15  = move flag
// bits 16..18  = moved piece type
// bits 19..21  = captured piece type, meaningful only for captures

inline constexpr U32 MOVE_TO_SHIFT             = 0;
inline constexpr U32 MOVE_FROM_SHIFT           = 6;
inline constexpr U32 MOVE_FLAG_SHIFT           = 12;
inline constexpr U32 MOVE_MOVED_PTYPE_SHIFT    = 16;
inline constexpr U32 MOVE_CAPTURED_PTYPE_SHIFT = 19;

inline constexpr U32 MOVE_SQUARE_MASK = 0x3F;
inline constexpr U32 MOVE_FLAG_MASK   = 0xF;
inline constexpr U32 MOVE_PTYPE_MASK  = 0x7;

// =============================================================================
// Move flags
// =============================================================================

inline constexpr U32 QUIET_FLAG                = 0b0000;
inline constexpr U32 DOUBLE_PAWN_PUSH_FLAG     = 0b0001;
inline constexpr U32 KING_CASTLE_FLAG          = 0b0010;
inline constexpr U32 QUEEN_CASTLE_FLAG         = 0b0011;
inline constexpr U32 CAPTURE_FLAG              = 0b0100;
inline constexpr U32 EP_CAPTURE_FLAG           = 0b0101;
inline constexpr U32 KNIGHT_PROMO_FLAG         = 0b1000;
inline constexpr U32 BISHOP_PROMO_FLAG         = 0b1001;
inline constexpr U32 ROOK_PROMO_FLAG           = 0b1010;
inline constexpr U32 QUEEN_PROMO_FLAG          = 0b1011;
inline constexpr U32 KNIGHT_PROMO_CAPTURE_FLAG = 0b1100;
inline constexpr U32 BISHOP_PROMO_CAPTURE_FLAG = 0b1101;
inline constexpr U32 ROOK_PROMO_CAPTURE_FLAG   = 0b1110;
inline constexpr U32 QUEEN_PROMO_CAPTURE_FLAG  = 0b1111;

inline constexpr Move NULL_MOVE = 0;

// =============================================================================
// Move flag helpers
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_valid_move_flag(U32 flag) noexcept
{
  return flag <= MOVE_FLAG_MASK;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_valid_piece_type(PieceType piece_type) noexcept
{
  return static_cast<U8>(piece_type) <= static_cast<U8>(PieceType::King);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool flag_is_capture(U32 flag) noexcept
{
  return (flag & CAPTURE_FLAG) != 0;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool flag_is_pawn_promotion(U32 flag) noexcept
{
  return (flag & KNIGHT_PROMO_FLAG) != 0;
}

// =============================================================================
// Move creation
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Move create_move(
  Square from, Square to, U32 flag, PieceType moved_piece_type) noexcept // NOLINT
{
  assert(is_valid_square(from));
  assert(is_valid_square(to));
  assert(is_valid_move_flag(flag));
  assert(is_valid_piece_type(moved_piece_type));
  assert(!flag_is_capture(flag));

  const U32 to_bits    = static_cast<U32>(to) << MOVE_TO_SHIFT;
  const U32 from_bits  = static_cast<U32>(from) << MOVE_FROM_SHIFT;
  const U32 flag_bits  = flag << MOVE_FLAG_SHIFT;
  const U32 piece_bits = static_cast<U32>(moved_piece_type) << MOVE_MOVED_PTYPE_SHIFT;

  return piece_bits | flag_bits | from_bits | to_bits;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Move create_capture_move(Square from,
  Square                                                                    to, // NOLINT
  U32                                                                       flag,
  PieceType                                                                 moved_piece_type,
  PieceType captured_piece_type) noexcept
{
  assert(is_valid_square(from));
  assert(is_valid_square(to));
  assert(is_valid_move_flag(flag));
  assert(flag_is_capture(flag));
  assert(is_valid_piece_type(moved_piece_type));
  assert(is_valid_piece_type(captured_piece_type));

  const U32 to_bits       = static_cast<U32>(to) << MOVE_TO_SHIFT;
  const U32 from_bits     = static_cast<U32>(from) << MOVE_FROM_SHIFT;
  const U32 flag_bits     = flag << MOVE_FLAG_SHIFT;
  const U32 moved_bits    = static_cast<U32>(moved_piece_type) << MOVE_MOVED_PTYPE_SHIFT;
  const U32 captured_bits = static_cast<U32>(captured_piece_type) << MOVE_CAPTURED_PTYPE_SHIFT;

  return captured_bits | moved_bits | flag_bits | from_bits | to_bits;
}

// =============================================================================
// Move decoding
// =============================================================================

[[nodiscard]] constexpr KAIROS_FORCE_INLINE U32 move_flag(Move move) noexcept
{
  return (move >> MOVE_FLAG_SHIFT) & MOVE_FLAG_MASK;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool move_is_capture(Move move) noexcept
{
  return flag_is_capture(move_flag(move));
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool move_is_pawn_promotion(Move move) noexcept
{
  return flag_is_pawn_promotion(move_flag(move));
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Square move_from_square(Move move) noexcept
{
  return static_cast<Square>((move >> MOVE_FROM_SHIFT) & MOVE_SQUARE_MASK);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Square move_to_square(Move move) noexcept
{
  return static_cast<Square>((move >> MOVE_TO_SHIFT) & MOVE_SQUARE_MASK);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE PieceType moved_piece_type(Move move) noexcept
{
  return static_cast<PieceType>((move >> MOVE_MOVED_PTYPE_SHIFT) & MOVE_PTYPE_MASK);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE PieceType captured_piece_type(Move move) noexcept
{
  assert(move_is_capture(move));
  return static_cast<PieceType>((move >> MOVE_CAPTURED_PTYPE_SHIFT) & MOVE_PTYPE_MASK);
}

} // namespace kairos::engine
