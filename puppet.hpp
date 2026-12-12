#pragma once
#include "engine.hpp"
// The face is built in porcelain-shop coordinates, centre 626,550, then pitched about the neck.
template<size_t N>float curve(const float(&val)[N],float q){
 float n=sat(q)*(N-1);int i=min((int)n,(int)N-2);return mix(val[i],val[i+1],n-i);
}
void head(Scene &r,V o,float h,float yaw,float pitch,float roll,float scream,V light,float eyes,bool extra){
 float t=r.t;
 auto world=[&](V p){return o+p.rx(pitch).ry(yaw).rz(roll)*(h/1110.f);};
 const float profile[]={12,158,212,252,280,301,316,325,330,330,331,327,322,321,317,303,279,257,236,212,186,164,132,97,63,8};
 auto shell=[&](float x,float y){
  float l=(y-454)/534.f;
  return -270.f*sqrtf(max(0.f,1.f-sq(x/349)-.64f*l*l))
   -84*gauss(x/67)*gauss((y-605)/75)-51*gauss(x/54)*gauss((y-485)/165)
   +66*gauss((abs(x)-169)/86)*gauss((y-422)/70)
   -27*gauss((abs(x)-237)/82)*gauss((y-547)/72)-44*gauss(x/120)*gauss((y-985)/115);
 };
 // Articulated jaw, inner enamel and the recess behind the face
 int n=extra?96:16;
 r.mesh(3,n,n,[&](float u,float v){
  float a=2*pi*u,b=pi*(v-.5f);V p=V(319*sinf(a)*cosf(b),469*sinf(b)+94,304*cosf(a)*cosf(b)+98);
  V normal=V(p.x,p.y-94,p.z-98).unit().ry(yaw).rz(roll);
  float l=.17f+.82f*max(0.f,dot(normal,V(-.47,.66,-.6)))+.24f*max(0.f,normal.z);
  return P{world(p),622+196*sinf(2*a),50+238*v,light*l*(1-.54f*sm(1.1f,2.5f,abs(yaw)))};
 });
 r.mesh(3,n,n,[&](float u,float v){
  float y=6+1106*v,hw=curve(profile,v),x=(u*2-1)*hw;
  float mouth=835-271*powf(min(1.f,abs(x)/300),2.3f);
  float slide=sm(mouth-28,mouth+22,y);
  float jaw=scream*sm(525,751,y)*slide;
  float z=shell(x,y);float hollow=gauss((y-mouth)/46)*sm(300,240,abs(x));
  float rim=powf(abs(u*2-1),5);
  V p(x,550-y,z+120*hollow);
  p.y-=jaw*335;p.z+=jaw*109;
  p.z+=scream*30*gauss((y-760)/98);
  float key=.96f-.16f*(x/315.f)*sinf(yaw*2)+.5f*min(0.f,pitch)+.13f*rim;
  if(extra)key*=.79+.33*gauss((x+114-163*sinf(t*4))/234)+.24*gauss((y-325+200*sinf(t*4))/210);
  V c=light*(key*(1-.97f*scream*hollow))*(1-.55*sm(1.1f,1.7f,abs(yaw)));
  return P{world(p),621+x,y,c};
 });
 for(float side:{-1.f,1.f}){
  if(eyes<.001f||fabs(yaw)>1.25)continue;
  float x=side*163+9*sinf(6*t),y=415,z=shell(x,y)-38;
  V eye=world({x,550-y,z});
  if(extra){
   float g=eyes;
   r.mesh(-1,40,10,[&](float u,float v){
    float a=u*pi*2,xx=cosf(a)*v,yy=sinf(a)*v;
    float iris=(.35+.5*sq(sinf(a*59+v*9))+.3*sq(sinf(a*89+v*4)))*sm(.99,.77,v)*sm(.32,.39,v);
    V col=(V(205,160,94)*iris+white*(4+5*sq(v))+white*(205*gauss((xx+.4)/.125)*gauss((yy-.5)/.15)))*g;
    return P{world({x+xx*44,550-y+yy*44,z-25+v*v*19}),0,0,col};
   });
  }
  r.glow(eye-Z*h*.027f,h*(extra?.013f:.038f),V(255,208,131)*eyes,true,.96);
  r.glow(eye-Z*h*.027f,h*.092,V(45,22,7)*eyes,true);
 }
 // When the hinge opens, wet strands catch the light against the interior.
 if(extra&&scream>0){
  // A final echo of the call bell. The iris behind the teeth tracks the camera.
  float lid=sm(.38f,.89f,scream);
  if(lid>0)r.mesh(-1,88,30,[&](float u,float v){
   float a=u*2*pi,b=pi*(v-.5f);
   V norm=V(sinf(a)*cosf(b),sinf(b),-cosf(a)*cosf(b));
   V p=V(0,-415,-125)+norm*V(124,122*lid,90);
   float dir=.41f*sinf(12*t);
   float dx=norm.ry(dir).x,dy=norm.y;
   float spec=gauss((norm.x+.291)/.076)*gauss((norm.y-.42)/.084);
   float R=sqrtf(dx*dx+dy*dy),theta=atan2f(dy,dx);
   float veins=gauss(8*sinf(13*theta+sin(theta*7)+4*sinf(3*R+theta*8)+.21f*cosf(52*R+7*theta)));
   float brush=powf(.5f+.5f*sinf(97*theta+11*R+2*sinf(75*theta+5*R)),2);
   V iris=V(133,81,28)*(.64f+.28f*cosf(71*theta+2*R)+.55f*brush)*(.44f+.9f*sm(.6,.30,R));
   V sclera=V(188,139,120)-V(57,86,71)*(veins*sm(.56,.89,R));
   V color=mix(iris*sm(.219,.245,R),sclera,sm(.55,.605,R));
   color=color*(1-.7f*gauss((R-.56f)*30));
   color+=V(251,245,210)*(gauss((norm.x+.162f)/.035f)*gauss((norm.y-.381f)/.065f));
   color=(color*V(1.12,.85,.73)*(.24f+.89f*max(0.f,-norm.z)+.15f*norm.y)+V(245,235,211)*spec)*lid;
   return P{world(p),0,0,color};
  });
  for(int j=0;j<12;j++){
   float x=(rnd(j+72)-.5f)*415;
   float a=776-137*sq(x/225),b=920-120*sq(x/225);V old;
   for(int i=0;i<=14;i++){
    float k=i/14.f;
    V p=world({x+8*sinf(pi*k)*sinf(11*t+j)-16*k,550-mix(a,b+296*scream,k),-276+104*sq(x/230)+70*k});
    if(i)r.line(old,p,(.00055f+.00106f*rnd(j+73))*h,V(99,75,64)*scream*(.18f+sq(cosf(k*5+j))));
    old=p;
   }
  }
 }
}
// Pleated paper, cut from an old score. Its radial folds are geometry.
void collar(Scene &r,V p,float rad,float tilt,float phase,V tint,int n){
 for(int i=0;i<(n>90?3:1);i++)r.mesh(3,n,6,[&](float u,float v){
  float a=u*2*pi,co=cosf(a),si=sinf(a),cr=sin(32*a+phase+.8f*v+.27*i),size=rad*(.29+.71*v)*(1-.042*i);
  V w=V(si*size,rad*(-.103*i+.09-.13*v+.083*cr*v+.026*sinf(5*a+v)),-co*size*.75).rx(tilt);
  return P{p+w,98+249*v,964+si*75+cr*8,tint*((.71f+cr*.27f)*(.7f+.47f*v)*(.98f-.12f*i))};
 });
}
void actor(Scene &r,V base,float bounce,float bow,float snap,float scream,V tint,float eyes,bool close){
 float t=r.t,d=t-17.56f,hang=expf(-1.8f*max(d,0.f))*sm(-.4f,.0f,d);
 float lean=.05f*sinf(t*3)+.08f*hang*cosf(d*11),bend=-.8f*bow+.11f*hang*sinf(d*14);
 auto body=[&](V p){return base+V(0,1.94,0)+(p-V(0,1.94,0)).rx(bend).rz(lean);};
 const float widths[]={122,118,105,97,82,72,89,105,124,128,139,147,158,166,177,188,196,210,227,248,266,288,320,352,402};
 r.mesh(4,72,89,[&](float u,float v){
  float a=(u-.5f)*pi*1.23f,x=sinf(a),z=-cosf(a),w=curve(widths,v),e=sm(.27,.98,v),loose=e*e;
  float fold=sinf(19*a+6*v+.6*sinf(t*4+a*3))+sinf(a*9+v*5-t*3);
  V p=V(x*w/559+loose*(.07*sinf(t*3+3*v)+.019*fold),2.75f-2.69f*v+loose*(.12f+.09f*sin(a*14+v*6+t*3)),z*(w/755+.026f*fold));
  V res=mix(body(p),base+p,sm(.30,.75,v));
  return P{res,508+x*w,29+v*1479,tint*(.98f+.12f*fold-.39f*powf(abs(x),4))};
 },true);
 V throat=body({0,2.79,0});r.bead(throat,V(.112,.2,.111),V(63,47,39),18);
 float bob=.07*cosf(t*4)+.19*hang*sinf(d*14);
 float roll=lean+.43f*(1-snap)-.29f*snap+.13f*bow+.1f*sinf(3*t)+hang*.2f;
 if(close)roll+=.26f*sm(37.08,37.83,t);
 float pitch=close?(.02f+.046f*sin(9*t)-scream*.04f):(-.24f+.30f*snap+bend+bob);
 V skull=throat+V(0,.299f,-.122f-.144f*scream).rx(pitch*.9).rz(roll*.62f);
 collar(r,throat-Y*(.015f+scream*.152f),.43,bend-.24,t*.23,tint*.86f,258);
 head(r,skull,.64,.18f*sinf(t*4)+.32f*(1-snap),pitch,roll,scream,tint,eyes,true);
 for(float side:{-1.f,1.f}){
  V shoulder=body({side*.221f,2.65,0});
  float lift=sm(18.1,19.85,t)*(1-sm(20.62,21.96,t));
  float wind=close?1.f:lift*(.91f+.09f*side);
  float swing=.16f*sinf(t*4+side)+.46f*hang*cosf(10*d+side);
  V elbow=shoulder+V(side*sinf(.36+wind*.8+swing),-cosf(.36+wind*.8+swing),-.27f).unit()*.565;
  V wrist=elbow+V(side*(.28f+.35f*wind+swing),-1+1.89f*wind+.1f*side,-.34f-.64f*wind).unit()*.612;
  for(int i=0;i<2;i++){
   V a=i?elbow:shoulder,b=i?wrist:elbow,f=(b-a).unit(),right=cross(f,-Z).unit(),front=cross(right,f).unit();
   r.mesh(4,26,22,[&](float u,float v){
    float q=(v+i)*.5,al=(u-.5)*3.76,si=sinf(al),co=cosf(al),rad=curve({24,26,29,26,24,22,23,24,25,29,32,38,44},q);
    V p=mix(a,b,v*1.08f-.04f)+(right*si+front*co)*(rad/369);
    return P{p,507+side*curve({131,144,157,171,188,210,227,248,267,284,300,314,325},q)+rad*si,30+607*q,tint*(.85f+.24f*co-.27f*si)};
   });
  }
  float angle=-.3f+.34f*sinf(t*6+side)+swing+.12*wind;
  V down=V(-side*sinf(angle),-cosf(angle),-wind*.56f).unit(),ac=cross(down,-Z).unit()*side;
  r.bead(wrist,white*.036,V(166,122,79)*tint);r.bead(wrist-Z*.029f,white*.012f,V(95,68,47)*tint);
  V pal=wrist+down*.096;
  r.line(wrist,pal,.054f,V(92,68,42)*tint,1.58);
  for(int m=-2;m<3;m++){
   V a=wrist+down*.014f+ac*(m*.008f),b=pal+ac*(.016f*m);
   r.line(a-Z*.015f,b-Z*.015f,.012f,V(142,104,62)*tint,1.18);
   r.line(a-Z*.02f,b-Z*.02f,.003f,V(186,141,82)*tint);
  }
  for(int i=0;i<5;i++){
   float spread=(i-2.f)/2;V joint=pal+ac*(.041*spread)-down*(i==0?.064:0);
   for(int k=0;k<3;k++){
    float a=.38f*spread+(i==0?-.48f:0.f)-side*.14f*sinf(t*3+k);
    V end=joint+(down*cosf(a)+ac*sinf(a)-Z*(.3f*k+.2f*sinf(t*5+i)))*((i==0?.066f:.088f)-.01f*abs(spread)-.015f*k);
    r.line(joint,end,.017f-.003f*k,V(176,132,79)*tint,k==2?.16f:.82f);
    r.bead(joint,white*(.012f-.002f*k),V(147,109,68)*tint,8);
    joint=end;
   }
  }
  for(V p:{shoulder,wrist,elbow,skull+V(side*.15f,.18,.04)}){
   V ceiling=p+V((.17f+.07f*sinf(t*5))*side,7,.09);
   r.line(p,ceiling,.0043,V(129,111,85)*tint);
   r.line(p+X*.009,ceiling+X*.004,.0021,V(59,51,43)*tint);
  }
 }
}
