#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <array>
#include <string>
using namespace std;
constexpr float pi=3.141592654f;
inline float sat(float x){return min(1.f,max(0.f,x));}
inline float sm(float a,float b,float x){ x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline float sq(float x){return x*x;}
inline float gauss(float x){return expf(-x*x);}
inline float rnd(int k){
 uint32_t x=uint32_t(k)*0x8264a70b+56789;
 x ^= x>>16; x*=0x7feb352du;x ^= x>>15;x*=0x846ca68bu;x^=x>>16;
 return (x&0xffffff)/float(0x1000000);
}
struct V{
 float x,y,z;
 V(float x=0,float y=0,float z=0):x(x),y(y),z(z){}
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float a)const{return {x*a,y*a,z*a};}
 V operator*(V a)const{return {x*a.x,y*a.y,z*a.z};}
 V operator/(float a)const{return *this*(1/a);}
 V operator-()const{return {-x,-y,-z};}
 void operator+=(V a){*this=*this+a;}
 float len()const{return sqrtf(x*x+y*y+z*z);}
 V unit()const{return *this/(len()+1e-12f);}
 V rx(float a)const{return {x,y*cosf(a)-z*sinf(a),z*cosf(a)+y*sinf(a)};}
 V ry(float a)const{return {x*cosf(a)+z*sinf(a),y,z*cosf(a)-x*sinf(a)};}
 V rz(float a)const{return {x*cosf(a)-y*sinf(a),x*sinf(a)+y*cosf(a),z};}
};
const V white(1,1,1),X(1,0,0),Y(0,1,0),Z(0,0,1);
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
template<class T> T mix(T a,T b,float w){return a+(b-a)*w;}
struct Img{
 int w,h; vector<V> a;
 void read(uint8_t* p,int W,int H){w=W;h=H;a.resize(w*h);for(auto &v:a){v=V(p[0],p[1],p[2]);p+=3;}}
 V sample(float x,float y)const{
  x=min(w-1.01f,max(.0f,x));y=min(h-1.01f,max(.0f,y));int i=int(x),j=int(y);const V *p=a.data()+j*w+i;
  return mix(mix(*p,p[1],x-i),mix(p[w],p[w+1],x-i),y-j);
 }
};
Img maps[10], mip[10][5];
extern "C" void texture(int i,uint8_t *p,int w,int h){maps[i].read(p,w,h);
 for(int k=0;k<5;k++){
  auto &m=mip[i][k];auto &n=k?mip[i][k-1]:maps[i];m.w=n.w/2;m.h=n.h/2;
  m.a.resize(m.w*m.h);
  for(int y=0;y<m.h;y++)for(int x=0;x<m.w;x++)
   m.a[x+y*m.w]=n.sample(2*x+.5f,2*y+.5f);
 }}
struct P{V p;float u=0,v=0;V tint=white;};
struct Screen{float x,y,d,u,v;V c;};
struct Scene{
 int W,H;float t,s,focus; V cam,rt,up,look;vector<V> film; vector<float>depth;
 Scene(int w,int h,float T):W(w),H(h),t(T),s(W/1672.f),film(W*H),depth(W*H){}
 void camera(V pos,float yaw,float pitch,float roll,float f){
  cam=pos;focus=f*s;look=Z.rx(-pitch).ry(yaw);up=Y.rz(roll).rx(-pitch).ry(yaw);rt=X.rz(roll).rx(-pitch).ry(yaw);
 }
 Screen pr(P a)const{
  V r=a.p-cam;float d=1.f/max(.018f,dot(r,look));
  return {W*.5f+focus*dot(r,rt)*d,H*.5f-focus*dot(r,up)*d,d,a.u*d,a.v*d,a.tint*d};
 }
 void tri(const Img* tex,Screen a,Screen b,Screen c,bool cut=false){
  float lo=min({a.x,b.x,c.x}),hi=max({a.x,b.x,c.x}),top=min({a.y,b.y,c.y}),bot=max({a.y,b.y,c.y});
  if(lo>=W||hi<0||top>=H||bot<0||min({a.d,b.d,c.d})>55.f)return;
  int x0=max(0,int(ceilf(lo))),x1=min(W-1,int(hi)),y0=max(0,int(ceilf(top))),y1=min(H-1,int(bot));
  float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y,det=bx*cy-by*cx;
  if(fabsf(det)<1e-6f)return;
  if(tex){
   float du=b.u/b.d-a.u/a.d,dv=b.v/b.d-a.v/a.d,eu=c.u/c.d-a.u/a.d,ev=c.v/c.d-a.v/a.d;
   float ratio=fabsf((du*ev-dv*eu)/det);
   int level=0;
   while(ratio>3.35f&&level<5){ratio*=.25f;++level;}
   if(level){
    tex=&mip[tex-maps][level-1];float f=1.f/(1<<level);
    a.u*=f;a.v*=f;b.u*=f;b.v*=f;c.u*=f;c.v*=f;
   }
  }
  float r=1.f/det; bx*=r;by*=r;cx*=r;cy*=r;
  for(int y=y0;y<=y1;y++){
   int k=y*W+x0;float dy=y-a.y;
   for(int x=x0;x<=x1;x++,k++){
    float dx=x-a.x,wb=dx*cy-dy*cx,wc=dy*bx-dx*by,wa=1-wb-wc;
    if(min({wa,wb,wc})<-.00004f)continue;
    float d=a.d*wa+b.d*wb+c.d*wc;
    if(d<=depth[k])continue;
    float m=1/d; V color=(a.c*wa+b.c*wb+c.c*wc)*m;
    if(tex){
     V base=tex->sample((a.u*wa+b.u*wb+c.u*wc)*m,(a.v*wa+b.v*wb+c.v*wc)*m);
     if(cut&&base.x+base.y+base.z<17)continue;
     color=color*base;
    }
    film[k]=color;depth[k]=d;
   }
  }
 }
 template<class F>void mesh(int id,int nx,int ny,F fn,bool cut=false){
  const Img* tex=id<0?nullptr:maps+id;
  vector<Screen> a(nx+1),b(nx+1);
  for(int j=0;j<=ny;++j){
   for(int i=0;i<=nx;++i){
    b[i]=pr(fn(i/float(nx),j/float(ny)));
    if(i&&j){tri(tex,a[i-1],a[i],b[i],cut);tri(tex,a[i-1],b[i],b[i-1],cut);}
   }
   a.swap(b);
  }
 }
 void line(V a,V b,float width,V color,float taper=1){
  // Keep hairline wires from breaking up at subpixel widths.
  float minW=1.12f*max(0.f,dot((a+b)*.5f-cam,look))/focus;
  if(width<minW){color=color*(.31f+.69f*width/minW);width=minW;}
  V d=cross(b-a,(b+a)*.5f-cam).unit()*width*.5f;
  Screen p=pr({a-d,0,0,color}),q=pr({a+d,0,0,color}),r=pr({b+d*taper,0,0,color}),u=pr({b-d*taper,0,0,color});
  tri(nullptr,p,q,r);tri(nullptr,r,u,p);
 }
 void bead(V pos,V radius,V col,int n=10){
  mesh(-1,n,n/2,[&](float a,float b){
   V N=(Z.rx((b-.5f)*pi)).ry(a*2*pi);V spec=white*(powf(max(0.f,dot(N,V(-.37,.49,-.79))),18)*95);
   return P{pos+N*radius,0,0,col*(.31f+.69f*max(0.f,dot(N,V(-.48,.67,-.57))))+spec};
  });
 }
 void glow(V p,float radius,V col,bool occ=true,float aspect=1){
  if(dot(p-cam,look)<.04)return;
  auto a=pr({p});float R=max(.8f,radius*focus*a.d),ry=R*aspect;
  int i=max(0,int(a.x-R)),l=min(W-1,int(a.x+R)),j=max(0,int(a.y-ry)),h=min(H-1,int(a.y+ry));
  for(int y=j;y<=h;++y){
   float k=1-sq((a.y-y)/ry);
   for(int x=i;x<=l;x++){
    int ix=y*W+x;if(occ&&depth[ix]>a.d*1.014f)continue;
    float f=k-sq((a.x-x)/R);if(f>0) film[ix]+=col*(f*f*f);
   }
  }
 }
 void dust(int seed,V bound,V off,int n,V color){
  for(int i=1;i<=n;i++){
   int a=seed+i*8;float q=rnd(a+2);
   V p=off+V((rnd(a)-.5f)*bound.x+.19f*sinf(1.1f*t+109*q),bound.y*(fmodf(4+rnd(a+1)-t*.011f*(.3f+q),1.f)-.5f),q*bound.z+.17f*cosf(.8*t+99*q));
   float d=dot(p-cam,look);if(d<.16f)continue; float r=.0009f+.005f*sq(rnd(a+3));float sz=r+max(0.f,1.2f-d)*.006f;
   float v=(.08f+sq(rnd(a+4)))*(.56f+.41f*sinf(87*q+1.4*t))*sq(r/sz)*sm(.16,.56,d);
   glow(p,sz+.65f*d/focus,color*v,true,1.1f);
  }
 }
};
