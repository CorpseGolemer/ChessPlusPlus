#pragma once

#include <string>
#include <filesystem>
#include <fstream>
#include <stdexcept>

inline std::string loadTestFile(const std::filesystem::path& path) {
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
