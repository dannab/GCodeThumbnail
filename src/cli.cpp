#include "core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace {
void put(std::ofstream& f,unsigned n,int bytes){for(int i=0;i<bytes;++i)f.put(char((n>>(i*8))&255));}
int run(std::filesystem::path in,std::filesystem::path out){
    if(std::filesystem::file_size(in)>64ull*1024*1024)throw std::runtime_error("file too large");
    std::ifstream f(in,std::ios::binary);if(!f)throw std::runtime_error("cannot open input");std::string text((std::istreambuf_iterator<char>(f)),{});auto p=gc::parse(text);auto im=gc::render(p,256);if(im.pixels.empty())throw std::runtime_error(p.unsupported?"unsupported G-code":"no cutting path");
    std::ofstream o(out,std::ios::binary);if(!o)throw std::runtime_error("cannot open output");o.put('B');o.put('M');put(o,54+im.width*im.height*4,4);put(o,0,4);put(o,54,4);put(o,40,4);put(o,im.width,4);put(o,unsigned(-int(im.height)),4);put(o,1,2);put(o,32,2);for(int i=0;i<6;++i)put(o,0,4);for(auto c:im.pixels)put(o,c,4);if(!o)throw std::runtime_error("write failed");std::cout<<p.total<<" segments; "<<im.width<<"x"<<im.height<<"\n";return 0;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t** argv){
#else
int main(int argc,char** argv){
#endif
    try{if(argc!=3){std::cerr<<"Usage: gct-render input.nc output.bmp\n";return 2;}return run(argv[1],argv[2]);}catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}
}
