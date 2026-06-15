#pragma once

#include "compiler.h"
#include "kairos_version.h"
#include "maybe.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace kairos::engine {

using U64 = std::uint64_t;
using U32 = std::uint32_t;
using U16 = std::uint16_t;
using U8  = std::uint8_t;

using I64 = std::int64_t;
using I32 = std::int32_t;
using I16 = std::int16_t;
using I8  = std::int8_t;

using F32 = float;
using F64 = double;

[[nodiscard]] constexpr I32 version_major() noexcept
{
  return KAIROS_VERSION_MAJOR;
}

[[nodiscard]] constexpr I32 version_minor() noexcept
{
  return KAIROS_VERSION_MINOR;
}

[[nodiscard]] constexpr I32 version_patch() noexcept
{
  return KAIROS_VERSION_PATCH;
}

[[nodiscard]] constexpr std::string_view version_string() noexcept
{
  return KAIROS_VERSION_STRING;
}

[[nodiscard]] constexpr std::string_view engine_name() noexcept
{
  return "kairos";
}

using Bitboard       = U64;
using Square         = I32;
using Move           = U32;
using CastlingRights = U8;

using MaybeSquare = Maybe<Square, -1>;

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_valid_square(Square sq) noexcept
{
  return sq >= 0 && sq < 64;
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE I32 rank_of(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return 1 + (sq >> 3);
}

[[nodiscard]] constexpr KAIROS_FORCE_INLINE I32 file_of(Square sq) noexcept
{
  assert(is_valid_square(sq));
  return 8 - (sq & 7);
}

inline constexpr CastlingRights CASTLE_RIGHTS_WHITE_KINGSIDE  = 0b0001;
inline constexpr CastlingRights CASTLE_RIGHTS_WHITE_QUEENSIDE = 0b0010;
inline constexpr CastlingRights CASTLE_RIGHTS_WHITE_BOTH      = 0b0011;
inline constexpr CastlingRights CASTLE_RIGHTS_BLACK_KINGSIDE  = 0b0100;
inline constexpr CastlingRights CASTLE_RIGHTS_BLACK_QUEENSIDE = 0b1000;
inline constexpr CastlingRights CASTLE_RIGHTS_BLACK_BOTH      = 0b1100;

inline constexpr Bitboard WHITE_KINGSIDE_CASTLE_PATH        = 1ULL << 1 | 1ULL << 2;
inline constexpr Bitboard BLACK_KINGSIDE_CASTLE_PATH        = 1ULL << 57 | 1ULL << 58;
inline constexpr Bitboard BLACK_QUEENSIDE_CASTLE_PATH       = 1ULL << 62 | 1ULL << 61 | 1ULL << 60;
inline constexpr Bitboard WHITE_QUEENSIDE_CASTLE_PATH       = 1ULL << 4 | 1ULL << 5 | 1ULL << 6;
inline constexpr Bitboard BLACK_QUEENSIDE_CASTLE_SAFETY_REQ = 1ULL << 61 | 1ULL << 60;
inline constexpr Bitboard WHITE_QUEENSIDE_CASTLE_SAFETY_REQ = 1ULL << 4 | 1ULL << 5;

KAIROS_FORCE_INLINE void remove_castling_rights(CastlingRights& rights, CastlingRights to_remove)
{
  rights &= ~(to_remove);
}

enum class Color : U8 { White = 0, Black = 1 };

inline constexpr std::array<Color, 2> COLORS = {Color::White, Color::Black};

[[nodiscard]] constexpr KAIROS_FORCE_INLINE Color operator!(Color c) noexcept
{
  return static_cast<Color>(static_cast<U8>(c) ^ U8{1});
}

enum class Direction : U8 {
  North = 0,
  South,
  East,
  West,
  NorthEast,
  NorthWest,
  SouthEast,
  SouthWest,
};

enum class PieceType : U8 { Pawn = 0, Knight, Bishop, Rook, Queen, King };

inline constexpr std::array<PieceType, 6> PIECE_TYPES = {
  PieceType::Pawn,
  PieceType::Knight,
  PieceType::Bishop,
  PieceType::Rook,
  PieceType::Queen,
  PieceType::King,
};

[[nodiscard]] constexpr KAIROS_FORCE_INLINE bool is_slider(PieceType ptype) noexcept
{
  static_assert(static_cast<U8>(PieceType::Bishop) == 2);
  static_assert(static_cast<U8>(PieceType::Rook) == 3);
  static_assert(static_cast<U8>(PieceType::Queen) == 4);
  const auto value = static_cast<U8>(ptype);
  return value >= static_cast<U8>(PieceType::Bishop) && value <= static_cast<U8>(PieceType::Queen);
}

struct Piece {
  Color     color;
  PieceType type;
};

inline constexpr Square H1 = (0 * 8) + 0;
inline constexpr Square G1 = (0 * 8) + 1;
inline constexpr Square F1 = (0 * 8) + 2;
inline constexpr Square E1 = (0 * 8) + 3;
inline constexpr Square D1 = (0 * 8) + 4;
inline constexpr Square C1 = (0 * 8) + 5;
inline constexpr Square B1 = (0 * 8) + 6;
inline constexpr Square A1 = (0 * 8) + 7;
inline constexpr Square H2 = (1 * 8) + 0;
inline constexpr Square G2 = (1 * 8) + 1;
inline constexpr Square F2 = (1 * 8) + 2;
inline constexpr Square E2 = (1 * 8) + 3;
inline constexpr Square D2 = (1 * 8) + 4;
inline constexpr Square C2 = (1 * 8) + 5;
inline constexpr Square B2 = (1 * 8) + 6;
inline constexpr Square A2 = (1 * 8) + 7;
inline constexpr Square H3 = (2 * 8) + 0;
inline constexpr Square G3 = (2 * 8) + 1;
inline constexpr Square F3 = (2 * 8) + 2;
inline constexpr Square E3 = (2 * 8) + 3;
inline constexpr Square D3 = (2 * 8) + 4;
inline constexpr Square C3 = (2 * 8) + 5;
inline constexpr Square B3 = (2 * 8) + 6;
inline constexpr Square A3 = (2 * 8) + 7;
inline constexpr Square H4 = (3 * 8) + 0;
inline constexpr Square G4 = (3 * 8) + 1;
inline constexpr Square F4 = (3 * 8) + 2;
inline constexpr Square E4 = (3 * 8) + 3;
inline constexpr Square D4 = (3 * 8) + 4;
inline constexpr Square C4 = (3 * 8) + 5;
inline constexpr Square B4 = (3 * 8) + 6;
inline constexpr Square A4 = (3 * 8) + 7;
inline constexpr Square H5 = (4 * 8) + 0;
inline constexpr Square G5 = (4 * 8) + 1;
inline constexpr Square F5 = (4 * 8) + 2;
inline constexpr Square E5 = (4 * 8) + 3;
inline constexpr Square D5 = (4 * 8) + 4;
inline constexpr Square C5 = (4 * 8) + 5;
inline constexpr Square B5 = (4 * 8) + 6;
inline constexpr Square A5 = (4 * 8) + 7;
inline constexpr Square H6 = (5 * 8) + 0;
inline constexpr Square G6 = (5 * 8) + 1;
inline constexpr Square F6 = (5 * 8) + 2;
inline constexpr Square E6 = (5 * 8) + 3;
inline constexpr Square D6 = (5 * 8) + 4;
inline constexpr Square C6 = (5 * 8) + 5;
inline constexpr Square B6 = (5 * 8) + 6;
inline constexpr Square A6 = (5 * 8) + 7;
inline constexpr Square H7 = (6 * 8) + 0;
inline constexpr Square G7 = (6 * 8) + 1;
inline constexpr Square F7 = (6 * 8) + 2;
inline constexpr Square E7 = (6 * 8) + 3;
inline constexpr Square D7 = (6 * 8) + 4;
inline constexpr Square C7 = (6 * 8) + 5;
inline constexpr Square B7 = (6 * 8) + 6;
inline constexpr Square A7 = (6 * 8) + 7;
inline constexpr Square H8 = (7 * 8) + 0;
inline constexpr Square G8 = (7 * 8) + 1;
inline constexpr Square F8 = (7 * 8) + 2;
inline constexpr Square E8 = (7 * 8) + 3;
inline constexpr Square D8 = (7 * 8) + 4;
inline constexpr Square C8 = (7 * 8) + 5;
inline constexpr Square B8 = (7 * 8) + 6;
inline constexpr Square A8 = (7 * 8) + 7;

} // namespace kairos::engine
