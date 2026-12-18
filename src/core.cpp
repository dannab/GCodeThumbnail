#include "core.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace gc {
namespace {
constexpr double pi=3.14159265358979323846;
constexpr size_t limit=150000;
constexpr double coordLimit=1e8;
using Clock=std::chrono::steady_clock;
struct UV { double u,v; };
UV project(Point p) { return {0.8660254038*p.x-0.5*p.y, 0.2867882182*p.x+0.4967317649*p.y-0.8191520443*p.z}; }
Point rotate(Point p,bool aboutY) { double t=std::remainder(p.a,360.0)*pi/180; double z=p.z; if(aboutY){double x=p.x;p.x=x*std::cos(t)-z*std::sin(t);p.z=x*std::sin(t)+z*std::cos(t);}else{double y=p.y;p.y=y*std::cos(t)+z*std::sin(t);p.z=-y*std::sin(t)+z*std::cos(t);}return p; }
Point lerp(Point p,Point q,double t) { return {p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,p.z+(q.z-p.z)*t,p.a+(q.a-p.a)*t}; }
double& axis(Point& p,int i){ if(i==0)return p.x; if(i==1)return p.y; return p.z; }
struct Words { std::array<double,26> v{}; std::array<bool,26> has{}; std::vector<double> g,m; bool bad=false; bool any(char c)const{return has[c-'A'];} double get(char c)const{return v[c-'A'];} };
Words words(std::string_view line) {
    Words w; unsigned comment=0;
    for(size_t i=0;i<line.size();) {
        char c=line[i++];
        if(c=='('){++comment;continue;} if(c==')'){if(comment)--comment;continue;} if(comment)continue;
        if(c==';'||c=='*')break; if(c>='a'&&c<='z')c-=32;
        if(c<'A'||c>'Z'){ if(c=='#'||c=='['||c==']')w.bad=true; continue; }
        while(i<line.size()&&(line[i]==' '||line[i]=='\t'))++i;
        size_t start=i; if(i<line.size()&&(line[i]=='+'||line[i]=='-'))++i;
        while(i<line.size()&&((line[i]>='0'&&line[i]<='9')||line[i]=='.'))++i;
        if(i==start){ if(c=='G'||c=='X'||c=='Y'||c=='Z'||c=='A'||c=='I'||c=='J'||c=='K'||c=='R')w.bad=true; continue; }
        auto a=line.data()+start,b=line.data()+i; if(*a=='+')++a;
        double val=0; auto r=std::from_chars(a,b,val,std::chars_format::fixed);
        if(r.ec!=std::errc{}||r.ptr!=b||!std::isfinite(val)||std::abs(val)>coordLimit){w.bad=true;continue;}
        if(c=='G')w.g.push_back(val); else if(c=='M')w.m.push_back(val);
        else {w.has[c-'A']=true;w.v[c-'A']=val;}
    } return w;
}
struct Builder {
    Path result; std::uint64_t rng=0x9e3779b97f4a7c15ULL; Clock::time_point deadline=Clock::now()+std::chrono::seconds(4);
    bool aboutY=false;
    double minY=0,maxY=0,maxAbsX=0;
    explicit Builder(bool y=false):aboutY(y){result.lines.reserve(4096);}
    // The stationary transverse coordinate identifies the rotary spindle axis.
    // If both axes move, or neither identifies a length, keep the X default.
    bool inferY() const {constexpr double tol=0.001;return result.rotary && maxAbsX<=tol && maxY-minY>tol;}
    void observe(Point p,Point q){
        if(result.total==1){minY=std::min(p.y,q.y);maxY=std::max(p.y,q.y);}
        minY=std::min({minY,p.y,q.y});maxY=std::max({maxY,p.y,q.y});
        maxAbsX=std::max({maxAbsX,std::abs(p.x),std::abs(q.x)});
    }
    void check(){if(Clock::now()>deadline)throw std::runtime_error("time limit");}
    void add(Point p,Point q){
        if(++result.total>4000000)throw std::runtime_error("segment limit");
        if((result.total&4095)==0)check();
        if(std::abs(p.a)>1e-8||std::abs(q.a)>1e-8)result.rotary=true;
        // Transform into rotating stock coordinates; origin on spindle axis.
        observe(p,q);
        double z1=p.z,z2=q.z; p=rotate(p,aboutY); q=rotate(q,aboutY); p.a=z1;q.a=z2;
        auto u=project(p),v=project(q);
        if(result.total==1){result.minU=result.maxU=u.u;result.minV=result.maxV=u.v;result.minZ=result.maxZ=z1;}
        result.minU=std::min({result.minU,u.u,v.u});result.maxU=std::max({result.maxU,u.u,v.u});
        result.minV=std::min({result.minV,u.v,v.v});result.maxV=std::max({result.maxV,u.v,v.v});
        result.minZ=std::min({result.minZ,z1,z2});result.maxZ=std::max({result.maxZ,z1,z2});
        if(result.lines.size()<limit)result.lines.push_back({p,q});
        else {rng^=rng>>12;rng^=rng<<25;rng^=rng>>27; auto j=(rng*2685821657736338717ULL)%result.total;if(j<limit)result.lines[static_cast<size_t>(j)]={p,q};}
    }
    void linear(Point p,Point q){
        double d=std::abs(q.a-p.a); if(d>36000)throw std::runtime_error("rotary move too large");
        int n=std::max(1,int(std::ceil(d/6.0)));Point prev=p;
        for(int i=1;i<=n;++i){auto next=lerp(p,q,double(i)/n);add(prev,next);prev=next;}
    }
    bool arc(Point p,Point q,Words const& w,int plane,bool cw,bool centerAbs,double unit,Point off){
        int i=0,j=1;char ci='I',cj='J'; if(plane==18){i=2;j=0;ci='K';cj='I';} if(plane==19){i=1;j=2;ci='J';cj='K';}
        double x=axis(p,i),y=axis(p,j),xx=axis(q,i),yy=axis(q,j),cx=0,cy=0;
        auto sweep=[&](double X,double Y){double t=std::atan2(yy-Y,xx-X)-std::atan2(y-Y,x-X);if(cw){while(t>=-1e-12)t-=2*pi;}else{while(t<=1e-12)t+=2*pi;}return t;};
        if(w.any('R')){
            double r=w.get('R')*unit, dx=xx-x,dy=yy-y,d=std::hypot(dx,dy);if(d<1e-10||d>2*std::abs(r)+1e-7)return false;
            double h=std::sqrt(std::max(0.0,r*r-d*d/4));cx=(x+xx)/2-dy*h/d;cy=(y+yy)/2+dx*h/d;
            if((std::abs(sweep(cx,cy))>pi+1e-9)!=(r<0)){cx=(x+xx)/2+dy*h/d;cy=(y+yy)/2-dx*h/d;}
        }else if(w.any(ci)||w.any(cj)){
            cx=w.any(ci)?w.get(ci)*unit+(centerAbs?axis(off,i):x):x;
            cy=w.any(cj)?w.get(cj)*unit+(centerAbs?axis(off,j):y):y;
        }else return false;
        double r=std::hypot(x-cx,y-cy); if(r<1e-10||std::abs(std::hypot(xx-cx,yy-cy)-r)>std::max(0.05,r*0.005))return false;
        double s=sweep(cx,cy), t0=std::atan2(y-cy,x-cx), da=std::abs(q.a-p.a);if(da>36000)return false;
        int n=std::max({2,int(std::ceil(std::abs(s)*180/pi/5)),int(std::ceil(da/6))}); Point prev=p;
        for(int k=1;k<=n;++k){double t=double(k)/n;auto next=lerp(p,q,t);if(k!=n){axis(next,i)=cx+r*std::cos(t0+s*t);axis(next,j)=cy+r*std::sin(t0+s*t);}add(prev,next);prev=next;}return true;
    }
};
}
static Path parseImpl(std::string_view text,bool aboutY,bool& inferredY){
    if(text.size()>64ull*1024*1024)throw std::runtime_error("file too large");
    Builder b(aboutY),vertical(aboutY);Point p{},off{};bool known=false,absolute=true,centerAbs=false;double unit=1,wcsA=0;int motion=0,plane=17;int work=0;
    bool cycle=false,cycleInitial=true; double cycleZ=0,cycleR=0,initialZ=0; bool hasZ=false,hasR=false;
    size_t cursor=0,count=0;
    while(cursor<text.size()){
        if((++count&1023)==0)b.check(); auto end=text.find('\n',cursor);if(end==std::string_view::npos)end=text.size();auto line=text.substr(cursor,end-cursor);cursor=end+1;
        if(line.size()>65536)throw std::runtime_error("line too large"); auto w=words(line);if(w.bad||w.any('B')||w.any('C')||w.any('E')){b.result.unsupported=true;break;}
        bool ignore=false,reset=false,resetAWork=false,cycleStart=false,nonmodal=false;
        for(double m:w.m){if(m==2||m==30)ignore=true; if(m==98||m==99||m==97)b.result.unsupported=true;}
        if(b.result.unsupported)break;
        for(double g:w.g){
            if(g==0||g==1||g==2||g==3){motion=int(g);cycle=false;}
            else if(g==17||g==18||g==19)plane=int(g);
            else if(g==20)unit=25.4;else if(g==21)unit=1;
            else if(g==90)absolute=true;else if(g==91)absolute=false;
            else if(g==90.1)centerAbs=true;else if(g==91.1)centerAbs=false;
            else if(g==92)reset=true;else if(g==92.1){off={};nonmodal=true;}
            else if(g==54||g==55||g==56||g==57||g==58||g==59){if(work&&work!=int(g))b.result.unsupported=true;work=int(g);}
            else if(g==53||g==28||g==30){known=false;nonmodal=true;}
            else if(g==10){if(w.any('L')&&w.get('L')==20&&w.any('P')&&w.get('P')==0&&w.any('A')&&!w.any('X')&&!w.any('Y')&&!w.any('Z')){resetAWork=true;}else b.result.unsupported=true;}
            else if(g==4||g==43||g==49||g==40||g==41||g==42||g==61||g==64||g==93||g==94||g==95||g==96||g==97){if(g==4)nonmodal=true;if(g==41||g==42)b.result.unsupported=true;}
            else if(g==80){cycle=false;motion=-1;nonmodal=true;}
            else if(g==81||g==82||g==83){if(!cycle){initialZ=p.z;hasZ=hasR=false;}cycle=true;cycleStart=true;motion=int(g);}
            else if(g==98)cycleInitial=true;else if(g==99)cycleInitial=false;
            else b.result.unsupported=true;
        }
        if(b.result.unsupported)break;if(ignore)break;
        bool xyz=w.any('X')||w.any('Y')||w.any('Z')||w.any('A');
        if(resetAWork){if(reset){b.result.unsupported=true;break;}wcsA=p.a-off.a-w.get('A');continue;}
        if(reset){if(w.any('X'))off.x=p.x-w.get('X')*unit;if(w.any('Y'))off.y=p.y-w.get('Y')*unit;if(w.any('Z'))off.z=p.z-w.get('Z')*unit;if(w.any('A'))off.a=p.a-wcsA-w.get('A');continue;}
        if(nonmodal)continue;
        Point q=p;auto set=[&](char c,double& value,double offset,double scale){if(w.any(c))value=absolute?w.get(c)*scale+offset:value+w.get(c)*scale;};
        set('X',q.x,off.x,unit);set('Y',q.y,off.y,unit);set('Z',q.z,off.z,unit);set('A',q.a,wcsA+off.a,1);
        if(std::max({std::abs(q.x),std::abs(q.y),std::abs(q.z),std::abs(q.a)})>coordLimit)throw std::runtime_error("coordinate limit");
        if(cycle&&(xyz||cycleStart)){
            if(!absolute||plane!=17||w.any('A')||w.any('L')){b.result.unsupported=true;break;}
            if(w.any('Z')){cycleZ=q.z;hasZ=true;}if(w.any('R')){cycleR=w.get('R')*unit+off.z;hasR=true;}
            if(!hasZ||!hasR||cycleZ>cycleR){b.result.unsupported=true;break;}
            Point r=q;r.z=cycleR;Point bottom=r;bottom.z=cycleZ;b.linear(r,bottom);q.z=cycleInitial?std::max(initialZ,cycleR):cycleR;p=q;known=true;continue;
        }
        bool arc=motion==2||motion==3;
        if(!xyz&&!(arc&&(w.any('I')||w.any('J')||w.any('K')||w.any('R'))))continue;
        if(motion<0){b.result.unsupported=true;break;}
        if(known&&motion!=0){if(arc){if(w.any('P')||!b.arc(p,q,w,plane,motion==2,centerAbs,unit,off)){b.result.unsupported=true;break;}}else if(p.x!=q.x||p.y!=q.y||p.a!=q.a)b.linear(p,q);else if(p.z!=q.z)vertical.linear(p,q);}
        else if(!known&&arc){b.result.unsupported=true;break;}
        p=q;known=true;
    }
    b.check();inferredY=b.inferY();if(b.result.unsupported){b.result.lines.clear();}else if(b.result.lines.empty()){return std::move(vertical.result);}return std::move(b.result);
}
Path parse(std::string_view text){bool y=false;auto p=parseImpl(text,false,y);if(y&&!p.unsupported){bool unused=false;return parseImpl(text,true,unused);}return p;}
Image render(const Path& path,unsigned size){
    if(path.lines.empty()||size==0)return {};size=std::min(size,512u);unsigned pad=std::max(2u,size/16);if(size<8)pad=0;
    double du=path.maxU-path.minU,dv=path.maxV-path.minV,extent=std::max(du,dv);if(extent<1e-12)return {};
    double scale=double(std::max(1u,size-2*pad-1))/extent;unsigned w=std::min(size,std::max(1u,unsigned(std::ceil(du*scale))+2*pad+1));unsigned h=std::min(size,std::max(1u,unsigned(std::ceil(dv*scale))+2*pad+1));
    unsigned ss=2,W=w*ss,H=h*ss;std::vector<std::uint32_t> pix(size_t(W)*H,0xfff8fafc);double cx=(path.minU+path.maxU)/2,cy=(path.minV+path.maxV)/2;
    auto convert=[&](Point p){auto uv=project(p);return std::array<int,2>{int(std::lround((W-1)/2.0+(uv.u-cx)*scale*ss)),int(std::lround((H-1)/2.0+(uv.v-cy)*scale*ss))};};
    auto paint=[&](int x,int y,std::uint32_t c){if(x>=0&&y>=0&&x<int(W)&&y<int(H))pix[size_t(y)*W+x]=c;};
    // Draw higher Z first; deep cuts stay visible in dense paths.
    std::array<std::vector<const Segment*>,12> layers;double dz=path.maxZ-path.minZ;
    for(auto const& s:path.lines){int l=dz<1e-9?4:std::clamp(int(11*((s.p.a+s.q.a)/2-path.minZ)/dz),0,11);layers[l].push_back(&s);}
    auto start=Clock::now();size_t count=0;
    for(int l=11;l>=0;--l){unsigned r=20+l*5,g=58+l*9,b=108+l*8;std::uint32_t col=0xff000000|(r<<16)|(g<<8)|b;
        for(auto s:layers[l]){if((++count&1023)==0&&Clock::now()-start>std::chrono::seconds(3))throw std::runtime_error("render time limit");auto a=convert(s->p),z=convert(s->q);int x=a[0],y=a[1],dx=std::abs(z[0]-x),sx=x<z[0]?1:-1,dy=-std::abs(z[1]-y),sy=y<z[1]?1:-1,err=dx+dy;
            for(;;){paint(x,y,col);paint(x+1,y,col);paint(x,y+1,col);if(x==z[0]&&y==z[1])break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
        }
    }
    Image im{w,h,std::vector<std::uint32_t>(size_t(w)*h)};
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){unsigned r=0,g=0,b=0;for(unsigned j=0;j<ss;++j)for(unsigned i=0;i<ss;++i){auto c=pix[size_t(y*ss+j)*W+x*ss+i];r+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;}im.pixels[size_t(y)*w+x]=0xff000000|((r/4)<<16)|((g/4)<<8)|(b/4);}return im;
}
}

