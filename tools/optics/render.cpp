// Software studio renderer. Mesh depth, surface samples and the beauty pass share a camera.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
using std::vector;
constexpr float pi=3.141592654f;
struct V {
 float x=0,y=0,z=0;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(float k)const{return{x*k,y*k,z*k};}
};
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float len(V a){return std::sqrt(dot(a,a));}
V norm(V a){return a*(1/std::max(1e-12f,len(a)));}
float sat(float x){return std::clamp(x,0.f,1.f);}
float smooth(float lo,float hi,float x){float t=sat((x-lo)/(hi-lo));return t*t*(3-2*t);}
V mix(V a,V b,float t){return a*(1-t)+b*t;}
V rgb(unsigned c){return{float(c>>16)/255,float((c>>8)&255)/255,float(c&255)/255};}
const V bg=rgb(0x772426), chalk=rgb(0xffe9cf);
const V key=norm({-.65f,-.82f,1.3f}),rim=norm({.85f,.72f,1.05f});
const V eye=norm({.61f,-1.45f,.82f}),center={.272f,0,.407f};
struct Camera{
 V dir,right,up;float scale;int w,h;
 Camera(V d,float s,int W,int H):dir(d),right(norm(cross({0,0,1},d))),up(cross(d,right)),scale(s),w(W),h(H){}
 V project(V p)const{p=p-center;return{w*.5f+scale*dot(p,right),h*.5f-scale*dot(p,up),dot(p,dir)};}
};
struct Vertex{V p,n;};
struct Tri{Vertex v[3];int mat;};
struct Raw{float link,mat;float v[3][6];};
using Matrix=std::array<float,16>;
V transform(const Matrix&m,V v,float w){return{m[0]*v.x+m[1]*v.y+m[2]*v.z+m[3]*w,m[4]*v.x+m[5]*v.y+m[6]*v.z+m[7]*w,m[8]*v.x+m[9]*v.y+m[10]*v.z+m[11]*w};}
template<class T> vector<T> read(const std::string&path){
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error(path);
 size_t size=f.tellg();if(size%sizeof(T))throw std::runtime_error("invalid mesh data");
 vector<T> out(size/sizeof(T));f.seekg(0);f.read((char*)out.data(),size);return out;
}
void disk(vector<Tri>&mesh,V c,float sx,float sy,float h,int mat){
 // Elliptical paddle layers, including the plywood blade and rubber faces.
 for(int i=0;i<96;i++){
  float a=i*2*pi/96,b=(i+1)*2*pi/96;
  V x={sx*std::cos(a),sy*std::sin(a),0},y={sx*std::cos(b),sy*std::sin(b),0},z={0,0,h},n={0,0,1};
  V nx=norm({x.x/(sx*sx),x.y/(sy*sy),0}),ny=norm({y.x/(sx*sx),y.y/(sy*sy),0});
  mesh.push_back({{{c+z,n},{c+y+z,n},{c+x+z,n}},mat});
  mesh.push_back({{{c,n*-1},{c+x,n*-1},{c+y,n*-1}},mat});
  mesh.push_back({{{c+x,nx},{c+x+z,nx},{c+y+z,ny}},mat});
  mesh.push_back({{{c+x,nx},{c+y+z,ny},{c+y,ny}},mat});
 }
}
template<class F>void raster(const Tri&t,const Camera&cam,F visit){
 V p[3];for(int k=0;k<3;k++)p[k]=cam.project(t.v[k].p);
 float ax=p[1].x-p[0].x,ay=p[1].y-p[0].y,bx=p[2].x-p[0].x,by=p[2].y-p[0].y,det=ax*by-ay*bx;
 if(std::abs(det)<.00001f)return;
 int x0=std::max(0,(int)std::floor(std::min({p[0].x,p[1].x,p[2].x}))),x1=std::min(cam.w-1,(int)std::ceil(std::max({p[0].x,p[1].x,p[2].x})));
 int y0=std::max(0,(int)std::floor(std::min({p[0].y,p[1].y,p[2].y}))),y1=std::min(cam.h-1,(int)std::ceil(std::max({p[0].y,p[1].y,p[2].y})));
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
  float sx=x+.5f-p[0].x,sy=y+.5f-p[0].y,u=(sx*by-sy*bx)/det,v=(ax*sy-ay*sx)/det,w=1-u-v;
  if(std::min({u,v,w})>=0)visit(x,y,w*p[0].z+u*p[1].z+v*p[2].z,w,u,v);
 }
}
struct Layer{
 vector<V> beauty,points,depth;
};
float noise(unsigned &state){state=state*1664525+1013904223;return (state>>8)*(1.f/16777216);}
V light(V n,int mat,float shadow){
 const unsigned colors[]={0xdeddd6,0xb9c0c0,0x272b31,0x729495,0xcf9d71,0x382b2a,0xbf5445,0xf89648};
 V color=rgb(colors[mat]);float kd=sat(dot(n,key)),back=sat(dot(n,rim));
 float sky=.5f+.5f*n.z;
 float spec=std::pow(sat(dot(n,norm(key+eye))),34);
 float soft=smooth(.80f,.98f,dot(n,norm(V{-.9f,-1,.65f})));
 float edge=std::pow(1-sat(dot(n,eye)),3);
 return color*(.39f+.20f*sky+.44f*kd*shadow+.18f*back)+rgb(0xffe8d4)*(.12f*spec+.085f*soft)+rgb(0xd4e1ef)*(.13f*edge+.08f*back*back);
}
V depthColor(float cameraZ){
 // A fixed far-to-near scale keeps a surface's color consistent as a lens moves.
 float t=sat((cameraZ+.30f)/.58f);
 V far=rgb(0x51458b), middle=rgb(0x45a5ae), near=rgb(0xffe5a0);
 return t<.5f?mix(far,middle,t*2):mix(middle,near,2*t-1);
}

Layer studio(const vector<Tri>&mesh,const Camera&cam,V ball,float radius){
 int w=cam.w,h=cam.h; Camera sun(key,580,700,700);
 vector<float> shade(sun.w*sun.h,-10),z(w*h,-10);vector<V> normal(w*h),position(w*h);vector<int> material(w*h,-1);
 for(auto&t:mesh){
  raster(t,sun,[&](int x,int y,float d,float,float,float){auto &s=shade[y*sun.w+x];s=std::max(d,s);});
  raster(t,cam,[&](int x,int y,float d,float a,float b,float c){int i=y*w+x;if(d<=z[i])return;
   z[i]=d;material[i]=t.mat;position[i]=t.v[0].p*a+t.v[1].p*b+t.v[2].p*c;
   auto n=t.v[0].n*a+t.v[1].n*b+t.v[2].n*c;normal[i]=norm(n);
  });
 }
 Layer l{vector<V>(w*h,bg),vector<V>(w*h,bg),vector<V>(w*h,bg)};
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int i=y*w+x;if(material[i]<0){
   V plane=center+cam.right*((x+.5f-w*.5f)/cam.scale)+cam.up*((h*.5f-y-.5f)/cam.scale);
   plane=plane-cam.dir*(plane.z/cam.dir.z);
   float contact=std::exp(-50*plane.x*plane.x-65*plane.y*plane.y);
   l.beauty[i]=bg*(1-.25f*contact);continue;
  }
  const V p=position[i],n=normal[i],s=sun.project(p);
  float shadow=0;
  for(int j=0;j<12;j++){float a=j*2.39996f,r=3*std::sqrt(j+.5f);int X=std::clamp((int)(s.x+r*std::cos(a)),0,sun.w-1),Y=std::clamp((int)(s.y+r*std::sin(a)),0,sun.h-1);
   shadow+=shade[Y*sun.w+X]>s.z+.009f?.035f:1.f/12;
  }
  if(material[i]==5){
   // The finite light source softens the shadow as the ball rises above the blade.
   V delta=ball-p;float along=dot(delta,key);
   if(along>0){float lateral=len(delta-key*along),blur=.003f+along*.21f;
    shadow*=.17f+.83f*smooth(radius-blur,radius+blur,lateral);}
  }
  l.beauty[i]=light(n,material[i],shadow);
  l.depth[i]=depthColor(z[i]);
 }
 // Uniform surface-area samples, anchored in triangle space across all poses.
 unsigned seed=42177;
 for(const auto&t:mesh){
  float area=.5f*len(cross(t.v[1].p-t.v[0].p,t.v[2].p-t.v[0].p));
  int count=int(area*49000+noise(seed));
  for(int k=0;k<count;k++){
   float a=std::sqrt(noise(seed)),b=noise(seed);
   V p=t.v[0].p*(1-a)+t.v[1].p*(a*(1-b))+t.v[2].p*(a*b),q=cam.project(p);
   int X=int(q.x),Y=int(q.y);if(X<1||X>=w-2||Y<1||Y>=h-2||z[Y*w+X]>q.z+.0038f)continue;
   float brightness=.36f+.56f*sat(dot(normal[Y*w+X],key))+.08f*sat(dot(normal[Y*w+X],eye));
   V tint=mix(rgb(0xe5a181),chalk,brightness);
   for(int y=Y-1;y<=Y+1;y++)for(int x=X-1;x<=X+1;x++){
    float dx=x+.5f-q.x,dy=y+.5f-q.y;
    float alpha=(.30f+.70f*brightness)*sat(1.84f-std::sqrt(dx*dx+dy*dy));
    int i=y*w+x;l.points[i]=mix(l.points[i],tint,alpha);
   }
  }
 }
 return l;
}
struct Lens {
 float x,y,r;
 float mask(float px,float py) const {
  float dx=px-x,dy=py-y;
  return sat((r*r-dx*dx-dy*dy)/(2*r)+.5f);
 }
 float rim(float px,float py) const {
  float dx=px-x,dy=py-y;
  return sat(1.15f-std::abs(r*r-dx*dx-dy*dy)/(2*r));
 }
};

int main(int argc,char**argv){
 if(argc<3){std::cerr<<"render scene-directory frame-count [width height]\n";return 1;}
 std::string dir=argv[1];int frames=std::atoi(argv[2]),w=argc>3?std::atoi(argv[3]):1056,h=argc>4?std::atoi(argv[4]):816;
 int links,hand,loopFrames;float radius;
 std::ifstream info(dir+"/scene.txt");if(!(info>>links>>hand>>loopFrames>>radius))return 1;
 auto raw=read<Raw>(dir+"/triangles.bin");auto poses=read<Matrix>(dir+"/poses.bin");
 struct Shot{float u;V ball;struct Prediction{V p;float alpha;} ghost[3];};
 auto shots=read<Shot>(dir+"/shots.bin");
 if(shots.size()!=size_t(loopFrames)||poses.size()!=size_t(loopFrames*links))return 1;
 Camera cam(eye,h/.94f,w,h);
 vector<unsigned char> frame(w*h*3);
 int first=argc>5?std::atoi(argv[5]):0;
 for(int f=0;f<frames;f++){
  int pose=(first+f)%loopFrames;const auto &shot=shots[pose];
  const auto &wrist=poses[pose*links+hand];float cycle=float(pose)/loopFrames;
  vector<Tri>mesh;mesh.reserve(raw.size()+2000);
  for(const auto&f:raw){Tri t;t.mat=(int)f.mat;auto&m=poses[pose*links+(int)f.link];
   for(int k=0;k<3;k++){auto u=f.v[k];t.v[k]={transform(m,{u[0],u[1],u[2]},1),transform(m,{u[3],u[4],u[5]},0)};}
   if(len(t.v[0].n)<.01f){V n=norm(cross(t.v[1].p-t.v[0].p,t.v[2].p-t.v[0].p));for(auto &v:t.v)v.n=n;}
   mesh.push_back(t);
  }
  // Assemble the blade in its own coordinates, then attach it to the hand.
  size_t firstPaddle=mesh.size();V grip={0,0,0};
  disk(mesh,grip+V{.044f,0,-.006f},.087f,.0125f,.013f,4);
  V blade=grip+V{.153f,0,-.0035f};
  disk(mesh,blade,.084f,.073f,.006f,4);
  disk(mesh,blade+V{0,0,.006f},.084f,.073f,.003f,5);
  disk(mesh,blade-V{0,0,.002f},.084f,.073f,.002f,6);
  for(size_t k=firstPaddle;k<mesh.size();k++)for(auto &v:mesh[k].v){
   v.p=transform(wrist,{v.p.x,-v.p.y,.104f-v.p.z},1);
   v.n=transform(wrist,{v.n.x,-v.n.y,-v.n.z},0);
  }
  Layer layer=studio(mesh,cam,shot.ball,radius);
  V real=cam.project(shot.ball);float rr=radius*cam.scale;
  std::array<V,3> future;for(int j=0;j<3;j++)future[j]=cam.project(shot.ghost[j].p);
  float cue=smooth(.29f,.49f,shot.u);
  // The centers follow opposite sides of a single orbit, from the base to the volley.
  float angle=2*pi*cycle+pi-.32f;
  float ox=.239f*w*std::cos(angle);
  float oy=h*(.175f*std::sin(angle)-.126f*std::cos(angle));
  Lens cloudLens{w*.49f+ox,h*.455f+oy,w*.181f};
  Lens depthLens{w*.49f-ox,h*.455f-oy,w*.163f};
  // Project a fixed set of sphere samples for the ball's point-cloud view.
  int ballPatch=int(std::ceil(rr))+2,side=2*ballPatch+1;
  int patchX=int(real.x)-ballPatch,patchY=int(real.y)-ballPatch;
  vector<float> ballPoints(side*side);
  for(int k=0;k<400;k++){
   float z=1-2*(k+.5f)/400,rad=std::sqrt(1-z*z),a=k*2.39996323f+cycle*4*pi;
   V n={rad*std::cos(a),rad*std::sin(a),z};
   if(dot(n,eye)<=0)continue;
   V screen=cam.project(shot.ball+n*radius);
   float px=screen.x-patchX,py=screen.y-patchY;
   for(int y=int(py)-1;y<=int(py)+1;y++)for(int x=int(px)-1;x<=int(px)+1;x++){
    if(x<0||x>=side||y<0||y>=side)continue;
    float dx=x+.5f-px,dy=y+.5f-py;
    auto &point=ballPoints[y*side+x];
    point=std::max(point,sat(1.68f-std::sqrt(dx*dx+dy*dy)));
   }
  }
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int i=y*w+x;
   float cloud=cloudLens.mask(x,y);
   float depth=depthLens.mask(x,y);
   V c=layer.beauty[i];
   if(cloud>0)c=mix(c,layer.points[i]*.93f,cloud);
   if(depth>0)c=mix(c,layer.depth[i]*.96f,depth);
   {
    for(int j=2;j>=0;j--){float dx=(x+.5f-future[j].x)/rr,dy=(y+.5f-future[j].y)/rr,sq=dx*dx+dy*dy;
     if(sq<1){float ring=smooth(.80f,.95f,sq);c=mix(c,rgb(0xffcd92),(.10f+.56f*ring)*shot.ghost[j].alpha*cue);}}
    float dx=(x+.5f-real.x)/rr,dy=(real.y-y-.5f)/rr,sq=dx*dx+dy*dy;
    if(sq<1){V n=cam.right*dx+cam.up*dy+eye*std::sqrt(1-sq);
     V surface=light(n,7,1);float seam=std::abs(n.x*.53f+n.z*.78f+n.y*.29f);
     surface=surface*(.94f+.06f*smooth(.004f,.025f,seam));
     // Ink markings rotate with the shell, completing two turns per loop.
     float spin=cycle*4*pi-.4f;
     float s=n.x*std::cos(spin)-n.y*std::sin(spin),v=n.z-.14f;
     if(n.y*std::cos(spin)+n.x*std::sin(spin)<0){
      float stamp=std::hypot(s,v*1.45f);
      float ink=(1-smooth(.018f,.040f,std::abs(stamp-.18f)))*.62f;
      if(std::abs(v)<.027f && std::abs(s)<.115f)ink=.69f;
      surface=mix(surface,rgb(0x633c32),ink);
     }
     if(cloud>0){
      float point=ballPoints[(y-patchY)*side+(x-patchX)];
      surface=mix(surface,mix(bg*.93f,chalk,point),cloud);
     }
     if(depth>0)surface=mix(surface,depthColor(real.z+radius*std::sqrt(1-sq))*.96f,depth);
     c=mix(c,surface,sat((1-sq)*rr));}
   }
   float rim=std::max(cloudLens.rim(x,y),depthLens.rim(x,y));
   c=mix(c,chalk,.36f*rim);
   frame[i*3]=std::lround(sat(c.x)*255);frame[i*3+1]=std::lround(sat(c.y)*255);frame[i*3+2]=std::lround(sat(c.z)*255);
  }
  if(std::fwrite(frame.data(),1,frame.size(),stdout)!=frame.size())return 1;
 }
}
