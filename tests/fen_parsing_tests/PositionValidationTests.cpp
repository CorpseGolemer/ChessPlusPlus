#include "PositionValidationTests.h"

#include <string_view>
#include <cassert>
#include <iostream>
#include <ranges>

#include "fen/FenParser.h"
#include "game/Board.h"

using namespace chess;

namespace {
    bool checkValid(const std::string_view fen) {
        const auto parsed = fen::parse(fen);
        if (!parsed) return false;

        return Board::validatePosition(
            parsed->board,
            parsed->sideToMove,
            parsed->castlingRights,
            parsed->enPassantSquare
        ).has_value();
    }
}

void runAsserts() {
    assert(checkValid(fen::StartingPosition) && "");

    assert(!checkValid("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQ1BNR w KQkq - 0 1")); // no white king
    assert(!checkValid("rnbkkknr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")); // 3 black kings
    assert(!checkValid("4k3/8/8/8/8/8/8/4R1K1 w - - 0 1")); // black king on check and white to move
    assert(checkValid("4k3/8/8/8/8/8/8/4R1K1 b - - 0 1")); // black king on check and black to move

    assert(!checkValid("P3k3/8/8/8/8/8/8/4K3 w - - 0 1")); // Pawn on 8th rank
    assert(!checkValid("4k3/8/8/8/8/8/8/4K2p w - - 0 1")); // Pawn in 1st rank

    assert(!checkValid("r3k2r/8/8/8/8/8/8/R3K3 w KQkq - 0 1")); // Kingside castling is option for white despite no rook on H8

    assert(!checkValid("4k3/8/8/8/8/8/8/4K3 b - e3 0 1")); // EnPassantTarget on e3 but no pawn on e4

    assert(!checkValid("8/8/8/4k3/4K3/8/8/8 w - - 0 1")); // Gay kings (no tile of separation between them)

    assert(!checkValid("4k3/8/8/8/8/8/8/4K2R w Q - 0 1")); // Impossible queenside castling for white

    std::cout << "Asserts passed!\n";
}

bool testValidation(const std::string& content) {
    std::size_t fens = 0;
    std::size_t validFens = 0;

    for (auto lineRange : content | std::ranges::views::split('\n')) {
        const std::string_view line(lineRange);

        if (line.empty()) continue;
        fens++;
        if(checkValid(line)) validFens++;
    }

    std::cout << std::format("Parsed {}/{} FENs\n", validFens, fens);
    return validFens == fens;
}