#pragma once
#include "core.hpp"
namespace mesh {
enum class Format { STL, OBJ };
enum class ViewMode { Detail, Density, FixedTop, FixedBottom, AutoBase, AutoAngles };
struct Result {
    gc::Image image;
    std::uint64_t triangles=0;
    int camera=0; // 0..3 legacy; 10+4*up+angle for base experiment
    bool densitySelected=false;
};
Result render(std::string_view bytes, Format format, unsigned size, ViewMode mode=ViewMode::Detail);
}
