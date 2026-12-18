#pragma once
#include "core.hpp"
namespace mesh {
enum class Format { STL, OBJ };
struct Result {
    gc::Image image;
    std::uint64_t triangles=0;
    int camera=0; // 0 standard, 1 opposite azimuth, 2 below
};
Result render(std::string_view bytes, Format format, unsigned size);
}
