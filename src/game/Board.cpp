#include "Board.h"
#include "Variant.h"

#include <cassert>

using namespace chess;

namespace {
    bool validCastlingRights(const BoardGrid& board, const CastlingRights rights, const chess::Variant variant = chess::Variant::Standard) {
        if (rights == CastlingRights::None) return true;
        if (variant == chess::Variant::Standard) {
            using namespace board_config::squares;
            using namespace piece::pieces;

            if (castling::has(rights, CastlingRights::WhiteKing)) {
                if (board[E1] != WhiteKing || board[H1] != WhiteRook) return false;
            }
            if (castling::has(rights, CastlingRights::WhiteQueen)) {
                if (board[E1] != WhiteKing || board[A1] != WhiteRook) return false;
            }
            if (castling::has(rights, CastlingRights::BlackKing)) {
                if (board[E8] != BlackKing || board[H8] != BlackRook) return false;
            }
            if (castling::has(rights, CastlingRights::BlackQueen)) {
                if (board[E8] != BlackKing || board[A8] != BlackRook) return false;
            }
            return true;
        }
        if (variant == chess::Variant::Chess960) {
            // TODO: Castling validation for Chess960
            return false;
        }
        return false;
    }

    bool validEnPassant(const BoardGrid& board, const Square enPassantTarget, const Color sideToMove) {
        if (enPassantTarget == board_config::NoSquare) return true;
        const u8 rank = board_config::rankOf(enPassantTarget);
        if (sideToMove == Color::White) {
            if (rank != 5) return false;
            const Piece piece = board[enPassantTarget - 8];
            if (piece != piece::pieces::BlackPawn) return false;
        }
        if (sideToMove == Color::Black) {
            if (rank != 2) return false;
            const Piece piece = board[enPassantTarget + 8];
            if (piece != piece::pieces::WhitePawn) return false;
        }
        return true;
    }
}


std::expected<void, std::variant<FenError, BoardError>> Board::loadFromFen(const fen::Segments &segments) {
    const auto grid = fen::parsePosition(segments.placement());
    if (!grid) return std::unexpected(grid.error());

    const auto side = fen::parseSideToMove(segments.sideToMove());
    if (!side) return std::unexpected(side.error());

    const auto rights = fen::parseCastlingRights(segments.castlingRights());
    if (!rights) return std::unexpected(rights.error());

    const auto enPassant = fen::parseEnPassant(segments.enPassant());
    if (!enPassant) return std::unexpected(enPassant.error());

    const auto kingSquares = validatePosition(*grid, *side, *rights, *enPassant);
    if (!kingSquares) return std::unexpected(kingSquares.error());

    this->board = *grid;
    this->sideToMove = *side;
    this->castlingRights = *rights;
    this->enPassantTarget = *enPassant;
    this->whiteKingSquare = kingSquares.value().first;
    this->blackKingSquare = kingSquares.value().second;
    return {};
}


std::expected<void, std::variant<FenError, BoardError>> Board::loadFromFen(const std::string_view fenString) {
    using LoadError = std::variant<FenError, BoardError>;

    return fen::parseSegments(fenString)
        .transform_error([](const FenError err) noexcept -> LoadError {
            return err;
        })
        .and_then([this](const fen::Segments& seg) noexcept {
            return this->loadFromFen(seg);
        });
}


std::expected<std::pair<Square, Square>, BoardError> Board::validatePosition(
    const BoardGrid &board,
    const Color sideToMove,
    const CastlingRights castlingRights,
    const Square enPassantTarget
) {
    using namespace board_config;
    int whiteKingCount = 0;
    int blackKingCount = 0;
    Square whiteKingSquare = NoSquare;
    Square blackKingSquare = NoSquare;

    for (Square sq = squares::A1; sq < SquareCount; ++sq) {
        const Piece pc = board[sq];
        if (piece::isEmpty(pc)) continue;

        // Checks if pawns are placed on 1st or 8th rank
        if ((rankOf(sq) == 0 || rankOf(sq) == 7)
            && (pc == piece::pieces::WhitePawn || pc == piece::pieces::BlackPawn))
            return std::unexpected(BoardError::PawnsOnEdgeRanks);

        if (pc == piece::pieces::WhiteKing) {
            whiteKingCount++;
            whiteKingSquare = sq;
            if (isSquareAttacked(board, sq, Color::Black) && sideToMove == Color::Black)
                return std::unexpected(BoardError::InvalidKingPosition);
        }
        else if (pc == piece::pieces::BlackKing) {
            blackKingCount++;
            blackKingSquare = sq;
            if (isSquareAttacked(board, sq, Color::White) && sideToMove == Color::White)
                return std::unexpected(BoardError::InvalidKingPosition);
        }

    }
    if (whiteKingCount != 1 && blackKingCount != 1) return std::unexpected(BoardError::WrongKingCount);
    if (!validCastlingRights(board, castlingRights)) return std::unexpected(BoardError::ImpossibleCastlingRights);
    if (!validEnPassant(board, enPassantTarget, sideToMove)) return std::unexpected(BoardError::ImpossibleEnPassantTarget);
    return std::pair(whiteKingSquare, blackKingSquare);
}

bool Board::isSquareAttacked(const BoardGrid &board, const Square square, const Color attacker) {
    using namespace board_config;
    assert(square < board_config::SquareCount && "Square out of bounds!");
    const u8 rank = rankOf(square);
    const u8 file = fileOf(square);
    // Helps separate white and black Pawns without increase in iterations
    constexpr int negativeDiagonals[][2] = {{-1, 1}, {-1,-1} };
    constexpr int positiveDiagonals[][2] = {{1, 1}, {1,-1}   };

    constexpr int lines[][2] =
        {
        {0, 1},
        {0, -1},
        {1, 0},
        {-1, 0}
    };

    constexpr int knightAttacks[][2] = {
        {1, 2},
        {1, -2},
        {2, 1},
        {2, -1},
        {-1, 2},
        {-1, -2},
        {-2, 1},
        {-2, -1}
    };

    for (const auto& kA : knightAttacks) {
        const int r = rank + kA[0];
        const int f = file + kA[1];
        if (!isOnBoard(r,f)) continue;
        const Piece pc = board[squareIndex(r,f)];
        if (piece::isEmpty(pc)) continue;
        if (piece::isAlly(pc, attacker)) {
            const PieceType type = piece::getType(pc);
            if (type == PieceType::Knight) return true;
        }
    }


    for (const auto& diagonal : negativeDiagonals) {
        int r = rank + diagonal[0];
        int f = file + diagonal[1];
        bool firstIter = true;
        while (isOnBoard(r,f)) {
            const Piece pc = board[squareIndex(r,f)];
            if (!piece::isEmpty(pc)) {
                if (piece::isAlly(pc, attacker)) {
                    const PieceType type = piece::getType(pc);
                    if (type == PieceType::Bishop || type == PieceType::Queen) return true;
                    if (firstIter && (type == PieceType::King || pc == piece::pieces::WhitePawn)) return true;
                }
                break;
            }
            r += diagonal[0];
            f += diagonal[1];
            firstIter = false;
        }
    }

    for (const auto& diagonal : positiveDiagonals) {
        int r = rank + diagonal[0];
        int f = file + diagonal[1];
        bool firstIter = true;
        while (isOnBoard(r,f)) {
            const Piece pc = board[squareIndex(r,f)];
            if (!piece::isEmpty(pc)) {
                if (piece::isAlly(pc, attacker)) {
                    const PieceType type = piece::getType(pc);
                    if (type == PieceType::Bishop || type == PieceType::Queen) return true;
                    if (firstIter && (type == PieceType::King || pc == piece::pieces::BlackPawn)) return true;
                }
                break;
            }
            r += diagonal[0];
            f += diagonal[1];
            firstIter = false;
        }
    }

    for (const auto& line : lines) {
        int r = rank + line[0];
        int f = file + line[1];
        bool firstIter = true;
        while (isOnBoard(r,f)) {
            const Piece pc = board[squareIndex(r,f)];
            if (!piece::isEmpty(pc)) {
                if (piece::isAlly(pc, attacker)) {
                    const PieceType type = piece::getType(pc);
                    if (type == PieceType::Rook || type == PieceType::Queen) return true;
                    if (firstIter && type == PieceType::King) return true;
                }
                break;
            }
            r += line[0];
            f += line[1];
            firstIter = false;
        }
    }
    return false;
}

bool Board::isSquareAttacked(const Square square, const Color attacker) const {
    return isSquareAttacked(this->board, square, attacker);
}


std::string Board::toString() const {
    std::string result;
    result.reserve(650);

    constexpr std::string_view rankBreak = "  +---+---+---+---+---+---+---+---+\n";

    for (int r = 7; r >= 0; r--) {
        const auto rank = static_cast<u8>(r);
        result += rankBreak;
        result.push_back(static_cast<char>(rank + '1'));
        for (u8 file = 0; file < 8; file++) {
            result += " | ";
            result.push_back(piece::toChar(pieceAt(rank, file)));
        }
        result += " |\n";
    }
    result += rankBreak;
    result += "    a   b   c   d   e   f   g   h\n\n";

    result += "Side: ";
    result += this->sideToMove == Color::White ? "White" : "Black";

    result += " | CastlingRights: ";
    if (this->castlingRights == CastlingRights::None) result.push_back('-');
    else {
        if (castling::has(this->castlingRights, CastlingRights::WhiteKing)) result.push_back('K');
        if (castling::has(this->castlingRights, CastlingRights::WhiteQueen)) result.push_back('Q');
        if (castling::has(this->castlingRights, CastlingRights::BlackKing)) result.push_back('k');
        if (castling::has(this->castlingRights, CastlingRights::BlackQueen)) result.push_back('q');
    }

    result += " | EnPassantTarget: ";
    if (this->enPassantTarget == board_config::NoSquare) result.push_back('-');
    else {
        result.push_back(static_cast<char>(this->enPassantTarget % 8 + 'a'));
        result.push_back(static_cast<char>(this->enPassantTarget / 8 + '1'));
    }
    return result;
}



