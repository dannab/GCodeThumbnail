#pragma once
#include "core.hpp"
namespace mesh {
enum class Format { STL, OBJ };
enum class ViewMode { Detail, Density, FixedTop, FixedBottom };
struct Result {
    gc::Image image;
    std::uint64_t triangles=0;
    int camera=0; // 0 standard, 1 opposite azimuth, 2 below, 3 opposite below
    bool densitySelected=false;
};
Result render(std::string_view bytes, Format format, unsigned size, ViewMode mode=ViewMode::Detail);
}
