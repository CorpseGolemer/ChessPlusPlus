#pragma once

#include <string_view>
#include <array>
#include <charconv>
#include <expected>

#include "game/Castling.h"
#include "game/Piece.h"
#include "game/Square.h"

namespace chess {

    enum class FenError : u8 {
        // common
        InvalidSegmentLength,
        CharacterUndefined,
        InvalidInput,

        // parseSegments
        InvalidSegmentCount,

        // parsePosition
        InvalidRankCount,
        AdjacentNumbers,
        RankCorrupted,

        // parseCastlingRights
        WrongCastlingRightsLayout,

        // parseEnPassant
        WrongEnPassant
    };

    namespace fen {

        inline constexpr std::size_t SegmentCount = 6;
        inline constexpr std::size_t MinimalSegmentCount = 4;

        inline constexpr std::string_view StartingPosition = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

        struct Segments {
            std::array<std::string_view, SegmentCount> fields{};
            std::size_t count = 0;

            [[nodiscard]] constexpr std::string_view placement() const noexcept { return fields[0]; }
            [[nodiscard]] constexpr std::string_view sideToMove() const noexcept { return fields[1]; }
            [[nodiscard]] constexpr std::string_view castlingRights() const noexcept { return fields[2]; }
            [[nodiscard]] constexpr std::string_view enPassant() const noexcept { return fields[3]; }
            [[nodiscard]] constexpr std::string_view halfMove() const noexcept { return fields[4]; }
            [[nodiscard]] constexpr std::string_view fullMove() const noexcept { return fields[5]; }
        };

        namespace detail {
            [[nodiscard]] constexpr bool isAsciiSpace(const char c) noexcept {
                return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
            }
        }

        /// \brief Splits FEN into whitespace-separated segments
        /// \param fenString Chess position written in Forsyth–Edwards Notation
        /// \note Views inside Segments are valid only as long as fenString is alive
        [[nodiscard]] constexpr std::expected<Segments, FenError> parseSegments(const std::string_view fenString) noexcept {
            Segments seg;
            std::size_t start = 0;

            while (start < fenString.size()) {
                while (start < fenString.size() && detail::isAsciiSpace(fenString[start])) {
                    ++start;
                }

                if (start >= fenString.size()) {
                    break;
                }

                std::size_t end = start;
                while (end < fenString.size() && !detail::isAsciiSpace(fenString[end])) {
                    ++end;
                }

                if (seg.count >= SegmentCount) {
                    return std::unexpected(FenError::InvalidSegmentCount);
                }

                seg.fields[seg.count++] = fenString.substr(start, end - start);
                start = end;
            }

            if (seg.count < MinimalSegmentCount) {
                return std::unexpected(FenError::InvalidSegmentCount);
            }
            return seg;
        }

        /// \brief Sets position on board from given fen segment
        /// \param placement Part of the fen containing info about piece placement
        [[nodiscard]] constexpr std::expected<BoardGrid, FenError> parsePosition(const std::string_view placement) noexcept {
            if (placement.empty()) {
                return std::unexpected(FenError::InvalidSegmentLength);
            }
            BoardGrid grid{};
            std::size_t start = 0;
            u8 rank = 7;
            u8 ranksParsed = 0;

            while (start < placement.size()) {
                u8 file = 0;
                bool wasDigit = false;

                while (start < placement.size() && placement[start] != '/') {
                    const char chr = placement[start];

                    if (file >= 8) { // Rank exceeds 8 squares (squareIndex needs: rank < 8, file < 8)
                        return std::unexpected(FenError::RankCorrupted);
                    }

                    if (const Piece p = piece::fromChar(chr); piece::isEmpty(p)) {
                        if (chr >= '1' && chr <= '8') {
                            if (wasDigit) {
                                return std::unexpected(FenError::AdjacentNumbers);
                            }
                            file += static_cast<u8>(chr - '0');
                            wasDigit = true;
                        }
                        else {
                            return std::unexpected(FenError::CharacterUndefined);
                        }
                    }
                    else {
                        grid[squareIndex(rank, file)] = p;
                        file++;
                        wasDigit = false;
                    }
                    start++;
                }
                if (file != 8) {
                    return std::unexpected(FenError::RankCorrupted);
                }
                ranksParsed++; // '8/8/8/8/8/8/8/' that incorrect fen would pass if not for ranksParsed counter
                if (start >= placement.size()) break;
                if (rank == 0) { // if outside this loop would handle this situation
                    return std::unexpected(FenError::InvalidRankCount);
                }
                rank--;
                start++;
            }

            if (ranksParsed != 8) {
                return std::unexpected(FenError::InvalidRankCount);
            }

            return grid;
        }

        /// \brief Parses active color segment into a Color
        [[nodiscard]] constexpr std::expected<Color, FenError> parseSideToMove(const std::string_view sideToMove) noexcept {
            if (sideToMove.size() != 1) {
                return std::unexpected(FenError::InvalidSegmentLength);
            }
            switch (sideToMove[0]) {
                case 'b': {
                    return Color::Black;
                }
                case 'w': {
                    return Color::White;
                }
                default: {
                    return std::unexpected(FenError::CharacterUndefined);
                }
            }
        }

        /// \brief Parses castling rights segment into a CastlingRights
        [[nodiscard]] constexpr std::expected<CastlingRights, FenError> parseCastlingRights(const std::string_view castlingRights) noexcept {
            auto tempCastlingRights = CastlingRights::None;
            unsigned char lastChar = 0;
            std::size_t start = 0;

            if (castlingRights.empty()) {
                return std::unexpected(FenError::InvalidSegmentLength);
            }

            while (start < castlingRights.size()) {
                const char chr = castlingRights[start];
                const CastlingRights rights = castling::fromChar(chr);

                if (rights == CastlingRights::None) {
                    if (start == 0 && chr == '-' && castlingRights.size() == 1) {
                        return CastlingRights::None;
                    }
                    return std::unexpected(FenError::CharacterUndefined);
                }
                if (chr > lastChar) { // This condition ensures that the order is maintained and there are no duplicates
                    lastChar = chr;
                    tempCastlingRights = castling::with(tempCastlingRights, rights);
                }
                else {
                    return std::unexpected(FenError::WrongCastlingRightsLayout);
                }
                start++;
            }

            return tempCastlingRights;
        }

        /// \brief Parses enPassant segment into a square
        [[nodiscard]] constexpr std::expected<Square, FenError> parseEnPassant(const std::string_view enPassant) noexcept {
            if (enPassant.empty()) {
                return std::unexpected(FenError::InvalidSegmentLength);
            }
            if (enPassant.size() == 1) {
                if (enPassant[0] == '-') {
                    return NoSquare;
                }
                return std::unexpected(FenError::CharacterUndefined);
            }
            if (enPassant.size() == 2) {
                const char file = enPassant[0];
                const char rank = enPassant[1];
                if (file < 'a' || file > 'h') {  // Only small letters from a to h
                    return std::unexpected(FenError::WrongEnPassant);
                }
                if (rank != '3' && rank != '6') { // Only 3rd and 6th rank are acceptable
                    return std::unexpected(FenError::WrongEnPassant);
                }
                return squareIndex(static_cast<u8>(rank - '1'), static_cast<u8>(file - 'a'));
            }
            return std::unexpected(FenError::InvalidSegmentLength);
        }

        /// \brief Parses halfMove segment into a number
        /// \note halfMove.empty() not returning std::unexpected is valid behaviour
        [[nodiscard]] constexpr std::expected<u64, FenError> parseHalfMove(const std::string_view halfMove) noexcept {
            if (halfMove.empty()) {
                return 0;
            }

            u64 temp = 0;
            if (const auto [ptr, err]
                = std::from_chars(halfMove.data(), halfMove.data() + halfMove.size(), temp);
                err != std::errc() || ptr != halfMove.data() + halfMove.size()) {

                return std::unexpected(FenError::InvalidInput);
                }
            return temp;
        }

        /// \brief Parses fullMove segment into a number
        /// \note fullMove.empty() not returning std::unexpected is valid behaviour
        [[nodiscard]] constexpr std::expected<u64, FenError> parseFullMove(const std::string_view fullMove) noexcept {
            if (fullMove.empty()) {
                return 1;
            }

            u64 temp = 0;
            if (const auto [ptr, err]
                = std::from_chars(fullMove.data(), fullMove.data() + fullMove.size(), temp);
                err != std::errc() || ptr != fullMove.data() + fullMove.size()) {

                return std::unexpected(FenError::InvalidInput);
                }
            if (temp == 0) {
                return std::unexpected(FenError::InvalidInput);
            }
            return temp;
        }


        struct ParsedFen {
            BoardGrid board;
            Color sideToMove;
            CastlingRights castlingRights;
            Square enPassantSquare;
            u64 halfMove, fullMove;
        };

        /// \brief Parses an entire FEN string
        /// \return ParsedFen struct on success, or FenError on failure
        [[nodiscard]] constexpr std::expected<ParsedFen, FenError> parse(const std::string_view fen) noexcept {
            const auto segs = parseSegments(fen);
            if (!segs) return std::unexpected(segs.error());

            const auto position = parsePosition(segs->placement());
            if (!position) return std::unexpected(position.error());

            const auto sideToMove = parseSideToMove(segs->sideToMove());
            if (!sideToMove) return std::unexpected(sideToMove.error());

            const auto castlingRights = parseCastlingRights(segs->castlingRights());
            if (!castlingRights) return std::unexpected(castlingRights.error());

            const auto enPassantSquare = parseEnPassant(segs->enPassant());
            if (!enPassantSquare) return std::unexpected(enPassantSquare.error());

            const auto halfMove = parseHalfMove(segs->halfMove());
            if (!halfMove) return std::unexpected(halfMove.error());

            const auto fullMove = parseFullMove(segs->fullMove());
            if (!fullMove) return std::unexpected(fullMove.error());

            return ParsedFen(position.value(), sideToMove.value(), castlingRights.value(),
                enPassantSquare.value(), halfMove.value(), fullMove.value());
        }
    }
}