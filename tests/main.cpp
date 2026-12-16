#include "TestUtils.h"
#include "fen_parsing_tests/FenParserTests.h"
#include "fen_parsing_tests/PositionValidationTests.h"

int main() {
    const std::filesystem::path testDir = TEST_DATA_DIR;
    const std::string content = loadTestFile(testDir / "lichess_db_puzzle_fens.txt");

    const bool valid = testValidFens(content);
    if (!valid) return 1;

    runAsserts();
    if (!testValidation(content)) return 1;

    return 0;
}
