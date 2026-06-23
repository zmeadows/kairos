#include "zobrist.h"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>

namespace kairos::engine {

namespace {

static_assert(sizeof(GameHash) == sizeof(U64));

static_assert(PIECE_KEYS.size() == static_cast<size_t>(12 * 64));
static_assert(CASTLE_KEYS.size() == 16);
static_assert(EN_PASSANT_KEYS.size() == 8);

static_assert(
  comptime_randoms<4>(0x123456789ABCDEF0ULL) == comptime_randoms<4>(0x123456789ABCDEF0ULL));

static_assert(
  comptime_randoms<4>(0x123456789ABCDEF0ULL) != comptime_randoms<4>(0x0FEDCBA987654321ULL));

[[nodiscard]] constexpr std::size_t piece_key_index(
  Color color, PieceType ptype, Square sq) noexcept
{
  return (static_cast<std::size_t>(ptype) * 128) + (static_cast<std::size_t>(color) * 64) +
         static_cast<std::size_t>(sq);
}

[[nodiscard]] constexpr std::size_t ep_key_index(Square sq) noexcept
{
  return static_cast<std::size_t>(file_of(sq) - 1);
}

static_assert(piece_key_index(Color::White, PieceType::Pawn, H1) == 0);
static_assert(piece_key_index(Color::Black, PieceType::Pawn, H1) == 64);
static_assert(piece_key_index(Color::White, PieceType::Knight, H1) == 128);
static_assert(piece_key_index(Color::Black, PieceType::King, A8) == 767);

static_assert(ep_key_index(A1) == 0);
static_assert(ep_key_index(B1) == 1);
static_assert(ep_key_index(C1) == 2);
static_assert(ep_key_index(D1) == 3);
static_assert(ep_key_index(E1) == 4);
static_assert(ep_key_index(F1) == 5);
static_assert(ep_key_index(G1) == 6);
static_assert(ep_key_index(H1) == 7);

} // namespace

TEST_CASE("zobrist key table sizes are stable")
{
  CHECK(PIECE_KEYS.size() == 12 * 64);
  CHECK(CASTLE_KEYS.size() == 16);
  CHECK(EN_PASSANT_KEYS.size() == 8);
}

TEST_CASE("comptime_randoms is deterministic for a given seed")
{
  constexpr auto first  = comptime_randoms<8>(0x123456789ABCDEF0ULL);
  constexpr auto second = comptime_randoms<8>(0x123456789ABCDEF0ULL);

  CHECK(first == second);
}

TEST_CASE("comptime_randoms changes sequence when seed changes")
{
  constexpr auto first  = comptime_randoms<8>(0x123456789ABCDEF0ULL);
  constexpr auto second = comptime_randoms<8>(0x0FEDCBA987654321ULL);

  CHECK(first != second);
}

TEST_CASE("zobrist piece key indexing matches piece and color layout")
{
  CHECK(piece_key_index(Color::White, PieceType::Pawn, H1) == 0);
  CHECK(piece_key_index(Color::Black, PieceType::Pawn, H1) == 64);

  CHECK(piece_key_index(Color::White, PieceType::Knight, H1) == 128);
  CHECK(piece_key_index(Color::Black, PieceType::Knight, H1) == 192);

  CHECK(piece_key_index(Color::White, PieceType::Bishop, H1) == 256);
  CHECK(piece_key_index(Color::Black, PieceType::Bishop, H1) == 320);

  CHECK(piece_key_index(Color::White, PieceType::Rook, H1) == 384);
  CHECK(piece_key_index(Color::Black, PieceType::Rook, H1) == 448);

  CHECK(piece_key_index(Color::White, PieceType::Queen, H1) == 512);
  CHECK(piece_key_index(Color::Black, PieceType::Queen, H1) == 576);

  CHECK(piece_key_index(Color::White, PieceType::King, H1) == 640);
  CHECK(piece_key_index(Color::Black, PieceType::King, H1) == 704);

  CHECK(piece_key_index(Color::Black, PieceType::King, A8) == 767);
}

TEST_CASE("hash_update_piece_square xors the expected piece-square key")
{
  GameHash hash = 0;

  hash_update_piece_square(hash, Color::White, PieceType::Pawn, E4);

  CHECK(hash == PIECE_KEYS[piece_key_index(Color::White, PieceType::Pawn, E4)]);

  hash_update_piece_square(hash, Color::White, PieceType::Pawn, E4);

  CHECK(hash == 0);
}

TEST_CASE("hash_update_piece_square distinguishes color piece type and square")
{
  GameHash white_pawn_e4   = 0;
  GameHash black_pawn_e4   = 0;
  GameHash white_knight_e4 = 0;
  GameHash white_pawn_d4   = 0;

  hash_update_piece_square(white_pawn_e4, Color::White, PieceType::Pawn, E4);
  hash_update_piece_square(black_pawn_e4, Color::Black, PieceType::Pawn, E4);
  hash_update_piece_square(white_knight_e4, Color::White, PieceType::Knight, E4);
  hash_update_piece_square(white_pawn_d4, Color::White, PieceType::Pawn, D4);

  CHECK(white_pawn_e4 != black_pawn_e4);
  CHECK(white_pawn_e4 != white_knight_e4);
  CHECK(white_pawn_e4 != white_pawn_d4);
}

TEST_CASE(
  "hash_update_piece_square matches direct key table for every piece color and square")
{
  for (const PieceType ptype : PIECE_TYPES) {
    for (const Color color : COLORS) {
      for (Square sq = 0; sq < 64; ++sq) {
        GameHash hash = 0;

        hash_update_piece_square(hash, color, ptype, sq);

        CHECK(hash == PIECE_KEYS[piece_key_index(color, ptype, sq)]);
      }
    }
  }
}

TEST_CASE("hash_update_castling_rights xors the expected castling key")
{
  for (CastlingRights rights = 0; rights < 16; ++rights) {
    GameHash hash = 0;

    hash_update_castling_rights(hash, rights);

    CHECK(hash == CASTLE_KEYS[static_cast<std::size_t>(rights)]);

    hash_update_castling_rights(hash, rights);

    CHECK(hash == 0);
  }
}

TEST_CASE("hash_update_ep_square uses zero-based file index derived from one-based file_of")
{
  CHECK(ep_key_index(A1) == 0);
  CHECK(ep_key_index(B1) == 1);
  CHECK(ep_key_index(C1) == 2);
  CHECK(ep_key_index(D1) == 3);
  CHECK(ep_key_index(E1) == 4);
  CHECK(ep_key_index(F1) == 5);
  CHECK(ep_key_index(G1) == 6);
  CHECK(ep_key_index(H1) == 7);
}

TEST_CASE("hash_update_ep_square xors the expected en-passant file key")
{
  GameHash a_file_hash = 0;
  GameHash h_file_hash = 0;

  hash_update_ep_square(a_file_hash, A3);
  hash_update_ep_square(h_file_hash, H6);

  CHECK(a_file_hash == EN_PASSANT_KEYS[0]);
  CHECK(h_file_hash == EN_PASSANT_KEYS[7]);

  hash_update_ep_square(a_file_hash, A3);
  hash_update_ep_square(h_file_hash, H6);

  CHECK(a_file_hash == 0);
  CHECK(h_file_hash == 0);
}

TEST_CASE("hash_update_ep_square hashes by file not by rank")
{
  GameHash a1 = 0;
  GameHash a8 = 0;
  GameHash e3 = 0;
  GameHash e6 = 0;

  hash_update_ep_square(a1, A1);
  hash_update_ep_square(a8, A8);
  hash_update_ep_square(e3, E3);
  hash_update_ep_square(e6, E6);

  CHECK(a1 == a8);
  CHECK(e3 == e6);

  CHECK(a1 == EN_PASSANT_KEYS[0]);
  CHECK(e3 == EN_PASSANT_KEYS[4]);
}

TEST_CASE("hash_update_color_to_move xors black-to-move key")
{
  GameHash hash = 0;

  hash_update_color_to_move(hash);

  CHECK(hash == BLACK_TO_MOVE_KEY);

  hash_update_color_to_move(hash);

  CHECK(hash == 0);
}

TEST_CASE("zobrist updates compose by xor")
{
  GameHash hash = 0;

  hash_update_piece_square(hash, Color::White, PieceType::King, E1);
  hash_update_piece_square(hash, Color::Black, PieceType::King, E8);
  hash_update_castling_rights(hash, CASTLE_RIGHTS_WHITE_BOTH | CASTLE_RIGHTS_BLACK_BOTH);
  hash_update_ep_square(hash, E3);
  hash_update_color_to_move(hash);

  const GameHash expected = PIECE_KEYS[piece_key_index(Color::White, PieceType::King, E1)] ^
                            PIECE_KEYS[piece_key_index(Color::Black, PieceType::King, E8)] ^
                            CASTLE_KEYS[CASTLE_RIGHTS_WHITE_BOTH | CASTLE_RIGHTS_BLACK_BOTH] ^
                            EN_PASSANT_KEYS[ep_key_index(E3)] ^ BLACK_TO_MOVE_KEY;

  CHECK(hash == expected);
}

TEST_CASE("zobrist updates can be undone by applying the same update again")
{
  GameHash hash = 0;

  hash_update_piece_square(hash, Color::White, PieceType::Queen, D1);
  hash_update_castling_rights(hash, CASTLE_RIGHTS_WHITE_KINGSIDE);
  hash_update_ep_square(hash, D6);
  hash_update_color_to_move(hash);

  REQUIRE(hash != 0);

  hash_update_color_to_move(hash);
  hash_update_ep_square(hash, D6);
  hash_update_castling_rights(hash, CASTLE_RIGHTS_WHITE_KINGSIDE);
  hash_update_piece_square(hash, Color::White, PieceType::Queen, D1);

  CHECK(hash == 0);
}

} // namespace kairos::engine
