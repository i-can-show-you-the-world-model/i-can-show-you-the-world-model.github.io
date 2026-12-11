// Offline orthographic studio renderer. All positions and radii are in scene units.
// Only the two encoded videos and their first frames are needed by the website.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

constexpr float pi = 3.14159265f;
struct V {
    float x, y, z;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(float a) const { return {x*a,y*a,z*a}; }
};
float dot(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V cross(V a,V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
float length(V a) { return std::sqrt(dot(a,a)); }
V unit(V a) { return a*(1/length(a)); }
float limit(float x) { return std::clamp(x,0.f,1.f); }
V mix(V a,V b,float x) { return a*(1-x)+b*x; }
V color(int n) { return {float(n>>16)/255.f,float((n>>8)&255)/255.f,float(n&255)/255.f}; }
float smooth(float a,float b,float v) { float x=limit((v-a)/(b-a)); return x*x*(3-2*x); }

enum Material { Porcelain, Alloy, Graphite, Teal, Brass, Rubber, Enamel, Inside, Table, Copper, Trace };
const int palette[]={0xe1e2dd,0x9ba8a8,0x354449,0x357f85,0xd5a165,0x283435,0x567d80,0x344e51,0xb0c3bd,0xee8545,0xb1fcf6};
struct Part {
    V a,axis;
    float h,r,slope;
    Material mat;
    bool sphere;
};
struct Hit { float t=1000; V n{}; int id=-1; };
struct Scene {
    std::vector<Part> parts;
    void taper(V start,V end,float r,float endRadius,Material m) {
        float h=length(end-start);
        parts.push_back({start,unit(end-start),h,r,(endRadius-r)/h,m,false});
    }
    void cyl(V a,V b,float r,Material m) { taper(a,b,r,r,m); }
    void ball(V a,float r,Material m) { parts.push_back({a,{},0,r,0,m,true}); }
    void lathe(V start,V end,const std::vector<std::pair<float,float>>& profile,Material m) {
        for(size_t i=1;i<profile.size();i++){
            auto [s,r]=profile[i-1]; auto [t,R]=profile[i];
            taper(mix(start,end,s),mix(start,end,t),r,R,m);
        }
    }
};
float ballHit(V delta,V dir,float r) {
    float b=dot(delta,dir),d=b*b-dot(delta,delta)+r*r;
    return d>0 ? -b-std::sqrt(d) : -1;
}
// Intersect a finite frustum, including both end caps.
void test(const Part &p,V o,V d,int id,Hit &hit) {
    V v=o-p.a;
    if(p.sphere){
        float t=ballHit(v,d,p.r);
        if(t>.0003f && t<hit.t) hit={t,(v+d*t)*(1/p.r),id};
        return;
    }
    float z=dot(v,p.axis),dz=dot(d,p.axis);
    V xy=v-p.axis*z,dr=d-p.axis*dz;
    float radius=p.r+p.slope*z, rate=p.slope*dz;
    float A=dot(dr,dr)-rate*rate, B=dot(xy,dr)-radius*rate, C=dot(xy,xy)-radius*radius;
    float disc=B*B-A*C;
    if(disc>=0 && std::abs(A)>1e-7f) {
        float q=std::sqrt(disc);
        for(float t:{(-B-q)/A,(-B+q)/A}) {
            float h=z+t*dz;
            if(t>.0003f && t<hit.t && h>=0 && h<=p.h)
                hit={t,unit(xy+dr*t-p.axis*(p.slope*(p.r+p.slope*h))),id};
        }
    }
    if(std::abs(dz)>1e-6f) for(float h:{0.f,p.h}) {
        float t=(h-z)/dz,R=p.r+h*p.slope;
        if(t>.0003f && t<hit.t && dot(xy+dr*t,xy+dr*t)<=R*R)
            hit={t,p.axis*(h==0?-1.f:1.f),id};
    }
}
Hit trace(const Scene &s,V o,V d) {
    Hit h; for(size_t i=0;i<s.parts.size();i++) test(s.parts[i],o,d,int(i),h); return h;
}

const V vertical={0,0,1}, front={0,-1,0};
const V nozzle={.04f,-.06f,1.72f}, receiver={1.52f,-.05f,.43f};
V flight(float u,int branch) {
    return mix(nozzle,receiver,u)+V{branch*.34f*u,branch*.28f*u, (.89f+branch*.29f)*u*(1-u)};
}
void joint(Scene &s,V p,float r) {
    s.cyl(p-front*r*.7f,p+front*r*.69f,r,Graphite);
    for(int side:{-1,1}){
        V n=front*side;
        s.taper(p+n*r*.58f,p+n*r*.91f,r*1.02f,r*.89f,Porcelain);
        s.cyl(p+n*r*.90f,p+n*r*.96f,r*.71f,Alloy);
        s.cyl(p+n*r*.96f,p+n*r*.99f,r*.55f,Graphite);
        s.cyl(p+n*r*.99f,p+n*r*1.01f,r*.40f,Teal);
        for(int k=0;k<6;k++){
            float a=k*pi/3;
            V c=p+n*r*.96f+V{std::cos(a),0,std::sin(a)}*(r*.608f);
            s.cyl(c,c+n*.008f,r*.052f,Rubber);
        }
    }
}
void armLink(Scene &s,V a,V b,float r) {
    s.lathe(a,b,{{0,r*.68f},{.08f,r*.93f},{.21f,r},{.73f,r*.86f},{.85f,r*.81f},{.94f,r*.60f},{1,r*.56f}},Porcelain);
    s.taper(mix(a,b,.72f),mix(a,b,.75f),r*.88f,r*.87f,Alloy);
    // A jacketed cable tracks the underside of each link.
    V n=unit(cross(b-a,front))*r;
    s.cyl(a+n*.72f,b+n*.68f,r*.28f,Rubber);
}
Scene makeScene(){
    Scene s;
    V base={-1.24f,.09f,.017f};
    s.lathe(base,base+vertical*.41f,{{0,.44f},{.12f,.48f},{.24f,.48f},{.3f,.46f},{.71f,.40f},{.77f,.38f},{1,.32f}},Graphite);
    s.taper(base+vertical*.10f,base+vertical*.24f,.467f,.425f,Porcelain);
    s.cyl(base+vertical*.26f,base+vertical*.282f,.405f,Brass);
    V shoulder=base+vertical*.52f,elbow={-1.69f,.08f,1.96f},wrist={-.26f,.03f,2.39f};
    armLink(s,shoulder,elbow,.208f); armLink(s,elbow,wrist,.165f);
    joint(s,shoulder,.298f); joint(s,elbow,.255f); joint(s,wrist,.197f);
    V tool={.04f,-.06f,2.01f};
    armLink(s,wrist,tool,.116f);
    s.cyl(tool+vertical*.065f,tool-vertical*.07f,.123f,Graphite);
    s.cyl(tool-vertical*.07f,tool-vertical*.11f,.135f,Alloy);
    for(int side:{-1,1}){
        V a=tool+V{side*.10f,0,-.105f}, b=tool+V{side*.143f,0,-.219f},c=nozzle+V{side*.091f,0,-.035f};
        s.cyl(a,b,.041f,Graphite); s.ball(b,.041f,Graphite); s.cyl(b,c,.032f,Graphite); s.ball(c,.033f,Rubber);
    }
    // The receiver is an open annulus assembled from its outer and inner walls.
    V cup={receiver.x,receiver.y,.021f};
    int slices=80;
    for(int k=0;k<slices;k++){
        float a=2*pi*k/slices;
        V axis={std::cos(a),std::sin(a),0};
        V low=cup+axis*.196f+vertical*.055f, high=cup+axis*.287f+vertical*.38f;
        s.taper(low,high,.036f,.043f,Enamel);
        s.ball(high,.043f,Brass);
    }
    s.cyl(cup,cup+vertical*.07f,.226f,Graphite);
    s.cyl(cup+vertical*.07f,cup+vertical*.10f,.212f,Inside);
    return s;
}
const V eye=unit({2.1f,-8.6f,3.6f}), ray=eye*(-1);
const V right=unit(cross(ray,vertical)),up=cross(right,ray);
const V center={-.01f,.02f,1.17f}, paper=color(0xf8fafc);
const V key=unit({-2.5f,-3.2f,5}), fill=unit({3,1,2});
struct Pixel { V beauty,model; float depth; };
V studio(V n,V albedo,Material m,float visibility){
    float diffuse=std::max(0.f,dot(n,key)), bounce=std::max(0.f,dot(n,fill));
    float fresnel=std::pow(1-limit(dot(n,eye)),3);
    float metal=(m==Brass || m==Alloy)?1:.32f;
    float highlight=std::pow(limit(dot(n,unit(key+eye))),34);
    float strip=smooth(.85f,.99f,dot(n,unit(V{.6f,-.72f,.58f})));
    return albedo*(.60f+.43f*diffuse*visibility+.13f*bounce)+
        color(0xffeed5)*((.085f+metal*.33f)*highlight+strip*.13f*metal)+color(0xb3d9e1)*(.12f*fresnel);
}
float grid(float v,float pitch,float width) { return 1-smooth(width*.35f,width,std::abs(std::remainder(v,pitch))); }
Pixel staticPixel(const Scene &s,const Scene &paths,V o){
    Hit hit=trace(s,o,ray);
    // The machined optical bench has an elliptical top and a beveled edge.
    float floor=(-.155f-o.z)/ray.z;
    constexpr float benchX=2.34f,benchY=1.02f;
    V local={o.x/benchX,o.y/benchY,o.z};
    V localRay={ray.x/benchX,ray.y/benchY,ray.z};
    Part plate={{0,0,-.12f},vertical,.135f,.98f,.13f,Table,false};
    Hit bench;
    test(plate,local,localRay,0,bench);
    bool onBench=bench.t<hit.t && bench.t<floor;
    bool ground=floor<hit.t && !onBench;
    float t=onBench?bench.t:(ground?floor:hit.t);
    V p=o+ray*t,n=ground?vertical:hit.n;
    if(onBench)n=unit({bench.n.x/benchX,bench.n.y/benchY,bench.n.z});
    Material mat=(ground||onBench)?Table:s.parts[hit.id].mat;
    float visibility=0;
    constexpr int samples=13;
    for(int i=0;i<samples;i++){
        float angle=i*2.39996f,rad=.39f*std::sqrt((i+.5f)/samples);
        V offset={rad*std::cos(angle),rad*std::sin(angle),0};
        Hit h=trace(s,p+n*.002f,unit(key+offset));
        visibility+=(h.id<0?1.f:.26f)/samples;
    }
    V real=studio(n,color(palette[mat]),mat,visibility);
    if(ground || onBench){
        float contact=0;
        for(V c:{V{-1.24f,.09f,.50f},V{1.52f,-.05f,.30f}}){
            float d=(p.x-c.x)*(p.x-c.x)+(p.y-c.y)*(p.y-c.y)*1.8f;
            contact+=.24f*std::exp(-d/(c.z*c.z*1.6f))+.08f*std::exp(-d/(c.z*c.z*4));
        }
        float radius=std::hypot(p.x/benchX,p.y/benchY);
        if(ground){
            float distance=std::hypot((p.x-.05f)/benchX,(p.y-.055f)/benchY);
            real=paper*(1-.13f*(1-smooth(.90f,1.19f,distance))-.045f*(1-smooth(.92f,1.43f,distance)));
        }else if(n.z>.9f){
            real=mix(color(0xd3ddd9),color(0xe4e7df),limit(p.y*.22f+.54f))*(1-contact-.13f*(1-visibility));
            if(std::abs(radius-.951f)<.0026f)real=real*.85f;
            float hole=std::hypot(std::remainder(p.x,.31f),std::remainder(p.y,.31f));
            if(radius<.91f)real=mix(real,color(0x839694),.58f*(1-smooth(.013f,.020f,hole)));
        }else real=mix(color(0x7e9193),color(0xc6cecb),limit((p.z+.12f)/.135f));
    }
    float gx=grid(p.x,.19f,.009f), gy=grid(p.y,.19f,.009f), gz=grid(p.z,.19f,.009f);
    float lattice=std::max({gx*(1-std::abs(n.x)),gy*(1-std::abs(n.y)),gz*(1-std::abs(n.z))});
    float edge=std::pow(1-limit(dot(n,eye)),2);
    V model=mix(color(0x163b50),color(0x35677b),.55f*limit(dot(n,key))+.2f*visibility);
    if(onBench) model=model*(.76f+.24f*visibility);
    if(ground) model=mix(color(0x214455),color(0x355967),limit((p.y+1)*.18f));
    model=mix(model,color(0x82c3c6),lattice*(ground?.25f:.54f));
    if(!ground && !onBench) model=mix(model,color(0xb8e7df),edge*.65f);
    // Preserve the surface and silhouette visible through coated glass.
    model=mix(model,real,ground?.53f:(onBench?.29f:.35f));
    Hit route=trace(paths,o,ray);
    if(route.id>=0 && route.t<t)
        model=paths.parts[route.id].mat==Brass?color(0xffc684):color(0xe1ffff);
    return {real,model,t};
}
template<class F> void rows(int height,F render){
    std::vector<std::thread> threads;
    int workers=std::min(8,std::max(1,(int)std::thread::hardware_concurrency()));
    for(int j=0;j<workers;j++) threads.emplace_back([&,j]{for(int y=j;y<height;y+=workers) render(y);});
    for(auto &t:threads)t.join();
}
int main(int argc,char**argv){
    int w=argc>1?std::atoi(argv[1]):1280,h=argc>2?std::atoi(argv[2]):960;
    int count=argc>3?std::atoi(argv[3]):144;
    if(w<4||h<4||w>4096||h>4096||count<=0)return 1;
    Scene scene=makeScene(), paths;
    for(int b:{-1,0,1})for(int i=0;i<60;i++){
        if(b && i%6>=3) continue;
        paths.cyl(flight(i/60.f,b),flight((i+1)/60.f,b),b?.009f:.012f,b?Trace:Brass);
    }
    float scale=std::min(w/5.02f,h/3.70f);
    auto origin=[&](int x,int y){return center+eye*10+right*((x+.5f-w*.5f)/scale)+up*((h*.5f-y-.5f)/scale);};
    std::vector<Pixel> base(w*h);
    rows(h,[&](int y){for(int x=0;x<w;x++)base[y*w+x]=staticPixel(scene,paths,origin(x,y));});
    std::vector<unsigned char> rgb(w*h*3);
    for(int f=0;f<count;f++){
        float phase=((f+52)%144)/144.f,angle=phase*2*pi;
        float cx=w*.5f+scale*(.60f+.53f*std::sin(angle)),cy=h*.5f+scale*(.105f+.072f*std::cos(angle));
        float radius=scale*1.10f, tilt=.89f+.035f*std::sin(angle+.6f);
        float u=limit((phase-.16f)/.48f);
        V ball=flight(u,0);
        // The ball drops below the cup rim and reappears between the fingers.
        float ballRadius=.105f*(phase<.16f?smooth(.02f,.135f,phase):1-smooth(.64f,.71f,phase));
        ball.z-=.40f*smooth(.62f,.70f,phase);
        rows(h,[&](int y){for(int x=0;x<w;x++){
            float dx=(x-cx)/radius,dy=(y-cy)/radius;
            float a=(dx+.12f*dy)/tilt,b=dy-.10f*dx, r=std::sqrt(a*a+b*b);
            bool glass=r<.947f;
            int X=x,Y=y;
            if(glass){
                float magnify=.94f-.025f*r*r;
                X=std::clamp(int(cx+(x-cx)*magnify),0,w-1);
                Y=std::clamp(int(cy+(y-cy)*magnify),0,h-1);
            }
            Pixel p=base[Y*w+X]; V c=glass?p.model:p.beauty;
            if(ballRadius>.001f){
                V o=origin(X,Y); float t=ballHit(o-ball,ray,ballRadius);
                if(t>0 && t<p.depth){
                    V n=unit(o+ray*t-ball);
                    c=studio(n,color(glass?0xffbe68:0xe88341),Copper,1);
                }
            }
            if(glass){
                float glare=.06f*smooth(.5f,.95f,-b)+.065f*smooth(.65f,.98f,r);
                c=mix(c,color(0xc9fff5),glare);
            }else if(r<=1.018f){
                float t=(r-.947f)/.071f;
                float az=std::atan2(b,a);
                float glint=limit(.55f-.44f*std::cos(az-.67f)+.22f*std::cos(3*az));
                c=mix(color(0x465861),color(0xdfe5de),glint);
                if(t<.17f)c=mix(color(0x3b5359),color(0xc6d9d1),glint);
                else if(t<.29f || t>.91f)c=mix(color(0x826349),color(0xf1d19c),glint);
                else if(t>.46f && t<.80f)c=c*(.94f-.14f*(.5f+.5f*std::cos(az*168)));
            }else{
                float shadow=1-smooth(1.018f,1.045f,r);
                c=c*(1-.11f*shadow);
            }
            size_t j=(size_t(y)*w+x)*3;
            rgb[j]=std::lround(255*limit(c.x));rgb[j+1]=std::lround(255*limit(c.y));rgb[j+2]=std::lround(255*limit(c.z));
        }});
        if(std::fwrite(rgb.data(),1,rgb.size(),stdout)!=rgb.size())return 1;
    }
}
