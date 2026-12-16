cmake_minimum_required(VERSION 3.31)
project(ChessPlusPlus LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_library(ChessCore STATIC
        # GAME
        src/game/Board.h
        src/game/Board.cpp
        src/game/Castling.h
        src/game/Piece.h
        src/game/Square.h
        src/game/Variant.h

        # FEN
        src/fen/FenParser.h

        # UTILS
        src/utils/Types.h
)

target_include_directories(ChessCore PUBLIC src)
target_compile_features(ChessCore PUBLIC cxx_std_23)

add_executable(ChessPlusPlus src/main.cpp
        src/utils/Logger.h
        src/utils/Logger.cpp)
target_link_libraries(ChessPlusPlus PRIVATE ChessCore)

enable_testing()

add_executable(ChessCoreTests
        tests/main.cpp
        tests/TestUtils.h
        tests/fen_parsing_tests/FenParserTests.cpp
        tests/fen_parsing_tests/FenParserTests.h
        tests/fen_parsing_tests/PositionValidationTests.h
        tests/fen_parsing_tests/PositionValidationTests.cpp
)
target_include_directories(ChessCoreTests PUBLIC src)
target_link_libraries(ChessCoreTests PRIVATE ChessCore)
target_compile_definitions(ChessCoreTests PRIVATE
        TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/data")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ChessCore PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(ChessPlusPlus PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(ChessCoreTests PRIVATE -Wall -Wextra -Wpedantic)
endif ()

add_test(NAME ChessCoreTests COMMAND ChessCoreTests)