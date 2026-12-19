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
    // Thin plaques: the +Z side is planar; a tessellated relief is on -Z.
    auto plaque=[](bool vertical,bool reversed){
        std::string s;double sign=reversed?-1:1;
        auto v=[&](double x,double y,double z){
            z*=sign;
            if(vertical)std::swap(y,z);
            s+="v "+std::to_string(x)+" "+std::to_string(y)+" "+std::to_string(z)+"\n";
        };
        v(0,0,1);v(20,0,1);v(20,20,1);v(0,20,1);
        s+="f 1 2 3 4\n";
        for(int y=0;y<=10;++y)for(int x=0;x<=10;++x)
            v(2*x,2*y,-1+.7*std::sin(x*.9)*std::sin(y*.8));
        for(int y=0;y<10;++y)for(int x=0;x<10;++x){
            int i=5+11*y+x;
            s+="f "+std::to_string(i)+" "+std::to_string(i+1)+" "+std::to_string(i+12)+" "+std::to_string(i+11)+"\n";
        }
        // Rim closes the gap to the planar backing.
        for(int i=0;i<10;++i){
            s+="f 1 "+std::to_string(5+i)+" "+std::to_string(6+i)+"\n";
            s+="f 4 "+std::to_string(115+i)+" "+std::to_string(116+i)+"\n";
            s+="f 1 "+std::to_string(5+11*i)+" "+std::to_string(16+11*i)+"\n";
            s+="f 2 "+std::to_string(15+11*i)+" "+std::to_string(26+11*i)+"\n";
        }
        return s;
    };
    check(render(plaque(false,false),Format::OBJ,256).camera==2,"relief under horizontal plaque");
    check(render(plaque(true,false),Format::OBJ,256).camera==1,"relief behind vertical plaque");
    check(render(plaque(false,true),Format::OBJ,256).camera==0,"keep detailed upper face");
    auto d=render(plaque(false,false),Format::OBJ,256,ViewMode::Density);
    check(d.densitySelected&&d.camera==2,"density detects lower detailed face");
    d=render(plaque(true,false),Format::OBJ,256,ViewMode::Density);
    check(d.densitySelected&&d.camera==1,"density detects rear detailed face");
    d=render(plaque(false,true),Format::OBJ,256,ViewMode::Density);
    check(d.densitySelected&&d.camera==0,"density detects upper detailed face");
    check(!render("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n",Format::OBJ,128,ViewMode::Density).densitySelected,"sparse input falls back");
    // Compare fixed cameras with previously verified automatic selections.
    const auto upper=plaque(false,true),lower=plaque(false,false);
    auto top=render(upper,Format::OBJ,256,ViewMode::FixedTop);
    auto bottom=render(lower,Format::OBJ,256,ViewMode::FixedBottom);
    check(top.camera==0&&!top.densitySelected&&top.image.pixels==render(upper,Format::OBJ,256).image.pixels,"fixed top sees +Z relief");
    check(bottom.camera==2&&!bottom.densitySelected&&bottom.image.pixels==render(lower,Format::OBJ,256).image.pixels,"fixed bottom sees -Z relief");
    check(top.image.pixels!=render(upper,Format::OBJ,256,ViewMode::FixedBottom).image.pixels,"opposite views differ");
    check(bottom.image.pixels!=render(lower,Format::OBJ,256,ViewMode::FixedTop).image.pixels,"opposite views differ");
    // The test plaques use OBJ syntax even for source Z-up models.
    // A broad flat backing must override the default Y-up convention.
    auto upIndex=[](int camera){return (camera-10)/4;};
    check(upIndex(render(upper,Format::OBJ,256,ViewMode::AutoBase).camera)==0,"base finds -Z support");
    check(upIndex(render(lower,Format::OBJ,256,ViewMode::AutoBase).camera)==1,"base finds +Z support");
    auto yUp=render(plaque(true,true),Format::OBJ,256,ViewMode::AutoBase);
    check(upIndex(yUp.camera)==4,"OBJ Y-up base");
    auto angled=render(upper,Format::OBJ,256,ViewMode::AutoAngles);
    check(upIndex(angled.camera)==0&&!angled.image.pixels.empty(),"four depth probes keep selected base");
    auto bottomQuad=render("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n",Format::OBJ,256,ViewMode::FixedBottom);
    for(int n:{71,224,707,1000}){
        unsigned count=2u*n*n;
        std::string s(80,'\0');s.replace(0,5,"solid");put(s,count);s.reserve(84ull+50ull*count);
        for(int y=0;y<n;y++)for(int x=0;x<n;x++){triangle(s,float(x),float(y),1,false);triangle(s,float(x),float(y),1,true);}
        auto t=std::chrono::steady_clock::now();auto r=render(s,Format::STL,256);
        double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
        check(r.triangles==count&&r.image.pixels==quad.image.pixels,"dense planar mesh matches two triangles");
        std::cout<<count<<" triangles: "<<ms<<" ms (in-memory binary STL)\n";
        t=std::chrono::steady_clock::now();
        auto dr=render(s,Format::STL,256,ViewMode::Density);
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
        check(!dr.densitySelected&&dr.image.pixels==quad.image.pixels,"uniform planar mesh falls back");
        std::cout<<count<<" triangles: "<<ms<<" ms (density mode, in-memory binary STL)\n";
        t=std::chrono::steady_clock::now();
        auto fr=render(s,Format::STL,256,ViewMode::FixedBottom);
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
        check(fr.triangles==count&&fr.camera==2&&!fr.densitySelected&&fr.image.pixels==bottomQuad.image.pixels,"fixed camera dense planar mesh");
        std::cout<<count<<" triangles: "<<ms<<" ms (fixed bottom, in-memory binary STL)\n";
        t=std::chrono::steady_clock::now();
        auto br=render(s,Format::STL,256,ViewMode::AutoBase);
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
        check(br.triangles==count&&br.camera==10&&!br.image.pixels.empty(),"base-only planar input");
        std::cout<<count<<" triangles: "<<ms<<" ms (base only, in-memory binary STL)\n";
        t=std::chrono::steady_clock::now();
        auto ar=render(s,Format::STL,256,ViewMode::AutoAngles);
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
        check(ar.triangles==count&&upIndex(ar.camera)==0&&!ar.image.pixels.empty(),"angle probes planar input");
        std::cout<<count<<" triangles: "<<ms<<" ms (base + four probes, in-memory binary STL)\n";
    }
    std::cout<<"mesh tests passed\n";
}
