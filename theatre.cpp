#include "puppet.hpp"
// Perspective construction. The digital negative is calibrated in source pixels.
// Every sample hits a wall, a ceiling, the floor, or a relief specified in a callback.
struct Set{
 int id; float f,cx,cy,L,R,T,B,D; V origin;
 V point(float x,float y,float dz=0)const{
  float z=D/max({1.f,(cx-x)/(cx-L),(x-cx)/(R-cx),(cy-y)/(cy-T),(y-cy)/(B-cy)});
  return origin+V((x-cx)/f,(cy-y)/f,1)*(z+dz);
 }
 template<class F>void build(Scene &r,F edit)const{
  r.mesh(id,344,207,[&](float a,float b){
   float x=a*2280-304,y=b*1490-245;
   P out=edit(P{point(x,y),x,y});
   float margin=max({-x,-y,x-1671.f,y-940.f,0.f});
   out.u=(x<0?-x:x>1671?3342-x:x); out.v=(y<0?-y:y>940?1880-y:y);
   out.tint=out.tint*(1-.67f*sm(0,135,margin));
   return out;
  });
 }
 void bulb(Scene &r,float x,float y,float rad,float f,V col=V(255,132,31))const{
  auto p=point(x,y,-.027f);
  r.glow(p,rad*4,col*(.089f*f),id==1,.84f);
  r.glow(p,rad,col*(.46f*f),id==1);
  r.glow(p,rad*2.9f,col*(.21f*f),id==1,.053f);
 }
};
void patrons(Scene &r,V p,int seed,V tint){
 float t=r.t,u=rnd(seed),v=rnd(seed+2);
 float turn=sm(26.16+.54*u,26.62+.58*u,t),shake=gauss((t-26.68f-.54*u)*7);
 float lift=sm(26.54+.43*v,27.44+.22*v,t);
 float h=.358+.075*u;
 float dx=.021*sinf(t*4+87*u)+.018f*shake*sinf(42*t);
 float nod=.018f*sinf(8*t+9*v)*(1-turn);
 V pos=p+V(dx,.28f+v*.1f+nod+lift*(.19+.17*u),.194f-.09f*lift);
 float yaw=(pi-.18f)*(1-turn)*(v>.5?1:-1)+turn*atan2f(pos.x-r.cam.x,pos.z-r.cam.z)+.14f*(u-.55f);
 float roll=.09f*sinf(90*v+t*2)+turn*(.82f*v-.42f)+.67f*shake;
 r.mesh(4,14,7,[&](float a,float b){
  float q=(a-.5f)*pi;V pt=V(sinf(q)*(.287f-.06*b),-.19f-b*.61f,.021f-.132f*cosf(q));
  return P{pos+pt,500+136*sinf(q),41+b*342,tint*(.39f+.2f*cosf(q))};
 });
 collar(r,pos-Y*(h*.455f),h*.70f,-.19f,19*u,tint*.78f,96);
 head(r,pos,h,yaw,.11+.23*shake,roll,0,tint*(.69f+.35f*v),sm(26.83f,27.57f,t)*.53f,false);
 // Some patrons applaud overhead. Hands separate faster than they return.
 if(v>.59f && t<27.3){
  float phase=t*(2.41f+.8f*u)+137*v, clap=powf(abs(sinf(pi*phase)),.76f);
  float lower=sm(25.92+.31*v,26.61+.35f*u,t);
  V tone=V(172,131,91)*(.32f+.16f*v);
  for(float sign:{-1.f,1.f}){
   V root=pos+V(sign*.218f,-.278f,.015f);
   V elbow=pos+V(sign*(.288f+.038f*clap),.05f-lower*.57f,.183f);
   V wrist=pos+V(sign*(.036f+.111f*clap),.306f+.076f*u-.72f*lower,.295f+.07f*v);
   V mid=wrist+V(-sign*.015,.089,.013);
   for(int seg=0;seg<2;seg++){
    V a=seg?elbow:root,b=seg?wrist:elbow,ac=cross(b-a,-Z).unit(),in=cross(b-a,ac).unit();
    r.mesh(4,10,7,[&](float x,float y){
     float q=(seg+y)*.5f,angle=(x-.5f)*3.32f;
     float w=seg?(.035f+.018f*sq(y)):(.05f-.012f*y);
     V pt=mix(a,b,1.12f*y-.06f)+(ac*sinf(angle)+in*cosf(angle))*w;
     return P{pt,507+curve({131,144,157,171,188,210,227,248,267,284,300,314,325},q)+sinf(angle)*22,30+607*q,V(.65,.65,.8)*(.77f+.3f*cosf(angle))};
    });
   }
   r.bead(wrist,V(.022,.031,.024),tone);
   r.bead(mid-Y*.04f,V(.026,.048,.021),tone*.83f);
   r.line(mid-Y*.05f,mid+V(.043f*sign,.008f,0),.019f,tone,.5);
   for(int j=0;j<4;j++){
    V anchor=mid+V((j-1.5f)*.013f,-.012,.013*j);
    V tip=anchor+V(sign*(.043f*clap-.013f)+.012f*(j-1.5f),.099f-.006f*sq(j-1.3f),.005f);
    r.line(anchor,tip,.011f,tone*(.75f+.29f*rnd(seed+j)),.4f);
   }
  }
 }
 // The strings of each spectator move with the skull, but remain anchored above the house.
 if(v>.32f)for(float k:{-1.f,1.f}){
  V q=pos+V(k*.083,.13f,.0);
  r.line(q,q+V(k*.16f,5,.05),.0036f,V(37,31,26)*tint);
 }
}
void seats(Scene &r,V origin,bool full){
 for(int j=0;j<13;j++)for(int i=0;i<10;i++)for(float sg:{-1.f,1.f}){
  int seed=560+j*239+i*8+(sg>0?27:0);
  V p=origin+V(sg*(1.045f+.605f*i+.044f*cosf(.4f*j)),-.414f-.016f*j,.97f+j*.889f-.014f*i*i);
  if(p.z<r.cam.z+.06f||abs(p.x-r.cam.x)>(p.z-r.cam.z)*1.7f+1.25f)continue;
  float til=.16f*(rnd(seed+4)-.5f);
  V c=V(.95,1,1.06)*(.45f+.28f*rnd(seed+3));
  if(full)patrons(r,p,seed,V(.84,1.0,1.13)*(.8f+.24f*rnd(seed+6)));
  r.mesh(6,16,10,[&](float u,float v){
   float x=2*u-1;
   V w=V(x*.307f,-v*.69f,.085f*x*x+.127f*v).rz(til);
   return P{p+w,1252*u,1252*v,c*(.99-.32*v)};
  },true);
  for(float k:{-1.f,1.f}){
   V q=p+V(.265*k,-.39,.104);
   r.line(q,q+V(0,-.66,.02),.06,V(23,20,15));
   r.line(q,q+V(0,-.009,.56),.062,V(43,29,21));
   r.line(q+Y*.021,q+V(0,.019,.56),.013,V(78,54,38));
   r.bead(q,V(.039,.047,.037),V(67,46,22));
  }
 }
}
void house(Scene &r,V origin,bool full){
 float t=r.t;
 Set h{1,932,833,587,378,1310,-125,682,14,origin};
 h.build(r,[&](P p){
  float x=p.u,y=p.v;
  float carved=gauss((fabs(x-836)-405)/57);
  p.p+= (p.p-origin)*(-.078f*carved*sm(666,580,y));
  // Lower the baked distant seat tops toward the new seating rake.
  if(y>619&&y<930){
   float ratio=abs(x-836)/(y-583);
   p.p.y-=sm(1.12f,1.76f,ratio)*sm(619,736,y)*.3f;
  }
  p.tint=full?V(.45,.46,.52):white;
  return p;
 });
 seats(r,origin,full);
 for(int i:{454,508,565,625,693,757,832,906,970,1034,1090,1147,1191,1237})
 h.bulb(r,i,609,.59,(full?.35f:1.f)*(.72f+.28f*sinf(11*t+i*.12f)));
 V light=full?V(144,156,172):V(235,223,193);
 r.dust(484,{11,7,12},origin+V(0,1,0),2350,light);
 if(!full)r.glow(origin+V(-4.9,4.3,8.5),4.4,V(29,31,36),false);
}
void lobby(Scene &r){
 float t=r.t,foot=(t-.4f)*2*pi/.775f,walk=1-sm(3.96,4.55,t)+sm(5.06,5.94,t);
 float z=.22f+.742f*min(t,4.32f)+1.86*sm(4.66f,6.84f,t);
 float x=-.185f*gauss((t-1.31)/1.23)+.06f*sinf(.5*foot)*walk;
 float pan=-.127*gauss((t-1.16)/.68)+.115*gauss((t-2.71)/.72)+.009*sinf(foot*.5);
 float tilt=.018+.209*gauss((t-2.14)/.92)+.087f*gauss((t-4.25)/.8)-.014f+.148f*sm(5.6,6.6,t);
 r.camera({x,walk*(-.027f*cosf(foot))+.028f*sinf(3*t),z},pan,tilt+.006*sinf(foot),-.018+.026*sin(.5*foot),1065-65*sm(3,6,t));
 Set h{0,968,836,467,371,1292,-55,696,5.36};
 if(t>4.2f)house(r,{0,0,5.46},false);
 auto tone=[&](float a,float b){return V(.91f,.97f,1.045f)*(1-.21f*gauss((t-3.21f)/.075f)-.04f*gauss((t-3.42f)/.055f));};
 float open=sm(4.45f,6.24f,t);
 // Hard-edged rectangular door opening, built from four continuous wall patches.
 for(auto box:{array<int,4>{0,0,606,940},{1067,0,1671,940},{606,0,1067,211},{606,694,1067,940}}){
  r.mesh(0,98,93,[&](float u,float v){
   float x=mix(box[0]==0?-185.f:float(box[0]),box[2]==1671?1835.f:float(box[2]),u),y=mix(box[1]==0?-180.f:float(box[1]),box[3]==940?1090.f:float(box[3]),v);
   V p=h.point(x,y);
   if(x<458) p=p*(1-.275f*sm(459,361,x)*sm(793,734,y)*sm(122,268,y));
   return P{p,x<0?-x:x>1671?3342-x:x,y<0?-y:y>940?1880-y:y,tone(x,y)*(1-.62f*sm(0,160,max(-x,-y)))};
  });
 }
 for(float side:{-1.f,1.f}){
  float edge=side<0?606:1067;float angle=side*(1.49f*sm(4.41f+side*.055f,6.29f+side*.107f,t)+.015f*gauss((t-4.37f)/.061f));
  V hinge=h.point(edge,211);
  auto door=[&](float u,float v){
   float x=mix(edge,836.5f,u),y=mix(211.f,694.f,v);V p=h.point(x,y);
   p.z-=.035f*gauss((abs(x-836)-32)/9)*sm(411,441,y)*sm(592,554,y);
   float stain=0;
   // A hand briefly occludes the milk glass from the other side.
   if(side>0&&t>2.62&&t<4.22){
    float xx=x-950,yy=y-377,rad=sqrtf(xx*xx+yy*yy);
    float slide=64.f*(1-sm(2.67,3.13,t))+82*sm(3.62,4.21,t);
    float tx=xx-.08f*yy,ty=yy-slide;
    float near=sm(2.64,3.16,t)*(1-sm(3.67,4.22,t));
    float f=sm(1.36,.65,sqrtf(sq(tx/17)+sq((ty-17)/21)));
    for(int j=0;j<5;j++){
     float end=-31+4*sq(float(j-2));
     float k=sat((ty-end)/(12-end));
     float off=(j-2)*(12.7-6.4*k)+1.5*sinf(t*5+j);
     f=max(f,sm(7.2,1.5,sqrtf(sq(tx-off)+sq(ty-mix(end,12.f,k)))));
    }
    stain=(.13+.66*f)*sm(34,30,rad)*near;
   }
   return P{hinge+(p-hinge).ry(angle),x,y,tone(x,y)*((1-.42f*open)*(1-stain))};
  };
  r.mesh(0,185,243,door);
  V a=door(1,0).p,b=door(1,1).p;
  if(open>.01f){r.line(a,b,.049f*open,V(43,23,14));r.line(a-Z*.016,b-Z*.016,.007f*open,V(149,93,41));}
  for(float y:{241.f,332.f,420.f,514.f})h.bulb(r,836+side*252,y,.17,.85f+.12f*sinf(t*18));
  h.bulb(r,836+side*381,327,.56,.78,V(110,249,167));
 }
 r.dust(74,{5,3.8,5.6},{0,.6f,0},1518,{253,224,167});
}
void aisle(Scene &r){
 float t=r.t,q=t-6.5f,step=(q-.15f)*2*pi/.75,shock=gauss((t-9.96f)/.25f);
 float z=.38f+.826f*q-.44f*sm(9.56,10.69,t);
 float pan=-.145f*gauss((t-8.35f)/.87f)+.28f*gauss((t-10.28f)/.66f)+.117*shock;
 float tilt=.147+.072*gauss((t-8.32f)/.9f)-.29*gauss((t-10.6f)/.87f)+.23*sm(11.43,12.55,t);
 r.camera({.054f*sinf(step*.5f)+pan*.45f,-.033f*cosf(step)-.08f*shock,z},pan+.012f*sinf(step*.5),tilt-.011f*cosf(step),.019f*cosf(step*.5)-.043f*shock,1100+113*sm(10.7,12.5,t));
 house(r,{},false);
}
void stage(Scene &r){
 float t=r.t,d=t-17.54f,n=max(0.f,d),drift=sinf(t*3.0f);
 float snap=sm(19.69,19.85,t),bow=sm(20.56,21.84,t);
 float z=.44f+.52f*(t-16.5)+.83f*sm(18.66,20.54,t);
 float shock=gauss((t-17.64f)/.16f),jump=gauss((t-19.84)/.12);
 V pos={.31f*sinf(1.09f*(t-16.5)),1.69f+.04f*drift-.04f*shock,z};
 float m=sm(18.37,20.93,t);
 float tilt=atan2f(1.86f+1.06f*m-.21f*bow-pos.y,7.5f-z-.82f*bow);
 r.camera(pos,-pos.x/(7.6f-z)+.007f*drift,tilt+.017*shock+.01*jump,.035f*sinf(1.6*t)+.015f*jump,1400+590*m);
 Set h{5,1370,836,478,250,1422,32,761,8.5f,{0,1.76f,0}};
 h.build(r,[&](P p){
  p.tint=V(.97,1,1.03)*(1-.16f*gauss((t-17.67f)/.13f));
  p.p.z-=.26f*gauss((abs(p.u-836)-502)/130)*sm(835,735,p.v);return p;
 });
 float fall=5.6f*(1-sq(sm(16.79,17.56,t)))-.32f*expf(-2.86f*n)*sinf(14*n);
 V base=V(.18f*sinf(4*n)*expf(-.55*n),fall+.147f+.029f*drift,7.68f);
 float shade=sm(16.99,17.61,t);
 r.glow({0,.01f,7.68f},1.09,V(-125,-117,-111)*shade,false,.133);
 actor(r,base,fall,bow,snap,0,V(1.01f,1.06f,1.17f)*(.81f+.12f*sm(17.47,17.79,t)+.055f*drift),snap*1.15f,false);
 for(int i=0;i<20;i++)h.bulb(r,29+i*86,890,.21,.78f+.22f*sinf(t*14+i));
 r.dust(551,{3.1,4.5,3},{0,2,5.5},2100,{240,254,255});
 r.glow({0,4.16,7.58},1.46f,V(53,66,76),false,1.7f);
}
void crowd(Scene &r){
 float t=r.t,q=t-23.29f,turn=sm(26.38,27.79,t),w=sm(28.29,28.96,t);
 float pan=-.23f+.42f*sm(23.24,25.41,t)-.59f*sm(25.58,27.98,t)+.87f*w;
 V pos(-.095f-.29f*sm(25.33,27.96,t),.182f+.3f*sm(23.3,25,t)-.46f*turn,1.48f+.633f*q-1.64f*turn);
 r.camera(pos,pan+.005f*sinf(7*t),-.083f-.162f*sm(23.6,25.6,t)+.386f*turn-.236f*w,-.037f+.018f*sinf(3*t)-.042f*turn-.19f*w,1080+228*turn);
 house(r,{},true);
}
void passage(Scene &r){
 float t=r.t,q=t-28.75f,step=q*2*pi/.32f,crash=sm(32.46,33.16,t);
 float pan=.06f*sinf(step*.5)+.21f*gauss((q-.15f)/.29)-.18f*gauss((q-1.15f)/.32f)+.37f*crash;
 float z=.51f+2.51f*q;
 r.camera({.108f*sinf(step*.5)+.21f*sinf(3*q),.069f*cosf(step)+.039f*sinf(3*q)-.48f*crash,z},pan,.024f*cosf(step)-.03f-.34f*crash,.052f*sinf(.5*step)-.08f*cosf(4*q)-.5f*crash,1137-128*sm(0,.83,q));
 Set h{2,918,822,449,752,892,372,545,12.67f};
 h.build(r,[&](P p){
  float x=p.u,y=p.v;
  p.p=p.p*(1-.085f*sm(953,1240,x)*gauss((y-445)/325)-.066f*sm(733,390,x)*gauss((y-430)/260));
  float shade=.95f-.4f*gauss((q-1.2f)/.051)-.51f*gauss((q-2.64f)/.18);
  p.tint=V(1,.92,.97)*shade;
  return p;
 });
 for(auto p:{V(432,92),V(678,347),V(736,413),V(754,429)})h.bulb(r,p.x,p.y,.33,1,V(228,28,5));
 for(auto p:{V(837,60),V(830,210),V(827,296),V(824,344)})h.bulb(r,p.x,p.y,.39,.65f);
 // Timber jambs and brass hardware give the passage depth at running speed.
 for(float z : {2.95f,5.5f,8.36f,10.57f}){
  if(z<r.cam.z+.13f)continue;
  for(float side:{-1.f,1.f}){
   V a(.829f*side,-1.25f,z), b(.829f*side,1.78f,z);
   V color=side<0?V(116,39,17):V(47,65,68);
   r.line(a,b,.046f,V(23,14,13));r.line(a-X*.026f-Z*.01f,b-X*.026f-Z*.01f,.008f,color);
   for(float y:{-.35f,.31f,.62f}){
    V q(.829f*side,y,z-.067f);r.bead(q,{.036,.034,.028},color);
   }
  }
 }
 // Loose lengths of fly wire just clear of the walls
 for(int i=0;i<17;i++){
  float z=1.8f+rnd(i*31)*9.71f;
  V last;
  for(int k=0;k<=14;k++){
   float a=k/14.f;
   V v=V((i%2?1:-1)*(.841f+.055f*sinf(2*t+2*i+a*3)),1.74f-a*(1.17f+.21f*rnd(83*i)),z+.088*a);
   if(k){r.line(last,v,.012f,{39,25,13});r.line(last-X*.006,v-X*.006,.002f,{109,79,52});}
   last=v;
  }
 }
 r.dust(89,{1.7,2.26,12},{0,0,0},1335,{225,199,177});
}
void finale(Scene &r){
 float t=r.t,q=t-33.15;
 float jump=sm(36.66f,37.19f,t),bite=sm(37.52f,37.91f,t),rage=sm(37.65,38.65,t),clap=gauss((t-36.19f)/.091f);
 float scale=.06f+.54f*jump+.34f*rage;
 V pos(.032f*sinf(t*3)+.018f*rage*sinf(t*47),2.93f+.049f*cosf(q*2.1f)+jump*.15f+.015*rage*cosf(t*57),.027f*sinf(q*4));
 float z=2.96f-1.74f*jump-.305f*rage+.045f*jump*cosf(t*16)-.16f*sm(38.41,38.71,t);
 r.camera(pos,-.055f*gauss((q-1.18)/.84f)+.013f*sin(q*4)+.022f*scale*sinf(t*36),-.09f+.139f*sm(33.52,35.15,t)-.041f*jump-.096f*bite-.097f*rage+.023f*scale*cosf(33*t),.158f-.226f*sm(33.68,36.26,t)+.063f*sin(4*t)+.063f*rage*sin(21*t),1120+65*sinf(q));
 Set h{5,900,836,475,210,1471,-10,789,5.1f,{0,2.18,0}};
 h.build(r,[&](P p){p.tint=V(.24,.07,.055)*(.45+.36*sinf(q*4.72));return p;});
 float reveal=sm(33.9,35.55,t);
 V hue=mix(V(.62,.83,1.05),V(1.24,.56,.42),bite);
 float power=.014f+.16f*reveal+.13f*clap+.86f*sm(36.68,37.12,t)+.2f*gauss((t-37.8)/.12);
 float attack=.74f+.26f*sinf(t*9);
 actor(r,V(.103*cosf(q*2.6)+rage*.041f*sin(t*31),-.035f+jump*(.047f+.036f*cosf(t*13)),z),0,0,1,bite*(.91f+.09f*sinf(t*31)),hue*(power*(1-.15f*rage*attack)),(.88f+.12f*sinf(t*14))*sm(34.3,35.12,t)*(1-.93f*gauss((t-36.09)/.12)),true);
 r.dust(54,{3,3,3},{0,2.45,0},642,V(160,164,151)*power);
}
extern "C" void frame(float t,int w,int h,uint8_t* out){
 Scene r(w,h,t);
 if(t<6.5)lobby(r);else if(t<12.5)aisle(r);else if(t>=16.5&&t<22.5)stage(r);
 else if(t>=23.23&&t<28.75)crowd(r);else if(t>=28.75&&t<33.15)passage(r);else if(t>=33.15f&&t<38.65f)finale(r);
 float fade=(t<23?1:sm(23.23,23.51,t))*(1-sm(32.774,33.13,t)+sm(33.21,33.76,t));
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  int k=j*w+i;
  float x=2.f*i/w-1,y=2.f*j/h-1;
  float v=1-.26f*sq(x)-.16f*sq(y)-.15f*sq(x*y);
  float val=v*fade;
  if(t>=23&&t<28.75){
   float a=x+.15f*sinf(t*2.1f),b=y-.095f+.13f*cosf(t*2.4f);
   float q=sq(a*1.3f)+sq(b*.74f);
   val*=.64f+.53f*sm(1.25f,.0f,q);
  }
  if(t>33.14)val*=1-.40f*sq(x);
  if(t>=23&&t<28.75)val*=1.23f;
  V c=r.film[k]*val;
  *out++=min(255.f,max(0.f,c.x+.5f));*out++=min(255.f,max(0.f,c.y+.5f));*out++=min(255.f,max(0.f,c.z+.5f));
 }
}
