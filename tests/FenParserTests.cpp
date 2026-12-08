#include <filesystem>
#include <fstream>
#include <cassert>
#include <ranges>
#include <iostream>

#include "../src/fen/FenParser.h"
#include "FenParserTests.h"

using namespace fen;

std::string loadTestFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file " + path.string());
    }

    const auto size = std::filesystem::file_size(path);
    std::string content;
    content.resize_and_overwrite(size, [&](char* buf, const std::size_t n) {
        file.read(buf, static_cast<std::streamsize>(n));
        return static_cast<std::size_t>(file.gcount());
    });
    return content;
}

bool testValidFens(const std::string& content, const bool verbose) {
    std::size_t fens = 0;
    std::size_t validFens = 0;
    std::uint64_t sink = 0; // prevents code deletion by Release code optimizer

    const auto start = std::chrono::steady_clock::now();

    for (auto lineRange : content | std::ranges::views::split('\n')) {
        std::string_view line(lineRange);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (line.empty()) continue;
        fens++;

        const auto segments = parseSegments(line);
        if (!segments) continue;

        const auto position = parsePosition(segments->placement());
        if (!position) continue;

        const auto sideToMove = parseSideToMove(segments->sideToMove());
        if (!sideToMove) continue;

        const auto castlingRights = parseCastlingRights(segments->castlingRights());
        if (!castlingRights) continue;

        const auto enPassantTarget = parseEnPassant(segments->enPassant());
        if (!enPassantTarget) continue;

        const auto halfMove = parseHalfMove(segments->halfMove());
        if (!halfMove) continue;

        const auto fullMove = parseFullMove(segments->fullMove());
        if (!fullMove) continue;

        sink += *halfMove + *fullMove;
        validFens++;
    }

    const auto end = std::chrono::steady_clock::now();
    const auto totalTime = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    if (verbose) {
        if (fens > 0 && sink != UINT64_MAX) {
            const double avgNs = static_cast<double>(totalTime) / static_cast<double>(fens);
            const double fensPerSec = static_cast<double>(fens) * 1e9 / static_cast<double>(totalTime);
            std::cout << std::format("Parsed {}/{} FENs | Total: {:.2f} ms | Avg: {:.1f} ns/FEN | Throughput: {:.2f}M FEN/s",
                validFens, fens, totalTime / 1e6, avgNs, fensPerSec / 1e6);
        }
    }
    return validFens == fens;
}

constexpr bool fails(const auto& r, FenError e) {return !r.has_value() && r.error() == e;}

// parseSegments
static_assert(fails(parseSegments(""),                                      FenError::InvalidSegmentCount));
static_assert(fails(parseSegments(" \t\n\r"),                               FenError::InvalidSegmentCount));
static_assert(fails(parseSegments("a b c"),                                 FenError::InvalidSegmentCount));
static_assert(fails(parseSegments("a b c d e f g h"),                       FenError::InvalidSegmentCount));
static_assert(parseSegments("a b c d")->count == 4);
static_assert(parseSegments("a b c d e f")->count == 6);
static_assert(parseSegments("  a \t b\n\n c   d  \r\n")->count == 4);
static_assert(parseSegments("  a b c d")->placement() == "a");
static_assert(parseSegments(StartingPosition)->count == 6);
static_assert(parseSegments("a b c d")->halfMove().empty());

// parsePosition
static_assert(fails(parsePosition(""),                                     FenError::InvalidSegmentLength));
static_assert(parsePosition("8/8/8/8/8/8/8/8").has_value());
static_assert(parsePosition("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR")->at(board_config::squareIndex(7,0)) == piece::fromChar('r'));
static_assert(parsePosition("4k3/8/8/8/8/8/8/4K3")->at(board_config::squareIndex(0,4)) == piece::fromChar('K'));

static_assert(fails(parsePosition("8/8/8/8/8/8/8"),                        FenError::InvalidRankCount));
static_assert(fails(parsePosition("8/8/8/8/8/8/8/"),                       FenError::InvalidRankCount));
static_assert(fails(parsePosition("8/8/8/8/8/8/8/8/8"),                    FenError::InvalidRankCount));
static_assert(fails(parsePosition("8/8/8/8/8/8/8/8/"),                     FenError::InvalidRankCount));

static_assert(fails(parsePosition("/8/8/8/8/8/8/8"),                       FenError::RankCorrupted));
static_assert(fails(parsePosition("8//8/8/8/8/8/8"),                       FenError::RankCorrupted));
static_assert(fails(parsePosition("7/8/8/8/8/8/8/8"),                      FenError::RankCorrupted));
static_assert(fails(parsePosition("p8/8/8/8/8/8/8/8"),                     FenError::RankCorrupted));
static_assert(fails(parsePosition("8p/8/8/8/8/8/8/8"),                     FenError::RankCorrupted));
static_assert(fails(parsePosition("ppppppppp/8/8/8/8/8/8/8"),              FenError::RankCorrupted));
/// \note FenError::RankCorrupted will be faster than FenError::AdjacentNumbers
static_assert(fails(parsePosition("81/8/8/8/8/8/8/8"),                     FenError::RankCorrupted));

static_assert(fails(parsePosition("44/8/8/8/8/8/8/8"),                     FenError::AdjacentNumbers));
static_assert(fails(parsePosition("8/8/8/8/71/8/8/8"),                     FenError::AdjacentNumbers));
static_assert(fails(parsePosition("8/8/8/8/8/8/8/62"),                     FenError::AdjacentNumbers));

static_assert(fails(parsePosition("0/8/8/8/8/8/8/8"),                      FenError::CharacterUndefined));
static_assert(fails(parsePosition("8/8/8/8/8/9/8/8"),                      FenError::CharacterUndefined));
static_assert(fails(parsePosition("8/8/t7/8/8/8/8/8"),                     FenError::CharacterUndefined));
static_assert(fails(parsePosition("8/8/7 /8/8/8/8/8"),                     FenError::CharacterUndefined));

// parseSideToMove
static_assert(parseSideToMove("w") == Color::White);
static_assert(parseSideToMove("b") == Color::Black);
static_assert(fails(parseSideToMove(""),                                            FenError::InvalidSegmentLength));
static_assert(fails(parseSideToMove("wb"), FenError::InvalidSegmentLength));
static_assert(fails(parseSideToMove("W"),  FenError::CharacterUndefined));
static_assert(fails(parseSideToMove("-"),  FenError::CharacterUndefined));

// parseCastlingRights
static_assert(parseCastlingRights("-") == CastlingRights::None);
static_assert(parseCastlingRights("KQkq") == CastlingRights::All);
static_assert(parseCastlingRights("K").has_value());
static_assert(parseCastlingRights("Kq").has_value());
static_assert(parseCastlingRights("kq").has_value());
static_assert(fails(parseCastlingRights(""),                                        FenError::InvalidSegmentLength));
static_assert(fails(parseCastlingRights("KK"),                                      FenError::WrongCastlingRightsLayout));
static_assert(fails(parseCastlingRights("QK"),                                      FenError::WrongCastlingRightsLayout));
static_assert(fails(parseCastlingRights("kK"),                                      FenError::WrongCastlingRightsLayout));
static_assert(fails(parseCastlingRights("qkQK"),                                    FenError::WrongCastlingRightsLayout));
static_assert(fails(parseCastlingRights("--"),                                      FenError::CharacterUndefined));
static_assert(fails(parseCastlingRights("K-"),                                      FenError::CharacterUndefined));
static_assert(fails(parseCastlingRights("-K"),                                      FenError::CharacterUndefined));
static_assert(fails(parseCastlingRights("X"),                                       FenError::CharacterUndefined));
static_assert(fails(parseCastlingRights("KQkqK"),                                   FenError::WrongCastlingRightsLayout));

// parseEnPassant
static_assert(parseEnPassant("-")  == board_config::NoSquare);
static_assert(parseEnPassant("a3") == board_config::squareIndex(2, 0));
static_assert(parseEnPassant("h6") == board_config::squareIndex(5, 7));
static_assert(fails(parseEnPassant(""),                                             FenError::InvalidSegmentLength));
static_assert(fails(parseEnPassant("e33"),                                          FenError::InvalidSegmentLength));
static_assert(fails(parseEnPassant("e"),                                            FenError::CharacterUndefined));
static_assert(fails(parseEnPassant("x"),                                            FenError::CharacterUndefined));
static_assert(fails(parseEnPassant("e4"),                                           FenError::WrongEnPassant));
static_assert(fails(parseEnPassant("e2"),                                           FenError::WrongEnPassant));
static_assert(fails(parseEnPassant("e1"),                                           FenError::WrongEnPassant));
static_assert(fails(parseEnPassant("i3"),                                           FenError::WrongEnPassant));
static_assert(fails(parseEnPassant("E3"),                                           FenError::WrongEnPassant));
static_assert(fails(parseEnPassant("--"),                                           FenError::WrongEnPassant));
static_assert(fails(parseEnPassant("3e"),                                           FenError::WrongEnPassant));

// parseHalfMove
static_assert(parseHalfMove("")  == 0);
static_assert(parseHalfMove("0") == 0);
static_assert(parseHalfMove("99") == 99);
static_assert(parseHalfMove("007") == 7);
static_assert(parseHalfMove("18446744073709551615") == UINT64_MAX);
static_assert(fails(parseHalfMove("18446744073709551616"), FenError::InvalidInput));
static_assert(fails(parseHalfMove("-1"),  FenError::InvalidInput));
static_assert(fails(parseHalfMove("+1"),  FenError::InvalidInput));
static_assert(fails(parseHalfMove("1a"),  FenError::InvalidInput));
static_assert(fails(parseHalfMove("a1"),  FenError::InvalidInput));
static_assert(fails(parseHalfMove("1.0"), FenError::InvalidInput));
static_assert(fails(parseHalfMove("-"),   FenError::InvalidInput));

// parseFullMove
static_assert(parseFullMove("")  == 1);
static_assert(parseFullMove("1") == 1);
static_assert(parseFullMove("120") == 120);
static_assert(fails(parseFullMove("0"),   FenError::InvalidInput));
static_assert(fails(parseFullMove("00"),  FenError::InvalidInput));
static_assert(fails(parseFullMove("-1"),  FenError::InvalidInput));
static_assert(fails(parseFullMove("1x"),  FenError::InvalidInput));
static_assert(fails(parseFullMove("18446744073709551616"), FenError::InvalidInput));