#pragma once

#include <string_view>
#include <string>
#include <variant>

#include "Castling.h"
#include "Piece.h"
#include "fen/FenParser.h"
#include "utils/BoardConfig.h"

namespace chess {
    enum class BoardError : u8 {
        PawnsOnEdgeRanks,
        WrongKingCount,
        InvalidKingPosition,
        ImpossibleCastlingRights,
        ImpossibleEnPassantTarget
    };

    /// \brief Represents standard 8×8 chess board
    class Board {
        /// \brief Current position
        BoardGrid board{};
        /// \brief Player on move
        Color sideToMove = Color::White;
        /// \brief Castling rights
        CastlingRights castlingRights = CastlingRights::None;
        /// \brief enPassant target
        Square enPassantTarget = board_config::NoSquare;
        /// \brief Quick accessing king positions
        Square whiteKingSquare = board_config::NoSquare, blackKingSquare = board_config::NoSquare;

    public:
        Board() = default;

        /// \brief Function that sets position on board from fen position
        /// \param segments FEN position divided into segments without whitespaces
        [[nodiscard]] std::expected<void, std::variant<FenError, BoardError>> loadFromFen(const fen::Segments& segments);

        /// \brief Function that sets position on board from fen position
        /// \param fenString Full chess position in FEN notation
        [[nodiscard]] std::expected<void, std::variant<FenError, BoardError>> loadFromFen(std::string_view fenString);

        /// \brief Checks if given
        [[nodiscard]] static std::expected<std::pair<Square, Square>, BoardError> validatePosition(
            const BoardGrid& board,
            Color sideToMove,
            CastlingRights castlingRights,
            Square enPassantTarget
        );

        [[nodiscard]] static bool isSquareAttacked(const BoardGrid& board, Square square, Color attacker);

        [[nodiscard]] bool isSquareAttacked(Square square, Color attacker) const;

        [[nodiscard]] constexpr Piece pieceAt(const Square square) const noexcept {
            return board[square];
        }
        [[nodiscard]] constexpr Piece pieceAt(const u8 rank, const u8 file) const noexcept {
            return board[board_config::squareIndex(rank, file)];
        }

        [[nodiscard]] std::string toString() const;
    };
}