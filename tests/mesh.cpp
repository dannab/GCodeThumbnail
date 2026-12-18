#include "mesh.hpp"
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
void put(std::string& s,uint32_t v){for(int i=0;i<4;i++)s+=char(v>>(8*i));}
void f(std::string& s,float v){uint32_t u;std::memcpy(&u,&v,4);put(s,u);}
void vertex(std::string& s,float x,float y,float z){f(s,x);f(s,y);f(s,z);}
void triangle(std::string& s,float x,float y,float h,bool flip){
    vertex(s,0,0,1);
    vertex(s,x,y,0);
    if(!flip){vertex(s,x+h,y,0);vertex(s,x+h,y+h,0);}
    else {vertex(s,x+h,y+h,0);vertex(s,x,y+h,0);}
    s.append(2,'\0');
}
int main(){
    using namespace mesh;
    auto a=render("solid t\nfacet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\nendloop\nendfacet\nendsolid t\n",Format::STL,128);
    auto o=render("v 0 0 0\nv 1 0 0\nv 0 1 0\nf -3/1 -2/2 -1/3\n",Format::OBJ,128);
    check(a.triangles==1&&a.image.pixels==o.image.pixels,"STL OBJ equivalence");
    auto reversed=render("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 3 2 1\n",Format::OBJ,128);
    check(a.image.pixels==reversed.image.pixels,"two-sided render");
    auto quad=render("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n",Format::OBJ,256);
    check(quad.triangles==2,"quad triangulation");
    try{render("v 0 0 0\nf 1 2 3\n",Format::OBJ,128);throw 0;}catch(std::runtime_error const&){}
    for(int n:{71,224,707,1000}){
        unsigned count=2u*n*n;
        std::string s(80,'\0');s.replace(0,5,"solid");put(s,count);s.reserve(84ull+50ull*count);
        for(int y=0;y<n;y++)for(int x=0;x<n;x++){triangle(s,float(x),float(y),1,false);triangle(s,float(x),float(y),1,true);}
        auto t=std::chrono::steady_clock::now();auto r=render(s,Format::STL,256);
        double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
        check(r.triangles==count&&r.image.pixels==quad.image.pixels,"dense planar mesh matches two triangles");
        std::cout<<count<<" triangles: "<<ms<<" ms (in-memory binary STL)\n";
    }
    std::cout<<"mesh tests passed\n";
}
