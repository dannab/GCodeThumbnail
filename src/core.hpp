#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
namespace gc {
struct Point { double x=0,y=0,z=0,a=0; };
struct Segment { Point p,q; };
struct Path {
    std::vector<Segment> lines;
    double minU=0,maxU=0,minV=0,maxV=0,minZ=0,maxZ=0;
    std::uint64_t total=0;
    bool rotary=false, unsupported=false;
};
struct Image { unsigned width=0,height=0; std::vector<std::uint32_t> pixels; }; // 0xffRRGGBB
Path parse(std::string_view text);
Image render(const Path& path,unsigned size);
}
