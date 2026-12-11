#include "TestUtils.h"
#include "FenParserTests.h"

int main() {
    const std::filesystem::path testDir = TEST_DATA_DIR;
    const std::string content = loadTestFile(testDir / "lichess_fen_sample.txt");

    const bool valid = testValidFens(content);
    if (!valid) return 1;

    return 0;
}
