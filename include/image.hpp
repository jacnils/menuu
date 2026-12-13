#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Bitmap {
    int w{};
    int h{};
    std::vector<std::uint32_t> pixels{};
};

std::optional<Bitmap> load_bitmap(const std::string& path, int max_w, int max_h);
std::shared_ptr<const Bitmap> get_bitmap(const std::string& path, int max_w, int max_h);
