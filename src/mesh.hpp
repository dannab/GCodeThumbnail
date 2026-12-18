#pragma once
#include "core.hpp"
namespace mesh {
enum class Format { STL, OBJ };
struct Result {
    gc::Image image;
    std::uint64_t triangles=0;
};
Result render(std::string_view bytes, Format format, unsigned size);
}
