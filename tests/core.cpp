#include "core.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
void check(bool v,const char* m){if(!v)throw std::runtime_error(m);}
int main(){try{
    auto p=gc::parse("G21 G90\nG0 X0 Y0 Z5\nG1 Z-2 F100\nX10\nY10\nX0\nY0\nG0 Z1000\nM30\n");
    check(p.total==4&&p.minZ==-2&&p.maxZ==-2,"modal & no rapids");auto im=gc::render(p,96);check(!im.pixels.empty()&&im.width<=96&&im.height<=96,"image");
    auto c=gc::parse("G0 X10 Y0\nG3 X10 Y0 I-10 J0\n");check(c.total==72&&!c.unsupported,"full circle");check(c.minU < -9.9&&c.maxU>9.9,"circle bounds");
    auto r=gc::parse("G0 X0 Y0\nG2 X10 Y0 R-10\n");check(r.total>36,"major arc");
    auto a=gc::parse("G0 X0 Y0 Z10 A0\nG1 A360\nG92 A0\nG1 A360 X20\n");check(a.rotary&&a.total==120&&std::abs(a.lines.back().q.x-20)<1e-8,"rotary reset");
    auto reset=gc::parse("G90 G21\nG10 L20 P0 A0\nG0 X0 Y0 Z10\nG1 X1 A90\ng10l20p0a0\nG1 X2 A90\n");
    check(!reset.unsupported&&reset.total==30&&std::abs(reset.lines.back().q.z+10)<1e-8,"G10 rotary zero preserves physical angle");
    auto col=gc::parse("G90 G21\nG10 L20 P0 A0\nG0 X0 Y100 Z10\nG1 Y0 A360\nG10 L20 P0 A0\nG1 Y100 A360\n");
    check(!col.unsupported&&col.total==120&&std::abs(col.lines[29].q.y-50)<1e-8&&std::abs(col.lines[29].q.z+10)<1e-8,"longitudinal Y rotary inference");
    auto shortY=gc::parse("G0 X0.0005 Y0 Z100\nG1 Y2 A90\n");
    check(shortY.total==15&&std::abs(shortY.lines.back().q.y-2)<1e-8&&std::abs(shortY.lines.back().q.x+100)<1e-8,"short Y rotary path with rounding");
    auto shortX=gc::parse("G0 X0 Y0 Z100\nG1 X2 A90\n");
    check(shortX.total==15&&std::abs(shortX.lines.back().q.x-2)<1e-8&&std::abs(shortX.lines.back().q.y-100)<1e-8,"X rotary path");
    auto mixed=gc::parse("G0 X0 Y0 Z10\nG1 Y20 A90\nG1 X2\n");
    check(std::abs(mixed.lines.back().q.x-2)<1e-8,"mixed XY keeps X default");
    auto indexed=gc::parse("G0 X0 Y0 Z10 A90\nG1 Y5\n");
    check(indexed.rotary&&std::abs(indexed.lines.back().q.x+10)<1e-8&&std::abs(indexed.lines.back().q.y-5)<1e-8,"indexed Y rotary path");
    auto offsets=gc::parse("G0 X0 Y0 Z10\nG1 X1 A90\nG10 L20 P0 A0\nG92 A45\nG92.1\nG1 X2 A90\n");
    check(!offsets.unsupported&&offsets.total==30&&std::abs(offsets.lines.back().q.z+10)<1e-8,"G92.1 preserves G10 work offset");
    check(gc::parse("G10 L20 P1 X0\nG0 X0\nG1 X10\n").unsupported,"other G10 remains unsupported");
    auto q=gc::parse("G20 G91\nG0 X0 Y0\nG1 X1\nY1\n");check(q.total==2&&std::abs(q.lines.back().q.y-25.4)<1e-8,"inch incremental");
    auto d=gc::parse("G0 Z20\nG81 X1 Y2 Z-5 R1\nX5 Y7\nG80\n");check(d.total==2&&d.minZ==-5,"drill");
    auto b=gc::parse("G0 X0\nG1 X10\nG5 X3\n");check(b.unsupported&&b.lines.empty(),"unsupported");
    check(gc::parse("G0 Z10\nG1 Z-4\n").total==1,"vertical-only fallback");
    check(gc::parse("G0 X1\nG0 Y1\n").lines.empty(),"rapids only");
    check(gc::parse("(comment)\ng00x0y0z0\ng01x+10.5y-2 ;comment\n").total==1,"compact words");
    check(gc::parse("G0 X0\nG1 X#1\n").unsupported,"macro");
    std::cout<<"Core tests passed\n";return 0;
}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}}

