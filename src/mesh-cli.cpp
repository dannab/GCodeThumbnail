#include "mesh.hpp"
#include <chrono>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace {
void put(std::ofstream& f,unsigned n,int bytes){for(int i=0;i<bytes;++i)f.put(char((n>>(i*8))&255));}
int run(std::filesystem::path in,std::filesystem::path out,mesh::ViewMode mode){
    if(std::filesystem::file_size(in)>256ull*1024*1024)throw std::runtime_error("file too large");
    std::ifstream f(in,std::ios::binary);if(!f)throw std::runtime_error("cannot open input");std::string text((std::istreambuf_iterator<char>(f)),{});auto ext=in.extension().string();for(auto& c:ext)c=char(std::tolower(static_cast<unsigned char>(c)));if(ext!=".stl"&&ext!=".obj")throw std::runtime_error("expected STL or OBJ");auto start=std::chrono::steady_clock::now();auto result=mesh::render(text,ext==".stl"?mesh::Format::STL:mesh::Format::OBJ,256,mode);auto& im=result.image;auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::ofstream o(out,std::ios::binary);if(!o)throw std::runtime_error("cannot open output");o.put('B');o.put('M');put(o,54+im.width*im.height*4,4);put(o,0,4);put(o,54,4);put(o,40,4);put(o,im.width,4);put(o,unsigned(-int(im.height)),4);put(o,1,2);put(o,32,2);for(int i=0;i<6;++i)put(o,0,4);for(auto c:im.pixels)put(o,c,4);if(!o)throw std::runtime_error("write failed");std::cout<<result.triangles<<" triangles; "<<ms<<" ms render; "<<im.width<<"x"<<im.height<<"; camera "<<result.camera<<"; density selected "<<(result.densitySelected?"yes":"no")<<"\n";return 0;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t** argv){
#else
int main(int argc,char** argv){
#endif
    try{if(argc!=3&&argc!=4){std::cerr<<"Usage: mesh-render input.stl/obj output.bmp [--base|--angles|--top|--bottom|--detail|--density]\n";return 2;}
        auto mode=mesh::ViewMode::AutoAngles;
        if(argc==4){
            std::filesystem::path option(argv[3]);
            if(option=="--base")mode=mesh::ViewMode::AutoBase;
            else if(option=="--angles")mode=mesh::ViewMode::AutoAngles;
            else if(option=="--top")mode=mesh::ViewMode::FixedTop;
            else if(option=="--bottom")mode=mesh::ViewMode::FixedBottom;
            else if(option=="--detail")mode=mesh::ViewMode::Detail;
            else if(option=="--density")mode=mesh::ViewMode::Density;
            else return 2;
        }
        return run(argv[1],argv[2],mode);}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}
}
