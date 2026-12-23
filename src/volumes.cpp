// Project-specific sprite baker for the stylized ember plume.
// Run from the source root. Writes a 4x4 RGBA8 flipbook, no image input.
// Each pixel is integrated through an evolving three-dimensional noise volume.
#include <cmath>
#include <cstdio>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <atomic>
#include <vector>
struct P {
 float x,y,z;
 P operator+(P b) const{return {x+b.x,y+b.y,z+b.z};}
 P operator-(P b) const{return {x-b.x,y-b.y,z-b.z};}
 P operator*(float a) const{return {x*a,y*a,z*a};}
 float norm()const{return sqrtf(x*x+y*y+z*z);}
};
float saturate(float t){return t<0.f?0.f:t>1.f?1.f:t;}
float mix(float a,float b,float t){return a+(b-a)*t;}
P mix(P a,P b,float t){return a+(b-a)*t;}
float cubic(float x){return x*x*(3.f-2.f*x);}
float smooth(float a,float b,float x){return cubic(saturate((x-a)/(b-a)));}
constexpr int edge=64,cell=512,wide=cell*4;
static float grid[edge*edge*edge];
static unsigned char out[wide*wide*4];
inline float field(P p){
 // Shift into the positive quadrant so truncation gives the enclosing cell.
 p=p+P{512.0f,512.0f,512.0f};
 int x=int(p.x),y=int(p.y),z=int(p.z);
 float u=cubic(p.x-x),v=cubic(p.y-y),w=cubic(p.z-z);
 int x1=(x+1)&63,y1=((y+1)&63)*64,z1=((z+1)&63)*4096;
 x&=63;y=(y&63)*64;z=(z&63)*4096;
 float a=mix(grid[x+y+z],grid[x1+y+z],u);
 float b=mix(grid[x+y1+z],grid[x1+y1+z],u);
 float c=mix(grid[x+y+z1],grid[x1+y+z1],u);
 float d=mix(grid[x+y1+z1],grid[x1+y1+z1],u);
 return mix(mix(a,b,v),mix(c,d,v),w);
}
inline P twist(P p){
 return { .82f*p.x-.48f*p.y+.31f*p.z,
          .55f*p.x+.79f*p.y-.29f*p.z,
         -.11f*p.x+.41f*p.y+.902f*p.z };
}
unsigned char channel(float v){return (unsigned char)(255.f*sqrtf(saturate(v))+.5f);}
void draw(int row){
 int frame=row/cell;
 int y=row%cell;
 float t=float(frame)/15.f;
 float v=1.f-(2.f*y+1.f)/cell;
 for(int i=0;i<cell;i++){
  float u=(i*2.f+1.f)/cell-1.f;
  float radius=u*u+v*v;
  if(radius>.871f)continue;
  int index=4*((i+cell*(frame%4))+(y+cell*(frame/4))*wide);
  float alpha=0.f;
  P linear{};
  float zmax=sqrtf(.89f-radius);
  const float step=.017f;
  // Camera-parallel front-to-back volume integration. A family of connected
  // lobes curls around a shared central cavity, with a cooler velvet rim.
  for(float z=zmax;z>=-zmax&&alpha<.996f;z-=step){
   P p{u,v,z};
   float radial=p.norm();
   float angle=1.08f*t*(.68f+radial)+.44f*v;
   P a{u*cosf(angle)+z*sinf(angle),v-t*.17f,-u*sinf(angle)+z*cosf(angle)};
   a=a+P{3.72f,-2.14f,4.78f};
   P curl{field(a*2.7f),field(a*2.8f+P{2.34f,3.5f,5.f}),field(a*2.6f+P{-3.3f,9.8f,1.3f})};
   P q=twist(a+curl*.12f)*3.65f;
   float b=field(q);
   float dist=radial-.577f-.184f*b-.088f*curl.x;
   if(dist>.194f)continue;
   P d=twist(q)*2.11f+P{.45f*t,-.58f*t,.72f*t};
   float f=field(d);
   P e=twist(d)*2.08f;
   float g=field(e);
   float h=field(twist(e)*2.15f+curl*.41f);
   float k=field(e*4.27f);
   float detail=.103f*f+.058f*g+.035f*h+.018f*k;
   float boundary=-dist+detail;
   if(boundary<-.047f)continue;
   float wisps=field(twist(e)*8.17f);
   float volume=smooth(-.042f,.103f,boundary+.012f*wisps)*smooth(.93f,.82f,radial);
   float layer=saturate(volume*(.32f+.11f*h+.08f*k));
   float noise=.34f*f+.265f*g+.144f*h+.103f*k+.047f*wisps;
   float light=saturate(.46f+.37f*v+.11f*z-.2f*u+.22f*noise);
   float heat=saturate(.89f-.45f*t-.19f*v+.82f*noise-.31f*radial+.34f*boundary+.17f*curl.x);
   float fissure=smooth(.27f,.71f,heat);
   P ash=mix(P{.003f,.002f,.002f},P{.108f,.089f,.072f},light*light);
   P c=mix(ash,P{.65f,.045f,.005f},smooth(.22f,.64f,heat));
   c=mix(c,P{.99f,.324f,.025f},smooth(.49f,.80f,heat));
   c=mix(c,P{1.f,.827f,.351f},smooth(.75f,.993f,heat));
   c=c+P{.06f,.016f,.001f}*(fissure*light);
   float gain=layer*(1.f-alpha);
   linear=linear+c*gain;alpha+=gain;
  }
  if(alpha<=.001f)continue;
  P color=linear*(1.f/alpha);
  out[index]=channel(color.x);out[index+1]=channel(color.y);out[index+2]=channel(color.z);
  out[index+3]=uint8_t(255.f*saturate(alpha)*smooth(.926f,.78f,sqrtf(radius))+.5f);
 }
}
int main(){
 uint32_t seed=73141;
 for(float& x:grid){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;x=seed/2147483648.f-1.f;}
 std::atomic<int> next{0};
 auto go=[&](){for(;;){int row=next.fetch_add(1);if(row>=cell*16)return;draw(row);if(row%cell==0){printf("Volume %d/16\n",row/cell+1);fflush(stdout);}}};
 std::vector<std::thread> pool;
 for(unsigned j=0;j<std::min(10u,std::max(2u,std::thread::hardware_concurrency()/2));j++)pool.emplace_back(go);
 for(auto& t:pool)t.join();
 auto file=fopen("work/roll.rgba","wb");
 if(!file)return 2;
 fwrite(out,1,sizeof(out),file);fclose(file);
}
