#include "FenParserTests.h"

int main() {
    const std::filesystem::path testDir = TEST_DATA_DIR;
    const std::string content = loadTestFile(testDir / "lichess_fen_sample.txt");
    for (int i=0; i<2000; i++) { // warmup
        testValidFens(content, false);
    }
    const bool valid = testValidFens(content);

    if (!valid) return 1;

    return 0;
}
