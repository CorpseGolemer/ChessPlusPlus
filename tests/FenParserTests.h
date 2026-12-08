#pragma once

#include <filesystem>

std::string loadTestFile(const std::filesystem::path& path);

bool testValidFens(const std::string& content, bool verbose = true);