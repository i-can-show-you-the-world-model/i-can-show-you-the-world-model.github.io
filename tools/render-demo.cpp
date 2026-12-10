// Render the workshop's illustrative rover sequence as RGB frames for FFmpeg.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

struct V {
  float x, y, z;
  V operator+(V b) const { return {x+b.x, y+b.y, z+b.z}; }
  V operator-(V b) const { return {x-b.x, y-b.y, z-b.z}; }
  V operator*(float s) const { return {x*s, y*s, z*s}; }
};
float dot(V a, V b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
V unit(V v) { return v * (1.f / std::sqrt(dot(v,v))); }
V mix(V a, V b, float t) { return a*(1-t)+b*t; }
V rgb(unsigned color) {
  return {float(color>>16)/255.f, float((color>>8)&255)/255.f,float(color&255)/255.f};
}
float ease(float a, float b, float t) {
  const float x = std::clamp((t-a)/(b-a),0.f,1.f);
  return x*x*(3-2*x);
}

enum Shape { Box, Sphere };
struct Object {
  Shape shape;
  V center, size, color;
  float angle, glow;
  bool carpet;
};
struct Scene {
  std::vector<Object> objects;
  void box(V center,V half,V color,float angle=0,bool carpet=false) {
    objects.push_back({Box,center,half,color,angle,0,carpet});
  }
  void sphere(V center,V radii,V color,float angle=0,float glow=0) {
    objects.push_back({Sphere,center,radii,color,angle,glow,false});
  }
};
V rotate(V v, float a) {
  return {v.x*std::cos(a)-v.y*std::sin(a), v.x*std::sin(a)+v.y*std::cos(a), v.z};
}

float intersect(const Object &o, V origin, V ray, V *normal = nullptr) {
  const V p = rotate(origin-o.center,-o.angle);
  const V d = rotate(ray,-o.angle);
  if (o.shape==Sphere) {
    const V q={p.x/o.size.x,p.y/o.size.y,p.z/o.size.z};
    const V e={d.x/o.size.x,d.y/o.size.y,d.z/o.size.z};
    const float a=dot(e,e), b=dot(q,e), c=dot(q,q)-1;
    const float disc=b*b-a*c;
    if (disc<=0) return 1e8f;
    const float t=(-b-std::sqrt(disc))/a;
    if (t<=0) return 1e8f;
    if (normal) {
      const V hit=q+e*t;
      *normal=rotate(unit({hit.x/o.size.x,hit.y/o.size.y,hit.z/o.size.z}),o.angle);
    }
    return t;
  }
  const float pp[]={p.x,p.y,p.z}, dd[]={d.x,d.y,d.z}, ss[]={o.size.x,o.size.y,o.size.z};
  float enter=0, leave=1e8f;
  int axis=0;
  for (int i=0;i<3;++i) {
    if (std::abs(dd[i])<1e-5f) {
      if (std::abs(pp[i])>ss[i]) return 1e8f;
      continue;
    }
    float first=(-ss[i]-pp[i])/dd[i], last=(ss[i]-pp[i])/dd[i];
    if (first>last) std::swap(first,last);
    if (first>enter) { enter=first; axis=i; }
    leave=std::min(leave,last);
    if (enter>leave) return 1e8f;
  }
  if (enter<=0) return 1e8f;
  if (normal) {
    float n[3]={0,0,0};
    n[axis]=dd[axis]>0?-1.f:1.f;
    *normal=rotate({n[0],n[1],n[2]},o.angle);
  }
  return enter;
}

V weave(V p) {
  const float x=std::abs(p.x), y=std::abs(p.y);
  if (x>2.51f || y>1.15f) return rgb(0x153044);
  if (x>2.44f || y>1.08f || (x>2.29f && x<2.32f) || (y>0.94f && y<0.97f))
    return rgb(0xd3ab5e);
  if (x>2.32f || y>0.97f) {
    const float edge=x>2.32f?p.y:p.x;
    return std::abs(std::remainder(edge,0.22f))<0.048f ? rgb(0x62a8b4) : rgb(0x1a425d);
  }
  const float dx=std::abs(std::remainder(p.x,0.74f));
  const float dy=std::abs(std::remainder(p.y,0.62f));
  const float ring=dx+dy;
  if (std::abs(ring-0.23f)<0.017f || (ring<0.052f)) return rgb(0x508797);
  const float threads=0.012f*std::sin(p.x*380)*std::sin(p.y*410);
  return rgb(0x275168) + V{threads,threads,threads};
}

Scene stage(float t) {
  Scene s;
  const V navy=rgb(0x173348), brass=rgb(0xc69b52);
  const V ceramic=rgb(0xe2e6df), steel=rgb(0x849fb2);
  const V tire=rgb(0x1c3040), aqua=rgb(0x72e3ff);
  s.box({0,0,-0.19f},{2.72f,1.34f,0.12f},navy);
  s.box({0,0,-0.26f},{2.66f,1.27f,0.025f},brass);
  s.box({0,0,-0.046f},{2.55f,1.19f,0.03f},navy,0,true);
  const float lift=ease(2.0f,2.6f,t);
  const float later=ease(3.10f,5.65f,t);
  const float alpha=0.52f*lift;
  const V tint=mix(rgb(0x31576c),rgb(0xef9966),alpha+0.16f);
  for (int i=0;i<3;++i) {
    s.box({0.31f+0.32f*i,0.07f,0.012f*lift},{0.145f,0.318f,0.025f+0.092f*lift},tint);
  }
  const float x=-1.65f+0.71f*ease(0,1.5f,t)+2.42f*later;
  const float y=-0.02f+0.70f*std::sin(later*2.68f);
  const float heading=0.55f*ease(2.77f,3.45f,t)-0.84f*ease(4.14f,5.12f,t);
  const V center={x,y,0};
  auto pos=[&](V p){return center+rotate(p,heading);};
  for (float a:{-0.28f,0.28f}) {
    for (float b:{-0.29f,0.29f}) {
      s.sphere(pos({a,b,0.158f}),{0.169f,0.091f,0.17f},tire,heading);
      s.sphere(pos({a,b*1.24f,0.158f}),{0.104f,0.038f,0.104f},steel,heading);
      s.sphere(pos({a,b*1.35f,0.158f}),{0.052f,0.017f,0.052f},navy,heading);
    }
  }
  s.box(pos({0,0,0.277f}),{0.407f,0.247f,0.092f},ceramic,heading);
  s.box(pos({-0.01f,0,0.374f}),{0.324f,0.225f,0.024f},steel,heading);
  s.box(pos({-0.17f,0,0.482f}),{0.058f,0.066f,0.12f},ceramic,heading);
  s.box(pos({-0.107f,0,0.613f}),{0.145f,0.115f,0.078f},ceramic,heading);
  s.box(pos({0.040f,0,0.61f}),{0.016f,0.099f,0.045f},navy,heading);
  s.sphere(pos({0.057f,0,0.612f}),{0.027f,0.043f,0.038f},aqua,heading,0.55f);
  s.box(pos({0.11f,-0.25f,0.3f}),{0.08f,0.013f,0.014f},aqua,heading);
  s.box(pos({0.39f,0,0.275f}),{0.075f,0.084f,0.04f},steel,heading);
  const float probe=ease(1.42f,1.9f,t)-ease(2.2f,2.88f,t);
  s.box(pos({0.46f+probe*0.44f,0,0.267f}),{0.118f+probe*0.44f,0.029f,0.028f},ceramic,heading);
  s.box(pos({0.58f+probe*0.88f,0,0.215f-probe*0.055f}),{0.027f,0.026f,0.072f+probe*0.052f},steel,heading);
  s.sphere(pos({0.58f+probe*0.88f,0,0.131f-probe*0.105f}),{0.043f,0.043f,0.033f},aqua,heading,0.6f);

  // Projected route markers. The orange route ends at the newly exposed obstacle.
  for (int i=0;i<23;++i) {
    const float f=float(i)/22.f;
    if (i%2==0 && (lift<0.85f || f<0.51f)) {
      const V route=mix(aqua,rgb(0xffa273),lift);
      s.sphere({-0.43f+2.02f*f,-0.025f,0.022f},{0.029f,0.020f,0.013f},route,0,0.5f);
    }
    if (lift>0.12f && f<lift+0.02f) {
      s.sphere({-0.56f+2.43f*f,0.08f+0.72f*std::sin(f*2.65f),0.026f},
               {0.038f,0.027f,0.019f},aqua,0,0.65f);
    }
  }
  return s;
}

V shade(const Scene &s,V o,V ray) {
  float far=1e8f;
  const Object *hit=nullptr;
  for (const auto &ob:s.objects) {
    const float t=intersect(ob,o,ray);
    if (t<far) { far=t; hit=&ob; }
  }
  const float floor=(-0.34f-o.z)/ray.z;
  if (floor>0 && floor<far) {
    const V p=o+ray*floor;
    const float dist=std::hypot(p.x*0.4f,p.y*0.7f);
    const float halo=std::exp(-0.17f*dist*dist);
    const float drop=std::exp(-0.95f*(std::pow(std::max(0.f,std::abs(p.x)-2.33f),2)+
        std::pow(std::max(0.f,std::abs(p.y)-0.94f),2)));
    return mix(rgb(0x0b1832),rgb(0x284c73),halo)*(1-0.57f*drop);
  }
  if (!hit) return rgb(0x0b1832);

  V n;
  intersect(*hit,o,ray,&n);
  const V p=o+ray*far;
  const V light=unit({-1,-1.4f,3.4f});
  float shade=1;
  if (dot(n,light)>0) {
    for (const auto &ob:s.objects) {
      if (&ob!=hit && intersect(ob,p+n*0.003f,light)<8) { shade=0.32f; break; }
    }
  }
  const bool isWeave=hit->carpet && n.z>0.5f;
  const V color=isWeave?weave(p):hit->color;
  const V halfVector=unit(light-ray);
  const float diffuse=std::max(0.f,dot(n,light));
  const float specular=std::pow(std::max(0.f,dot(n,halfVector)),26)*(isWeave?0.05f:0.17f);
  const float rim=0.15f*std::pow(1-std::max(0.f,dot(n,ray*(-1))),2);
  return color*(0.49f+0.53f*diffuse*shade+hit->glow) + rgb(0xa3cafa)*(rim+specular*shade);
}

int main(int argc,char **argv) {
  const int w=argc>1?std::atoi(argv[1]):960, h=argc>2?std::atoi(argv[2]):440;
  const int frames=argc>3?std::atoi(argv[3]):144;
  const float start=argc>4?std::atof(argv[4]):0;
  if (w<=0 || h<=0 || frames<=0 || w>1920 || h>1080) return 1;
  std::vector<unsigned char> pixels(size_t(w)*h*3);
  const V camera={3.9f,-6.6f,5.12f};
  const V forward=unit(V{0.05f,0,0.02f}-camera);
  const V right=unit(cross(forward,{0,0,1}));
  const V up=cross(right,forward);
  const float spread=0.315f/std::min(1.2f,(float)w/h);
  const int workers=8;
  for (int f=0;f<frames;++f) {
    const auto s=stage(start+f/24.f);
    std::vector<std::thread> threads;
    for (int j=0;j<workers;++j) {
      threads.emplace_back([&,j] {
        for (int y=j;y<h;y+=workers) for (int x=0;x<w;++x) {
          const float sx=(2*x+1.f-w)/h*spread;
          const float sy=(h-2*y-1.f)/h*spread;
          const V ray=unit(forward+right*sx+up*sy);
          const V c=shade(s,camera,ray);
          auto byte=[](float v){return (unsigned char)(255*std::clamp(v,0.f,1.f));};
          const size_t i=(size_t(y)*w+x)*3;
          pixels[i]=byte(c.x);pixels[i+1]=byte(c.y);pixels[i+2]=byte(c.z);
        }
      });
    }
    for (auto &thread:threads) thread.join();
    if (std::fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size()) return 1;
  }
}
