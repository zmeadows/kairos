#include "prelude.h"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <string_view>

namespace kairos::engine {

namespace {

static_assert(sizeof(U64) == 8);
static_assert(sizeof(U32) == 4);
static_assert(sizeof(U16) == 2);
static_assert(sizeof(U8) == 1);

static_assert(sizeof(I64) == 8);
static_assert(sizeof(I32) == 4);
static_assert(sizeof(I16) == 2);
static_assert(sizeof(I8) == 1);

static_assert(sizeof(F64) == 8);
static_assert(sizeof(F32) == 4);

static_assert(sizeof(Bitboard) == sizeof(U64));
static_assert(sizeof(Square) == sizeof(I32));
static_assert(sizeof(Move) == sizeof(U32));
static_assert(sizeof(CastlingRights) == sizeof(U8));

static_assert(is_valid_square(0));
static_assert(is_valid_square(63));
static_assert(!is_valid_square(-1));
static_assert(!is_valid_square(64));

static_assert(rank_of(H1) == 1);
static_assert(rank_of(A1) == 1);
static_assert(rank_of(E4) == 4);
static_assert(rank_of(H8) == 8);
static_assert(rank_of(A8) == 8);

static_assert(file_of(A1) == 1);
static_assert(file_of(E4) == 5);
static_assert(file_of(H1) == 8);
static_assert(file_of(A8) == 1);
static_assert(file_of(H8) == 8);

static_assert(static_cast<U8>(Color::White) == 0);
static_assert(static_cast<U8>(Color::Black) == 1);

static_assert(static_cast<U8>(PieceType::Pawn) == 0);
static_assert(static_cast<U8>(PieceType::Knight) == 1);
static_assert(static_cast<U8>(PieceType::Bishop) == 2);
static_assert(static_cast<U8>(PieceType::Rook) == 3);
static_assert(static_cast<U8>(PieceType::Queen) == 4);
static_assert(static_cast<U8>(PieceType::King) == 5);

static_assert(is_slider(PieceType::Bishop));
static_assert(is_slider(PieceType::Rook));
static_assert(is_slider(PieceType::Queen));
static_assert(!is_slider(PieceType::Pawn));
static_assert(!is_slider(PieceType::Knight));
static_assert(!is_slider(PieceType::King));

} // namespace

TEST_CASE("prelude exposes engine identity and version")
{
  CHECK(engine_name() == std::string_view{"kairos"});

  CHECK(version_major() == KAIROS_VERSION_MAJOR);
  CHECK(version_minor() == KAIROS_VERSION_MINOR);
  CHECK(version_patch() == KAIROS_VERSION_PATCH);
  CHECK(version_string() == std::string_view{KAIROS_VERSION_STRING});
}

TEST_CASE("square validity covers only 0 through 63")
{
  DOCTEST_CHECK_FALSE(is_valid_square(-2));
  DOCTEST_CHECK_FALSE(is_valid_square(-1));

  for (Square sq = 0; sq < 64; ++sq) {
    CHECK(is_valid_square(sq));
  }

  DOCTEST_CHECK_FALSE(is_valid_square(64));
  DOCTEST_CHECK_FALSE(is_valid_square(65));
}

TEST_CASE("rank_of returns one-based rank")
{
  CHECK(rank_of(H1) == 1);
  CHECK(rank_of(A1) == 1);

  CHECK(rank_of(H2) == 2);
  CHECK(rank_of(A2) == 2);

  CHECK(rank_of(E4) == 4);
  CHECK(rank_of(D5) == 5);

  CHECK(rank_of(H8) == 8);
  CHECK(rank_of(A8) == 8);
}

TEST_CASE("file_of returns one-based file where a is 1 and h is 8")
{
  CHECK(file_of(A1) == 1);
  CHECK(file_of(B1) == 2);
  CHECK(file_of(C1) == 3);
  CHECK(file_of(D1) == 4);
  CHECK(file_of(E1) == 5);
  CHECK(file_of(F1) == 6);
  CHECK(file_of(G1) == 7);
  CHECK(file_of(H1) == 8);

  CHECK(file_of(A8) == 1);
  CHECK(file_of(E4) == 5);
  CHECK(file_of(H8) == 8);
}

TEST_CASE("square constants use H-file to A-file indexing")
{
  CHECK(H1 == 0);
  CHECK(G1 == 1);
  CHECK(F1 == 2);
  CHECK(E1 == 3);
  CHECK(D1 == 4);
  CHECK(C1 == 5);
  CHECK(B1 == 6);
  CHECK(A1 == 7);

  CHECK(H2 == 8);
  CHECK(A2 == 15);

  CHECK(H8 == 56);
  CHECK(G8 == 57);
  CHECK(F8 == 58);
  CHECK(E8 == 59);
  CHECK(D8 == 60);
  CHECK(C8 == 61);
  CHECK(B8 == 62);
  CHECK(A8 == 63);
}

TEST_CASE("all square constants are unique and contiguous")
{
  constexpr std::array<Square, 64> squares{
    H1,
    G1,
    F1,
    E1,
    D1,
    C1,
    B1,
    A1,
    H2,
    G2,
    F2,
    E2,
    D2,
    C2,
    B2,
    A2,
    H3,
    G3,
    F3,
    E3,
    D3,
    C3,
    B3,
    A3,
    H4,
    G4,
    F4,
    E4,
    D4,
    C4,
    B4,
    A4,
    H5,
    G5,
    F5,
    E5,
    D5,
    C5,
    B5,
    A5,
    H6,
    G6,
    F6,
    E6,
    D6,
    C6,
    B6,
    A6,
    H7,
    G7,
    F7,
    E7,
    D7,
    C7,
    B7,
    A7,
    H8,
    G8,
    F8,
    E8,
    D8,
    C8,
    B8,
    A8,
  };

  for (std::size_t i = 0; i < squares.size(); ++i) {
    CHECK(squares[i] == static_cast<Square>(i));
    CHECK(is_valid_square(squares[i]));
  }
}

TEST_CASE("castling rights bit layout is stable")
{
  CHECK(CASTLE_RIGHTS_WHITE_KINGSIDE == 0b0001);
  CHECK(CASTLE_RIGHTS_WHITE_QUEENSIDE == 0b0010);
  CHECK(CASTLE_RIGHTS_WHITE_BOTH == 0b0011);

  CHECK(CASTLE_RIGHTS_BLACK_KINGSIDE == 0b0100);
  CHECK(CASTLE_RIGHTS_BLACK_QUEENSIDE == 0b1000);
  CHECK(CASTLE_RIGHTS_BLACK_BOTH == 0b1100);
}

TEST_CASE("remove_castling_rights clears selected bits")
{
  CastlingRights rights = CASTLE_RIGHTS_WHITE_BOTH | CASTLE_RIGHTS_BLACK_BOTH;

  remove_castling_rights(rights, CASTLE_RIGHTS_WHITE_KINGSIDE);
  CHECK(rights == 0b1110);

  remove_castling_rights(rights, CASTLE_RIGHTS_BLACK_QUEENSIDE);
  CHECK(rights == 0b0110);

  remove_castling_rights(rights, CASTLE_RIGHTS_WHITE_QUEENSIDE | CASTLE_RIGHTS_BLACK_KINGSIDE);
  CHECK(rights == 0b0000);
}

TEST_CASE("castle path masks match square-index convention")
{
  CHECK(WHITE_KINGSIDE_CASTLE_PATH == ((Bitboard{1} << G1) | (Bitboard{1} << F1)));
  CHECK(BLACK_KINGSIDE_CASTLE_PATH == ((Bitboard{1} << G8) | (Bitboard{1} << F8)));

  CHECK(WHITE_QUEENSIDE_CASTLE_PATH ==
                ((Bitboard{1} << D1) | (Bitboard{1} << C1) | (Bitboard{1} << B1)));

  CHECK(BLACK_QUEENSIDE_CASTLE_PATH ==
                ((Bitboard{1} << D8) | (Bitboard{1} << C8) | (Bitboard{1} << B8)));

  CHECK(WHITE_QUEENSIDE_CASTLE_SAFETY_REQ == ((Bitboard{1} << D1) | (Bitboard{1} << C1)));

  CHECK(BLACK_QUEENSIDE_CASTLE_SAFETY_REQ == ((Bitboard{1} << D8) | (Bitboard{1} << C8)));
}

TEST_CASE("colors are ordered and invertible")
{
  REQUIRE(COLORS.size() == 2);

  CHECK(COLORS[0] == Color::White);
  CHECK(COLORS[1] == Color::Black);

  CHECK(!Color::White == Color::Black);
  CHECK(!Color::Black == Color::White);

  for (const Color color : COLORS) {
    CHECK(!!color == color);
  }
}

TEST_CASE("piece types are ordered and slider classification is correct")
{
  REQUIRE(PIECE_TYPES.size() == 6);

  CHECK(PIECE_TYPES[0] == PieceType::Pawn);
  CHECK(PIECE_TYPES[1] == PieceType::Knight);
  CHECK(PIECE_TYPES[2] == PieceType::Bishop);
  CHECK(PIECE_TYPES[3] == PieceType::Rook);
  CHECK(PIECE_TYPES[4] == PieceType::Queen);
  CHECK(PIECE_TYPES[5] == PieceType::King);

  DOCTEST_CHECK_FALSE(is_slider(PieceType::Pawn));
  DOCTEST_CHECK_FALSE(is_slider(PieceType::Knight));
  CHECK(is_slider(PieceType::Bishop));
  CHECK(is_slider(PieceType::Rook));
  CHECK(is_slider(PieceType::Queen));
  DOCTEST_CHECK_FALSE(is_slider(PieceType::King));
}

TEST_CASE("piece is aggregate comparable by fields")
{
  const Piece white_queen{
    .color = Color::White,
    .type  = PieceType::Queen,
  };

  CHECK(white_queen.color == Color::White);
  CHECK(white_queen.type == PieceType::Queen);
}

} // namespace kairos::engine
