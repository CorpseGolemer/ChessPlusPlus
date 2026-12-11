#pragma once

#include "Types.h"
#include <cassert>
#include <array>

namespace chess {
    namespace board_config {
        constexpr u8 SquareCount = 64;
        constexpr u8 RankCount = 8;
        constexpr u8 FileCount = 8;
        constexpr Square NoSquare = SquareCount;

        /// \brief Returns index of wanted square
        [[nodiscard]] constexpr Square squareIndex(const u8 rank, const u8 file) noexcept{
            assert(rank < RankCount && file < FileCount && "Square index out of range!");
            return static_cast<Square>(rank * FileCount + file);
        }

        [[nodiscard]] constexpr u8 rankOf(const Square sq) noexcept {
            assert(sq < SquareCount && "Square index out of range!");
            return static_cast<u8>(sq / FileCount);
        }

        [[nodiscard]] constexpr u8 fileOf(const Square sq) noexcept {
            assert(sq < SquareCount && "Square index out of range!");
            return static_cast<u8>(sq % FileCount);
        }

        [[nodiscard]] constexpr bool isOnBoard(const Square sq) noexcept {
            return sq < SquareCount;
        }

        [[nodiscard]] constexpr bool isOnBoard(const int rank, const int file) noexcept {
            return rank >= 0 && rank < RankCount && file >= 0 && file < FileCount;
        }

        namespace squares {
            constexpr Square A1 = 0,  B1 = 1,  C1 = 2,  D1 = 3,  E1 = 4,  F1 = 5,  G1 = 6,  H1 = 7;
            constexpr Square A2 = 8,  B2 = 9,  C2 = 10, D2 = 11, E2 = 12, F2 = 13, G2 = 14, H2 = 15;
            constexpr Square A3 = 16, B3 = 17, C3 = 18, D3 = 19, E3 = 20, F3 = 21, G3 = 22, H3 = 23;
            constexpr Square A4 = 24, B4 = 25, C4 = 26, D4 = 27, E4 = 28, F4 = 29, G4 = 30, H4 = 31;
            constexpr Square A5 = 32, B5 = 33, C5 = 34, D5 = 35, E5 = 36, F5 = 37, G5 = 38, H5 = 39;
            constexpr Square A6 = 40, B6 = 41, C6 = 42, D6 = 43, E6 = 44, F6 = 45, G6 = 46, H6 = 47;
            constexpr Square A7 = 48, B7 = 49, C7 = 50, D7 = 51, E7 = 52, F7 = 53, G7 = 54, H7 = 55;
            constexpr Square A8 = 56, B8 = 57, C8 = 58, D8 = 59, E8 = 60, F8 = 61, G8 = 62, H8 = 63;

            static_assert(A1 == squareIndex(0,0) && H8 == squareIndex(7,7));
        }
    }

    using BoardGrid = std::array<Piece, board_config::SquareCount>;
}