#include "mesh.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

namespace mesh {
namespace {
using Clock=std::chrono::steady_clock;
constexpr std::uint64_t maxTriangles=5000000;
constexpr size_t maxBytes=256ull*1024*1024;
struct P { double x=0,y=0,z=0; };
P operator-(P a,P b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
P cross(P a,P b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double dot(P a,P b){return a.x*b.x+a.y*b.y+a.z*b.z;}
// All orientation transforms are proper rotations, not reflections.
// up: 0 +Z, 1 -Z, 2 +X, 3 -X, 4 +Y, 5 -Y (source coordinates).
P orient(P p,int up){
    switch(up){
        case 1:return {p.x,-p.y,-p.z};
        case 2:return {-p.z,p.y,p.x};
        case 3:return {p.z,p.y,-p.x};
        case 4:return {p.x,-p.z,p.y};
        case 5:return {p.x,p.z,-p.y};
        default:return p;
    }
}
P project(P p,int camera=0){
    if(camera>=10){
        int up=(camera-10)/4,az=(camera-10)%4;
        p=orient(p,up);
        // Azimuth 45, 135, 225, 315 degrees; elevation 30 degrees.
        constexpr double k=.7071067811865475244, ce=.8660254037844386468;
        double ca=(az==0||az==3)?k:-k,sa=(az<2)?k:-k;
        double along=ca*p.x+sa*p.y;
        return {sa*p.x-ca*p.y,.5*along-ce*p.z,ce*along+.5*p.z};
    }
    if(camera==1||camera==3){p.x=-p.x;p.y=-p.y;}
    if(camera==2||camera==3)return {.8660254038*p.x-.5*p.y,-.2867882182*p.x-.4967317649*p.y-.8191520443*p.z,.4095760221*p.x+.7094064799*p.y-.5735764364*p.z};
    // Identical orthographic camera to G-code; depth increases toward viewer.
    return {.8660254038*p.x-.5*p.y,
            .2867882182*p.x+.4967317649*p.y-.8191520443*p.z,
            .4095760221*p.x+.7094064799*p.y+.5735764364*p.z};
}
bool valid(P p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&
    std::abs(p.x)<1e15&&std::abs(p.y)<1e15&&std::abs(p.z)<1e15;}
[[noreturn]] void bad(){throw std::runtime_error("invalid or unsupported mesh");}
void budget(Clock::time_point deadline){if(Clock::now()>deadline)throw std::runtime_error("mesh time limit");}
uint32_t le32(const char* p){const auto* b=reinterpret_cast<const unsigned char*>(p);return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
double f32(const char* p){uint32_t u=le32(p);float f;std::memcpy(&f,&u,4);return f;}
P binaryVertex(const char* p){return {f32(p),f32(p+4),f32(p+8)};}
bool ws(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
std::string_view token(std::string_view& s){
    while(!s.empty()&&ws(s.front()))s.remove_prefix(1);
    auto i=s.find_first_of(" \t\r\n");auto t=s.substr(0,i);
    s.remove_prefix(t.size());return t;
}
double number(std::string_view s){
    if(!s.empty()&&s.front()=='+')s.remove_prefix(1);
    double d=0; if(s.empty())bad();
    auto r=std::from_chars(s.data(),s.data()+s.size(),d,std::chars_format::general);
    if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||!std::isfinite(d))bad();
    return d;
}
P point(std::string_view s){P p{number(token(s)),number(token(s)),number(token(s))};if(!valid(p))bad();return p;}
size_t index(std::string_view t,size_t n){
    t=t.substr(0,t.find('/'));if(!t.empty()&&t.front()=='+')t.remove_prefix(1);
    if(t.empty())bad();long long k=0;
    auto r=std::from_chars(t.data(),t.data()+t.size(),k);
    if(r.ec!=std::errc{}||r.ptr!=t.data()+t.size()||k==0||k>static_cast<long long>(n)||k<-static_cast<long long>(n))bad();
    return size_t(k>0?k-1:static_cast<long long>(n)+k);
}
template<class F> void lines(std::string_view s,Clock::time_point deadline,F f){
    size_t i=0;
    while(!s.empty()){
        if((++i&4095)==0)budget(deadline);
        auto n=s.find('\n');auto l=s.substr(0,n);s.remove_prefix(n==s.npos?s.size():n+1);
        l=l.substr(0,l.find('#'));auto cmd=token(l);if(!cmd.empty())f(cmd,l);
    }
}
template<class F> uint64_t walk(std::string_view bytes,Format fmt,Clock::time_point deadline,F tri){
    uint64_t count=0;
    auto emit=[&](P a,P b,P c){
        if(++count>maxTriangles)throw std::runtime_error("mesh triangle limit");
        if((count&8191)==0)budget(deadline);
        if(!valid(a)||!valid(b)||!valid(c))bad();
        tri(a,b,c);
    };
    if(fmt==Format::STL){
        // Exact size identifies binary STL, including files with a 'solid' header.
        if(bytes.size()>=84&&84ull+50ull*le32(bytes.data()+80)==bytes.size()){
            const char* p=bytes.data()+84;const char* end=bytes.data()+bytes.size();
            for(;p<end;p+=50)emit(binaryVertex(p+12),binaryVertex(p+24),binaryVertex(p+36));
        }else{
            // Standard line-oriented ASCII STL. No topology allocation.
            std::array<P,3> v{};int n=0;bool facet=false;
            lines(bytes,deadline,[&](std::string_view cmd,std::string_view rest){
                if(cmd=="facet"){if(facet)bad();facet=true;n=0;}
                else if(cmd=="vertex"){if(!facet||n==3)bad();v[n++]=point(rest);}
                else if(cmd=="endfacet"){if(!facet||n!=3)bad();emit(v[0],v[1],v[2]);facet=false;}
                else if(cmd!="solid"&&cmd!="endsolid"&&cmd!="outer"&&cmd!="endloop")bad();
            });
            if(facet)bad();
        }
    }else{
        // OBJ stores indexed vertices; no edges, faces or texture data retained.
        std::vector<P> vertices;vertices.reserve(std::min<size_t>(bytes.size()/32,1000000));
        lines(bytes,deadline,[&](std::string_view cmd,std::string_view rest){
            if(cmd=="v"){if(vertices.size()>=5000000)bad();vertices.push_back(point(rest));}
            else if(cmd=="f"){
                auto first=token(rest),second=token(rest);
                if(first.empty()||second.empty())bad();
                const P a=vertices[index(first,vertices.size())];P b=vertices[index(second,vertices.size())];
                bool any=false;
                for(auto t=token(rest);!t.empty();t=token(rest)){
                    P c=vertices[index(t,vertices.size())];emit(a,b,c);b=c;any=true;
                }
                if(!any)bad();
            }
            // vt, vn, mtllib, usemtl, groups and other non-face records ignored.
        });
    }
    if(!count)bad();budget(deadline);return count;
}
struct Bounds {
    P lo{1e100,1e100,1e100},hi{-1e100,-1e100,-1e100};
    void add(P p){lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
};
double edge(P a,P b,double x,double y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
gc::Image draw(std::string_view bytes,Format format,unsigned w,Clock::time_point deadline,const Bounds& bounds,int camera){
    // Single sample per pixel, no mesh decimation or topology reconstruction.
    gc::Image im{w,w,std::vector<uint32_t>(size_t(w)*w,0xfff8fafc)};
    std::vector<double> depth(im.pixels.size(),-std::numeric_limits<double>::infinity());
    double span=std::max(bounds.hi.x-bounds.lo.x,bounds.hi.y-bounds.lo.y);
    if(!(span>0))bad();
    double scale=(w-1)*.86/span,cx=(bounds.hi.x+bounds.lo.x)*.5,cy=(bounds.hi.y+bounds.lo.y)*.5;
    auto view=[&](P p){p=project(p,camera);return P{(p.x-cx)*scale+(w-1)*.5,(p.y-cy)*scale+(w-1)*.5,p.z-bounds.lo.z};};
    uint64_t pixels=0;
    walk(bytes,format,deadline,[&](P a,P b,P c){
        a=view(a);b=view(b);c=view(c);
        double area=edge(a,b,c.x,c.y);
        if(std::abs(area)<1e-14)return;
        // Two-sided: preserve open scans and inconsistent winding.
        if(area<0){std::swap(b,c);area=-area;}
        int x0=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x})))),
            x1=std::min(int(w)-1,int(std::floor(std::max({a.x,b.x,c.x})))),
            y0=std::max(0,int(std::ceil(std::min({a.y,b.y,c.y})))),
            y1=std::min(int(w)-1,int(std::floor(std::max({a.y,b.y,c.y}))));
        if(x0>x1||y0>y1)return;
        double inv=1/area;uint32_t color=0;
        for(int y=y0;y<=y1;++y){
            for(int x=x0;x<=x1;++x){
                if((++pixels&65535)==0)budget(deadline);
                double wa=edge(b,c,x,y),wb=edge(c,a,x,y),wc=edge(a,b,x,y);
                if(wa<-1e-9||wb<-1e-9||wc<-1e-9)continue;
                double z=(wa*a.z+wb*b.z+wc*c.z)*inv;
                size_t i=size_t(y)*w+x;if(z<=depth[i])continue;
                if(!color){
                    // Calculate lighting only after a visible pixel passes depth test.
                    P ab=b-a,ac=c-a;ab.z*=scale;ac.z*=scale;
                    P n=cross(ab,ac);double len=std::sqrt(dot(n,n));
                    double light=len>0?std::clamp(dot(n,P{-.45,-.55,.704})/len,0.,1.):0.;
                    double f=.48+.50*light;
                    color=0xff000000u|(uint32_t(248*f)<<16)|(uint32_t(239*f)<<8)|uint32_t(221*f);
                }
                depth[i]=z;im.pixels[i]=color;
            }
        }
    });
    if(!pixels||std::none_of(depth.begin(),depth.end(),[](double x){return std::isfinite(x);}))bad();
    return im;
}

// Base detection uses actual flat support area near an exterior bounding plane,
// not triangle counts, tessellation density or unreliable STL normal fields.
double coord(P p,int axis){return axis==0?p.x:axis==1?p.y:p.z;}
int chooseUp(std::string_view bytes,Format format,Clock::time_point deadline,const Bounds& world){
    int defaultUp=format==Format::STL?0:4;
    P extent=world.hi-world.lo;
    double longest=std::max({extent.x,extent.y,extent.z});
    if(!(longest>0))bad();
    // Base area candidates: lower/upper X, lower/upper Y, lower/upper Z.
    std::array<double,6> areas{};
    walk(bytes,format,deadline,[&](P a,P b,P c){
        P n=cross(b-a,c-a);
        double n2=dot(n,n);
        if(n2<=0)return;
        // A face must be almost parallel to the proposed support plane.
        for(int axis=0;axis<3;++axis){
            double e=coord(extent,axis);
            if(e<=longest*1e-8)continue;
            double v=coord(n,axis);
            if(v*v<.95*.95*n2)continue;
            double lo=std::min({coord(a,axis),coord(b,axis),coord(c,axis)});
            double hi=std::max({coord(a,axis),coord(b,axis),coord(c,axis)});
            double tol=std::min(e*.05,longest*.008);
            // Projected area is enough for nearly axis-aligned faces, no sqrt.
            double area=.5*std::abs(v);
            if(hi<=coord(world.lo,axis)+tol)areas[2*axis]+=area;
            if(lo>=coord(world.hi,axis)-tol)areas[2*axis+1]+=area;
        }
    });
    constexpr int sideToUp[6]={2,3,4,5,0,1};
    int defaultSide=defaultUp==0?4:2;
    int best=int(std::max_element(areas.begin(),areas.end())-areas.begin());
    double runner=0;
    for(int i=0;i<6;++i)if(i!=best)runner=std::max(runner,areas[i]);
    // Do not turn a cube, ambiguous object or tiny isolated patch upside down.
    if(best!=defaultSide&&areas[best]>2*areas[defaultSide]&&
       areas[best]>1.20*runner&&areas[best]>longest*longest*.002)
        return sideToUp[best];
    return defaultUp;
}
Bounds boxView(const Bounds& world,int camera){
    Bounds b;
    for(int i=0;i<8;++i)b.add(project({(i&1)?world.hi.x:world.lo.x,
        (i&2)?world.hi.y:world.lo.y,(i&4)?world.hi.z:world.lo.z},camera));
    return b;
}
struct Probe {
    static constexpr int W=32;
    Bounds bounds;
    double scale=1,cx=0,cy=0;
    std::array<double,W*W> depth;
    explicit Probe(const Bounds& b):bounds(b){
        double span=std::max(b.hi.x-b.lo.x,b.hi.y-b.lo.y);
        if(!(span>0))bad();
        scale=(W-1)*.86/span;
        cx=(b.hi.x+b.lo.x)*.5;cy=(b.hi.y+b.lo.y)*.5;
        depth.fill(-std::numeric_limits<double>::infinity());
    }
    void add(P a,P b,P c,int camera){
        auto v=[&](P p){p=project(p,camera);return P{(p.x-cx)*scale+(W-1)*.5,(p.y-cy)*scale+(W-1)*.5,p.z-bounds.lo.z};};
        a=v(a);b=v(b);c=v(c);
        double area=edge(a,b,c.x,c.y);if(std::abs(area)<1e-14)return;
        if(area<0){std::swap(b,c);area=-area;}
        int x0=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x})))),
            x1=std::min(W-1,int(std::floor(std::max({a.x,b.x,c.x})))),
            y0=std::max(0,int(std::ceil(std::min({a.y,b.y,c.y})))),
            y1=std::min(W-1,int(std::floor(std::max({a.y,b.y,c.y}))));
        if(x0>x1||y0>y1)return;
        double inv=1/area;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            double wa=edge(b,c,x,y),wb=edge(c,a,x,y),wc=edge(a,b,x,y);
            if(wa<-1e-9||wb<-1e-9||wc<-1e-9)continue;
            double z=(wa*a.z+wb*b.z+wc*c.z)*inv;
            auto& d=depth[size_t(y)*W+x];if(z>d)d=z;
        }
    }
    double score(double length) const {
        unsigned occupied=0,n=0;double sum=0;
        for(double d:depth)if(std::isfinite(d))++occupied;
        // Local second differences suppress the constant depth gradient of a
        // tilted flat back. Occupancy is a small tie-breaker, not the main score.
        for(int y=1;y<W-1;++y)for(int x=1;x<W-1;++x){
            size_t i=size_t(y)*W+x;double d=depth[i];if(!std::isfinite(d))continue;
            for(int step:{1,W}){
                double l=depth[i-step],r=depth[i+step];
                if(std::isfinite(l)&&std::isfinite(r)){
                    sum+=std::min(.2,std::abs(l-2*d+r)/length);++n;
                }
            }
        }
        return (n>=16?sum/n:0)*std::min(1.,occupied/180.)+.002*occupied/(W*W);
    }
};
Result baseRender(std::string_view bytes,Format format,unsigned size,Clock::time_point deadline,bool angles){
    Bounds world;
    auto count=walk(bytes,format,deadline,[&](P a,P b,P c){world.add(a);world.add(b);world.add(c);});
    int up=chooseUp(bytes,format,deadline,world);
    int camera=10+4*up;
    Bounds tight[4];
    // One additional geometry traversal for all four 32px depth probes.
    // In base-only mode this pass just finds tight framing for one camera.
    if(angles){
        std::array<Probe,4> probes{Probe(boxView(world,camera)),Probe(boxView(world,camera+1)),
            Probe(boxView(world,camera+2)),Probe(boxView(world,camera+3))};
        walk(bytes,format,deadline,[&](P a,P b,P c){
            for(int i=0;i<4;++i){
                probes[i].add(a,b,c,camera+i);
                tight[i].add(project(a,camera+i));tight[i].add(project(b,camera+i));tight[i].add(project(c,camera+i));
            }
        });
        double length=std::sqrt(dot(world.hi-world.lo,world.hi-world.lo));
        if(!(length>0))bad();
        int best=0;double score=probes[0].score(length);
        for(int i=1;i<4;++i){double v=probes[i].score(length);if(v>score*1.05+1e-6){score=v;best=i;}}
        return {draw(bytes,format,std::clamp(size,16u,512u),deadline,tight[best],camera+best),count,camera+best,false};
    }
    walk(bytes,format,deadline,[&](P a,P b,P c){tight[0].add(project(a,camera));tight[0].add(project(b,camera));tight[0].add(project(c,camera));});
    return {draw(bytes,format,std::clamp(size,16u,512u),deadline,tight[0],camera),count,camera,false};
}

// Measure detail inside the visible surface, not the silhouette against the background.
double detail(const gc::Image& im){
    auto fg=[](uint32_t p){return p!=0xfff8fafc;};
    auto gray=[](uint32_t p){return int((p>>16)&255);};
    double sum=0;uint64_t n=0;
    for(unsigned y=1;y+1<im.height;++y)for(unsigned x=1;x+1<im.width;++x){
        auto i=size_t(y)*im.width+x;auto c=im.pixels[i];
        if(!fg(c)||!fg(im.pixels[i-1])||!fg(im.pixels[i+1])||!fg(im.pixels[i-im.width])||!fg(im.pixels[i+im.width]))continue;
        sum+=std::min(40,std::abs(gray(c)-gray(im.pixels[i+1])));
        sum+=std::min(40,std::abs(gray(c)-gray(im.pixels[i+im.width])));
        n+=2;
    }
    return n?sum/n:0;
}

// Bounded deterministic sample of triangle centroids, independent of file order.
// Reservoir sampling needs no topology and does not discard triangles from rendering.
struct Interest {
    static constexpr size_t capacity=8192;
    std::vector<P> points;
    uint64_t seen=0;
    uint32_t rng=0x9e3779b9u;
    void add(P a,P b,P c){
        // Do not count zero-area triangles as detail.
        P n=cross(b-a,c-a);if(dot(n,n)<=0)return;
        ++seen;
        size_t slot=points.size();
        if(slot==capacity){
            rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
            slot=size_t(uint64_t(rng)%seen);
            if(slot>=capacity)return;
        }
        P p{(a.x+b.x+c.x)/3,(a.y+b.y+c.y)/3,(a.z+b.z+c.z)/3};
        if(slot==points.size())points.push_back(p);else points[slot]=p;
    }
    int camera(const Bounds& world)const{
        if(points.size()<32)return -1;
        P e=world.hi-world.lo;
        std::array<double,3> dims{e.x,e.y,e.z};
        auto order=dims;std::sort(order.begin(),order.end());
        if(!(order[2]>0))return -1;
        auto normalize=[&](P p){
            P q=p-world.lo;
            return P{e.x>order[2]*1e-8?q.x/e.x:.5,
                     e.y>order[2]*1e-8?q.y/e.y:.5,
                     e.z>order[2]*1e-8?q.z/e.z:.5};
        };
        // For a plaque the whole densely tessellated side is the region of interest.
        if(order[0]>order[2]*1e-8&&order[0]<order[1]*.45){
            int axis=int(std::min_element(dims.begin(),dims.end())-dims.begin());
            unsigned low=0,high=0;
            for(P p:points){p=normalize(p);double q=axis==0?p.x:axis==1?p.y:p.z;
                if(q<.4)++low;else if(q>.6)++high;}
            if(std::max(low,high)<points.size()*.35||std::max(low,high)<1.6*std::min(low,high))return -1;
            return high>low?0:axis==2?2:1;
        }
        // Coarse 8^3 grid. Find the strongest neighborhood (3^3 cells)
        // rather than a single cell, to avoid dependence on cell boundaries.
        constexpr int N=8;
        std::array<unsigned,N*N*N> bins{};
        auto idx=[=](int x,int y,int z){return (z*N+y)*N+x;};
        auto cell=[=](double v){return std::clamp(int(v*N),0,N-1);};
        for(P p:points){p=normalize(p);++bins[idx(cell(p.x),cell(p.y),cell(p.z))];}
        auto mass=[&](int x,int y,int z){
            unsigned m=0;
            for(int k=std::max(0,z-1);k<=std::min(N-1,z+1);++k)
            for(int j=std::max(0,y-1);j<=std::min(N-1,y+1);++j)
            for(int i=std::max(0,x-1);i<=std::min(N-1,x+1);++i)m+=bins[idx(i,j,k)];
            return m;
        };
        unsigned best=0;int bx=0,by=0,bz=0;
        for(int z=0;z<N;++z)for(int y=0;y<N;++y)for(int x=0;x<N;++x){
            auto m=mass(x,y,z);if(m>best){best=m;bx=x;by=y;bz=z;}
        }
        if(best<points.size()*.12||best<1.6*mass(N-1-bx,N-1-by,N-1-bz))return -1;
        P c{};unsigned n=0;
        for(P p:points){
            P q=normalize(p);
            if(std::abs(cell(q.x)-bx)>1||std::abs(cell(q.y)-by)>1||std::abs(cell(q.z)-bz)>1)continue;
            c.x+=q.x-.5;c.y+=q.y-.5;c.z+=q.z-.5;++n;
        }
        if(!n)return -1;
        c={c.x/n,c.y/n,c.z/n};
        if(dot(c,c)<.04)return -1;
        // The same four fixed isometric cameras; never crop to the cluster.
        double score=-1e100;int selected=0;
        for(int i=0;i<4;++i){double d=project(c,i).z;if(d>score){score=d;selected=i;}}
        return selected;
    }
};
}
Result render(std::string_view bytes,Format format,unsigned size,ViewMode mode){
    if(bytes.empty()||bytes.size()>maxBytes||!size)bad();
    const auto deadline=Clock::now()+std::chrono::seconds(8);
    if(mode==ViewMode::AutoBase||mode==ViewMode::AutoAngles)
        return baseRender(bytes,format,size,deadline,mode==ViewMode::AutoAngles);
    // Fixed camera experiment: original two-pass rasterizer. Only calculate
    // projected bounds and draw once. No density sampling or view comparisons.
    if(mode==ViewMode::FixedTop||mode==ViewMode::FixedBottom){
        const int camera=mode==ViewMode::FixedTop?0:2;
        Bounds bounds;
        auto count=walk(bytes,format,deadline,[&](P a,P b,P c){
            bounds.add(project(a,camera));bounds.add(project(b,camera));bounds.add(project(c,camera));
        });
        return {draw(bytes,format,std::clamp(size,16u,512u),deadline,bounds,camera),count,camera,false};
    }
    Bounds world,views[4];Interest interest;
    const bool density=mode==ViewMode::Density;
    if(density)interest.points.reserve(Interest::capacity);
    auto add=[&](P p){world.add(p);views[0].add(project(p,0));views[1].add(project(p,1));views[2].add(project(p,2));if(density)views[3].add(project(p,3));};
    auto count=walk(bytes,format,deadline,[&](P a,P b,P c){add(a);add(b);add(c);if(density)interest.add(a,b,c);});
    unsigned w=std::clamp(size,16u,512u);
    if(density){
        int candidate=interest.camera(world);
        if(candidate>=0)return {draw(bytes,format,w,deadline,views[candidate],candidate),count,candidate,true};
    }
    auto im=draw(bytes,format,w,deadline,views[0],0);
    // Flat solids often have a detailed face and a plain backing. Keep the usual
    // camera for volumetric objects and for zero-thickness surfaces.
    P ext=world.hi-world.lo;
    std::array<double,3> dims{ext.x,ext.y,ext.z};
    auto order=dims;std::sort(order.begin(),order.end());
    int selected=0;
    if(order[0]>order[2]*1e-8&&order[0]<order[1]*.45){
        int axis=int(std::min_element(dims.begin(),dims.end())-dims.begin());
        int candidate=axis==2?2:1;
        try{
            auto other=draw(bytes,format,w,deadline,views[candidate],candidate);
            if(detail(other)>detail(im)*1.20+.12){im=std::move(other);selected=candidate;}
        }catch(std::runtime_error const&){
            // Preserve a valid primary image if optional rendering runs out of budget.
        }
    }
    return {std::move(im),count,selected};
}
}
