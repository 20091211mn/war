// Last Shift (PS4) — منطق اللعبة + توليد المثلثات. لا يعتمد على أي منصة (يُختبر على الكمبيوتر بلا GPU).
// الرسم: كل مثلث = 5 أعداد (x,y,z,u,v) حيث u,v يشير إلى نسيج اللوحة 1024x1024 (r7,g7,b6) الذي يبنيه gpuInit() في main_ps4.cpp
#pragma once
#include <vector>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>
#include <algorithm>
#include "../gen/ls_level.h"
#include "../gen/ls_text.h"
#include "../gen/ls_tex.h"
#include "../gen/ls_snd.h"
namespace ls {
static const float PI=3.14159265f;
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static inline float sqf(float v){return v*v;}
struct Tile{ float c[4][3]; float cx,cy,cz,nx,ny,nz; float r,g,b; float emis; int kind; int fl; float bl[3]; float ff[3]; };
struct Light{ float x,y,z; float R; float I; float r,g,b; int flick; };
static const float UPY=3.4f;
struct PInput{ float mx=0,my=0,lx=0,ly=0; bool sprint=false,use=false,flash=false,pause=false,fps=false,up=false,down=false,ok=false,back=false; bool connected=true; };
struct Player{ float x=0,z=0,yaw=0,pitch=0,stam=1,bob=0,eye=1.6f; bool down=false,flash=true,active=false; int fuses=0; int msg=-1; float msgT=0; float battery=1.f; float moved=0; };
enum State{ MENU=0, PLAY=1, WIN=2, LOSE=3, FPSTEST=4 };

// ---------- ألوان / نسيج اللوحة ----------
static inline void palUV(float r,float g,float b,float&u,float&v){
  int r7=(int)(clampf(r,0,1)*127.f+0.5f),g7=(int)(clampf(g,0,1)*127.f+0.5f),b6=(int)(clampf(b,0,1)*63.f+0.5f); int i=(r7<<13)|(g7<<6)|b6; u=((i&1023)+0.5f)/1024.f; v=((i>>10)+0.5f)/1024.f; }
static inline void palRGB(float u,float v,float&r,float&g,float&b){ int x=(int)(u*1024.f),y=(int)(v*1024.f); int i=y*1024+x; r=((i>>13)&127)/127.f; g=((i>>6)&127)/127.f; b=(i&63)/63.f; }
static inline void pushV(std::vector<float>&o,float x,float y,float z,float u,float v){ o.push_back(x);o.push_back(y);o.push_back(z);o.push_back(u);o.push_back(v); }
static inline void pushTri(std::vector<float>&o,const float*a,const float*b,const float*c,float u,float v){ pushV(o,a[0],a[1],a[2],u,v); pushV(o,b[0],b[1],b[2],u,v); pushV(o,c[0],c[1],c[2],u,v); }
static inline void mul4(const float*a,const float*b,float*o){ float r[16]; for(int c=0;c<4;c++)for(int rI=0;rI<4;rI++){ float v=0; for(int k=0;k<4;k++)v+=a[k*4+rI]*b[c*4+k]; r[c*4+rI]=v; } memcpy(o,r,sizeof(r)); }

// ---------- خط 5x7 (مثلثات) ----------
static const uint8_t FONT[][7]={
 {0,0,0,0,0,0,0}, // space
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},
 {17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
 {0,4,0,0,0,4,0}, // :
 {1,1,2,4,8,16,16}, // /
 {0,0,0,0,0,12,12}, // .
 {0,0,0,31,0,0,0}, // -
 {4,4,4,4,4,0,4}, // !
 {0,4,4,31,4,4,0}, // +
 {16,8,4,2,4,8,16}, // >
 {0,0,0,0,0,4,8}, // ,
 {2,4,8,8,8,4,2}, // (
 {8,4,2,2,2,4,8}, // )
 {24,25,2,4,8,19,3} // %
};
static inline int glyphIndex(char c){ if(c>='a'&&c<='z')c=c-'a'+'A'; if(c>='A'&&c<='Z')return 1+(c-'A'); if(c>='0'&&c<='9')return 27+(c-'0'); switch(c){case ':':return 37;case '/':return 38;case '.':return 39;case '-':return 40;case '!':return 41;case '+':return 42;case '>':return 43;case ',':return 44;case '(':return 45;case ')':return 46;case '%':return 47;} return 0; }
static inline void hudRect(std::vector<float>&o,float x,float y,float w,float h,float r,float g,float b){ float u,v; palUV(r,g,b,u,v); float A[3]={x,y,0},B[3]={x+w,y,0},C[3]={x+w,y+h,0},D[3]={x,y+h,0}; pushTri(o,A,B,C,u,v); pushTri(o,A,C,D,u,v); }
static inline float textW(const char*s,float sc){ return (float)strlen(s)*6.f*sc; }
static inline void hudText(std::vector<float>&o,float x,float y,float sc,const char*s,float r,float g,float b,bool shadow=true){
  for(int pass=shadow?0:1;pass<2;pass++){ float ox=pass==0?sc:0,oy=pass==0?sc:0,cr=pass==0?0.f:r,cg=pass==0?0.f:g,cb=pass==0?0.f:b; float px=x;
    for(const char*p=s;*p;++p,px+=6.f*sc){ const uint8_t*gl=FONT[glyphIndex(*p)]; for(int row=0;row<7;row++)for(int col=0;col<5;col++) if(gl[row]&(16>>col)) hudRect(o,px+col*sc+ox,y+row*sc+oy,sc,sc,cr,cg,cb); } } }

// ---------- مجسمات مائلة/مدوّرة (OBB) ----------
struct Obb{ float c[3],h[3],R[9]; float lo[3],hi[3]; bool flat; };
static inline void obbFinish(Obb&b){ for(int i=0;i<3;i++){ float e=fabsf(b.R[0+i])*b.h[0]+fabsf(b.R[3+i])*b.h[1]+fabsf(b.R[6+i])*b.h[2]; b.lo[i]=b.c[i]-e; b.hi[i]=b.c[i]+e; } b.flat=fabsf(b.R[4]-1.f)<0.001f; }
static inline void obbLocal(const Obb&b,float x,float y,float z,float*o){ float d0=x-b.c[0],d1=y-b.c[1],d2=z-b.c[2]; for(int k=0;k<3;k++)o[k]=b.R[k*3]*d0+b.R[k*3+1]*d1+b.R[k*3+2]*d2; }
static bool obbSeg(const Obb&b,float ax,float ay,float az,float ex,float ey,float ez){
  if(std::max(ax,ex)<b.lo[0]||std::min(ax,ex)>b.hi[0]||std::max(ay,ey)<b.lo[1]||std::min(ay,ey)>b.hi[1]||std::max(az,ez)<b.lo[2]||std::min(az,ez)>b.hi[2])return false;
  float a[3],e[3]; obbLocal(b,ax,ay,az,a); obbLocal(b,ex,ey,ez,e); float t0=0,t1=1; for(int i=0;i<3;i++){ float d=e[i]-a[i]; if(fabsf(d)<1e-7f){ if(a[i]<-b.h[i]||a[i]>b.h[i])return false; } else { float u=(-b.h[i]-a[i])/d,v=(b.h[i]-a[i])/d; if(u>v)std::swap(u,v); t0=std::max(t0,u); t1=std::min(t1,v); if(t0>t1)return false; } } return true; }
// مدى الارتفاع للمجسم على الخط الرأسي المار بـ(x,z)
static bool obbVert(const Obb&b,float x,float z,float&y0,float&y1){ if(x<b.lo[0]||x>b.hi[0]||z<b.lo[2]||z>b.hi[2])return false; float t0=-1e9f,t1=1e9f; for(int k=0;k<3;k++){ float ol=b.R[k*3]*(x-b.c[0])+b.R[k*3+1]*(-b.c[1])+b.R[k*3+2]*(z-b.c[2]); float dl=b.R[k*3+1]; if(fabsf(dl)<1e-6f){ if(fabsf(ol)>b.h[k])return false; } else { float u=(-b.h[k]-ol)/dl,v=(b.h[k]-ol)/dl; if(u>v)std::swap(u,v); t0=std::max(t0,u); t1=std::min(t1,v); if(t0>t1)return false; } } y0=t0;y1=t1; return true; }
// دائرة (x,z) نصف قطرها r ضد مجسم مسطّح (دوران حول Y فقط)
static bool obbPush(const Obb&b,float&x,float&z,float r){ if(x<b.lo[0]-r||x>b.hi[0]+r||z<b.lo[2]-r||z>b.hi[2]+r)return false; float dx=x-b.c[0],dz=z-b.c[2]; float lx=b.R[0]*dx+b.R[2]*dz,lz=b.R[6]*dx+b.R[8]*dz; float cx=clampf(lx,-b.h[0],b.h[0]),cz=clampf(lz,-b.h[2],b.h[2]); float ex=lx-cx,ez=lz-cz; float d2=ex*ex+ez*ez; if(d2>=r*r)return false;
  if(d2>1e-8f){ float d=sqrtf(d2); lx=cx+ex/d*r; lz=cz+ez/d*r; } else { float l=lx+b.h[0],rr=b.h[0]-lx,u=lz+b.h[2],dd=b.h[2]-lz; float m=std::min(std::min(l,rr),std::min(u,dd)); if(m==l)lx=-b.h[0]-r; else if(m==rr)lx=b.h[0]+r; else if(m==u)lz=-b.h[2]-r; else lz=b.h[2]+r; }
  x=b.c[0]+b.R[0]*lx+b.R[6]*lz; z=b.c[2]+b.R[2]*lx+b.R[8]*lz; return true; }

static void addObbTiles(std::vector<Tile>&out,const Obb&b,float r,float g,float bl,float emis,float step,int faceMask,int kind){
  for(int f=0;f<6;f++){ if(!(faceMask&(1<<f)))continue; int a=f>>1; float sg=(f&1)?1.f:-1.f; int u=(a+1)%3,v=(a+2)%3; int nu=std::max(1,(int)ceilf(2*b.h[u]/step-0.001f)),nv=std::max(1,(int)ceilf(2*b.h[v]/step-0.001f));
    for(int i=0;i<nu;i++)for(int j=0;j<nv;j++){ float u0=-b.h[u]+2*b.h[u]*i/nu,u1=-b.h[u]+2*b.h[u]*(i+1)/nu,v0=-b.h[v]+2*b.h[v]*j/nv,v1=-b.h[v]+2*b.h[v]*(j+1)/nv; float uu[4]={u0,u1,u1,u0},vv[4]={v0,v0,v1,v1};
      Tile t; memset(&t,0,sizeof t); for(int k=0;k<4;k++){ float l[3]; l[a]=sg*b.h[a]; l[u]=uu[k]; l[v]=vv[k]; for(int m=0;m<3;m++)t.c[k][m]=b.c[m]+b.R[0*3+m]*l[0]+b.R[1*3+m]*l[1]+b.R[2*3+m]*l[2]; }
      for(int m=0;m<3;m++){ float s=0; for(int k=0;k<4;k++)s+=t.c[k][m]; (&t.cx)[m]=s*0.25f; (&t.nx)[m]=sg*b.R[a*3+m]; }
      float k=((i+j)&1)?0.94f:1.f; t.r=r*k;t.g=g*k;t.b=bl*k; t.emis=emis; t.kind=kind; t.fl=(t.cy>3.3f)?1:0; t.bl[0]=0.045f;t.bl[1]=0.055f;t.bl[2]=0.08f; out.push_back(t); } } }
static Obb makeObb(float cx,float cy,float cz,float hx,float hy,float hz,float yawDeg=0){ Obb b; b.c[0]=cx;b.c[1]=cy;b.c[2]=cz;b.h[0]=hx;b.h[1]=hy;b.h[2]=hz; float a=yawDeg*PI/180.f,c=cosf(a),s=sinf(a); float R[9]={c,0,-s, 0,1,0, s,0,c}; memcpy(b.R,R,sizeof R); obbFinish(b); return b; }

struct Door{ float hx,hz,y,yaw,w; bool open=false,locked=false,exitD=false; float swing=0; Obb ob; };
struct Spot{ float x,y,z; };
struct Cell{ int n; float g,f; };

// ---------- العالم ----------
struct World{
  std::vector<Obb> boxes; std::vector<Door> doors; std::vector<Tile> tiles,dyn; std::vector<Light> lamps;
  static const int NX=104,NZ=164; static constexpr float NC=0.25f,NX0=-13.f,NZ0=-32.f; std::vector<uint8_t> walk; int stairLo=0,stairHi=0;
  Spot fuseOpt[3][3]; Spot fusePos[3]; bool fuseTaken[3]; int fusesIn=0; bool power=false; float panelX=-1.35f,panelZ=-28.6f;
  Player pl[2]; float feet[2]={0,0}; int nPlayers=1; State st=MENU; int menuSel=0; float t=0; float stT=0; bool showFps=false; float fps=0; bool sortBack=false; bool monsterOn=true;
  float mx=0,mz=-25,mfeet=0,myaw=0; int mState=0; std::vector<float> pathX,pathZ; size_t pathI=0; float repath=0,lastSeenT=99,lsx=0,lsz=0; int lsL=0; int patrolGoal=-1; float waitT=0; bool seesAny=false; float chaseDist=99; float loseT=0; float mgx=1e9f,mgz=1e9f;
  uint32_t rs=777; bool runNoise[2]={false,false};
  // ---------- الصوت: أحداث تُرسَل للمازج + حلقات مستمرة ----------
  struct SfxEv{ int snd; float vol,pitch,pan; }; std::vector<SfxEv> sfxq; float lpAmb=0,lpChase=0,lpBreath=0,lpBreathPan=0; float stepAcc[2]={0,0},mstepAcc=0,heartT=0,chaseK=0; int prevMState=0; bool prevPower=false;
  static float dbLin(float db){ return powf(10.f,db/20.f); }
  float rr(float a,float b){ return a+(b-a)*rnd(); }
  void sfx(int snd,float db,float pitch=1.f){ sfxq.push_back({snd,dbLin(db),pitch,0.f}); }
  bool spatial(float x,float z,float dist,float&gain,float&pan){ gain=0; pan=0; for(int i=0;i<nPlayers;i++){ float dx=x-pl[i].x,dz=z-pl[i].z; float d=sqrtf(dx*dx+dz*dz); if(d>=dist)continue; float g=std::min(1.f,4.f/std::max(d,4.f))*(1.f-sqf(d/dist)); if(g>gain){ gain=g; pan=d>0.01f?clampf((dx*(-cosf(pl[i].yaw))+dz*sinf(pl[i].yaw))/d,-1,1):0.f; } } return gain>0.002f; }
  void sfxAt(int snd,float x,float z,float db,float pitch,float dist){ float g,pan; if(spatial(x,z,dist,g,pan))sfxq.push_back({snd,dbLin(db)*g,pitch,pan}); }
  float testT=0; std::vector<float> dts; std::string report; bool reportReady=false; int testViews=2; int nTilesLast=0,nTrisLast=0; std::vector<float> patX,patZ; std::vector<int> patL;
  float rnd(){ rs=rs*1664525u+1013904223u; return ((rs>>8)&0xFFFF)/65536.f; }
  static int lvl(float feetY){ return feetY>1.7f?1:0; }

  // ---------- البناء ----------
  void init(){
    boxes.clear(); tiles.clear(); lamps.clear(); doors.clear();
    for(int i=0;i<LS_NBOXES;i++){ const LBox&s=LS_BOXES[i]; Obb b; for(int k=0;k<3;k++){b.c[k]=s.c[k];b.h[k]=s.s[k]*0.5f;} memcpy(b.R,s.r,sizeof b.R); obbFinish(b); boxes.push_back(b);
      float sx=s.s[0],sy=s.s[1],sz=s.s[2]; bool tilted=fabsf(s.r[4]-1.f)>0.001f; uint32_t h=(uint32_t)(i*2654435761u); float v=0.9f+0.1f*((h>>8&15)/15.f);
      if(tilted){ addObbTiles(tiles,b,0.42f,0.42f,0.44f,0,0.8f,(1<<3)|(1<<2),12); }
      else if(sy<=0.25f&&sx>1.2f&&sz>1.2f){ bool ground=s.c[1]<0.f; if(ground)addObbTiles(tiles,b,0.5f,0.55f,0.52f,0,1.f,1<<3,1); else { addObbTiles(tiles,b,0.5f,0.55f,0.52f,0,1.f,1<<3,1); addObbTiles(tiles,b,0.72f,0.74f,0.72f,0,1.f,1<<2,2); } }
      else if(sy>=2.2f){ float r=s.c[1]>3.4f?0.74f:0.6f,g=s.c[1]>3.4f?0.72f:0.7f,bb=s.c[1]>3.4f?0.62f:0.64f; addObbTiles(tiles,b,r*v,g*v,bb*v,0,1.f,(1<<0)|(1<<1)|(1<<4)|(1<<5),0); }
      else { { float cov=0,vol=sx*sy*sz; for(int k=0;k<LS_NVIS;k++){ const LVis&q=LS_VIS[k]; if(fabsf(q.c[0]-s.c[0])<sx*0.5f+0.1f&&fabsf(q.c[1]-s.c[1])<sy*0.5f+0.1f&&fabsf(q.c[2]-s.c[2])<sz*0.5f+0.1f)cov+=q.s[0]*q.s[1]*q.s[2]; } if(cov>0.3f*vol)continue; } static const float PC[6][3]={{0.78f,0.8f,0.82f},{0.5f,0.52f,0.55f},{0.45f,0.32f,0.2f},{0.3f,0.42f,0.6f},{0.22f,0.22f,0.25f},{0.6f,0.58f,0.5f}}; const float*pc=PC[(h>>16)%6]; addObbTiles(tiles,b,pc[0],pc[1],pc[2],0,0.6f,63&~(1<<2),3); } }
    for(int i=0;i<LS_NVIS;i++){ const LVis&q=LS_VIS[i]; Obb b; for(int k=0;k<3;k++){b.c[k]=q.c[k];b.h[k]=q.s[k]*0.5f;} memcpy(b.R,q.r,sizeof b.R); obbFinish(b); float r=((q.rgb>>16)&255)/255.f,g=((q.rgb>>8)&255)/255.f,bl=(q.rgb&255)/255.f; float st=q.tex>=0?0.5f:0.4f; addObbTiles(tiles,b,r,g,bl,q.emis>0.f?0.8f:0.f,st,63,q.tex>=0?30+q.tex:13); }
    { Obb roof=makeObb(0,6.65f,-11.5f,13.f,0.05f,21.f); addObbTiles(tiles,roof,0.72f,0.74f,0.72f,0,1.5f,1<<2,2); }
    for(int i=0;i<LS_NDOORS;i++){ Door d; const LDoor&s=LS_DOORS[i]; d.hx=s.x;d.y=s.y;d.hz=s.z;d.yaw=s.yaw;d.w=s.w; float a=s.yaw*PI/180.f; d.ob=makeObb(s.x+cosf(a)*s.w*0.5f,s.y+1.05f,s.z-sinf(a)*s.w*0.5f,s.w*0.5f,1.05f,0.04f,s.yaw); d.exitD=(s.z<-29.f&&s.y<1.f); d.locked=d.exitD; doors.push_back(d); }
    for(int i=0;i<LS_NLIGHTS;i++){ const LLight&l=LS_LIGHTS[i]; if(l.energy>=3.f)continue; Light L; L.x=l.p[0];L.y=l.p[1];L.z=l.p[2];L.R=std::max(2.f,l.range); L.I=std::min(1.5f,l.energy*1.5f+0.1f); L.r=((l.rgb>>16)&255)/255.f;L.g=((l.rgb>>8)&255)/255.f;L.b=(l.rgb&255)/255.f; L.flick=(i%7==3); lamps.push_back(L); }
    // خبز الإضاءة الثابتة (مع حجب الجدران)
    for(Tile&q:tiles){ for(const Light&l:lamps){ float dx=l.x-q.cx,dy=l.y-q.cy,dz=l.z-q.cz; float d2=dx*dx+dy*dy+dz*dz; if(d2>=l.R*l.R)continue; float d=sqrtf(d2); float ndl=(q.nx*dx+q.ny*dy+q.nz*dz)/(d+1e-4f); if(ndl<=0.f)continue; if(!clear3(l.x,l.y,l.z,q.cx+q.nx*0.07f,q.cy+q.ny*0.07f,q.cz+q.nz*0.07f,false))continue; float a=1.f-d/l.R; a*=a; float k=l.I*a*(0.3f+0.7f*ndl); float*dst=l.flick?q.ff:q.bl; dst[0]+=k*l.r;dst[1]+=k*l.g;dst[2]+=k*l.b; } }
    // نقاط الفيوزات + الدوريات
    static const float FS[3][3][3]={{{-5.8f,0.845f,-10.8f},{-5.75f,0.845f,-11.75f},{-5.58f,1.39f,-14.45f}},{{-7.45f,0.93f,-26.85f},{-3.0f,0.925f,-26.1f},{-2.15f,1.39f,-22.4f}},{{6.4f,0.93f,-23.05f},{5.3f,0.97f,-23.0f},{3.88f,1.39f,-27.5f}}};
    for(int z=0;z<3;z++)for(int k=0;k<3;k++)fuseOpt[z][k]={FS[z][k][0],FS[z][k][1],FS[z][k][2]};
    static const float PT[18][3]={{0,0,-3},{0,0,-10},{0,0,-16.5f},{-9.5f,0,-16.5f},{9.5f,0,-16.5f},{0,0,-25},{-3.6f,0,-1.5f},{-4.2f,0,-9.2f},{2.8f,0,-1.5f},{3.2f,0,-10.5f},{3.f,0,-20.5f},{-3.2f,0,-21},{0,UPY,-2},{0,UPY,-14},{-5,UPY,-16.5f},{0,UPY,-24},{0,0,5.5f},{-1.5f,0,3.5f}};
    patX.clear();patZ.clear();patL.clear(); for(int i=0;i<18;i++){ patX.push_back(PT[i][0]); patZ.push_back(PT[i][2]); patL.push_back(PT[i][1]>1.f?1:0); }
    buildNav(); }
  // ---------- هندسة/تصادم ----------
  bool clear3(float ax,float ay,float az,float bx,float by,float bz,bool withDoors=true)const{ for(const Obb&b:boxes) if(obbSeg(b,ax,ay,az,bx,by,bz))return false; if(withDoors)for(const Door&d:doors) if(!d.open&&obbSeg(d.ob,ax,ay,az,bx,by,bz))return false; return true; }
  float groundAt(float x,float z,float feetY,float stepMax=0.45f)const{ float best=-100.f; for(const Obb&b:boxes){ float y0,y1; if(!obbVert(b,x,z,y0,y1))continue; if(y1<=feetY+stepMax+0.001f&&y1>best)best=y1; } return best; }
  bool blockedAt(float x,float z,float feetY,float r)const{ for(const Obb&b:boxes){ if(!b.flat)continue; if(b.c[1]-b.h[1]>=feetY+1.7f||b.c[1]+b.h[1]<=feetY+0.45f)continue; float xx=x,zz=z; if(obbPush(b,xx,zz,r))return true; } return false; }
  void collide(float&x,float&z,float feetY,float r,bool doorsToo=true)const{ for(int it=0;it<3;it++){ for(const Obb&b:boxes){ if(!b.flat)continue; if(b.c[1]-b.h[1]>=feetY+1.7f||b.c[1]+b.h[1]<=feetY+0.45f)continue; obbPush(b,x,z,r); } if(doorsToo)for(const Door&d:doors) if(!d.open&&fabsf(d.y+1.f-(feetY+1.f))<1.5f)obbPush(d.ob,x,z,r); } }
  // ---------- الملاحة ----------
  int cellId(int L,int ix,int iz)const{ return L*NX*NZ+iz*NX+ix; }
  void buildNav(){ walk.assign(2*NX*NZ,0); for(int L=0;L<2;L++){ float fy=L?UPY:0.f; for(int iz=0;iz<NZ;iz++)for(int ix=0;ix<NX;ix++){ float x=NX0+(ix+0.5f)*NC,z=NZ0+(iz+0.5f)*NC; if(blockedAt(x,z,fy,0.32f))continue; float g=groundAt(x,z,fy); if(fabsf(g-fy)>0.08f)continue; walk[cellId(L,ix,iz)]=1; } }
    stairLo=nearestCell(7.25f,-6.4f,0); stairHi=nearestCell(7.25f,1.25f,1); }
  int nearestCell(float x,float z,int L)const{ int cx=(int)floorf((x-NX0)/NC),cz=(int)floorf((z-NZ0)/NC); int best=-1; float bd=1e9f; for(int r=0;r<40&&best<0;r++){ for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){ if(std::max(abs(dx),abs(dz))!=r)continue; int ix=cx+dx,iz=cz+dz; if(ix<0||iz<0||ix>=NX||iz>=NZ)continue; int id=cellId(L,ix,iz); if(!walk[id])continue; float px=NX0+(ix+0.5f)*NC,pz=NZ0+(iz+0.5f)*NC; float d=sqf(px-x)+sqf(pz-z); if(d<bd){bd=d;best=id;} } } return best; }
  void cellPos(int id,float&x,float&z)const{ int L=id/(NX*NZ); int r=id-L*NX*NZ; x=NX0+((r%NX)+0.5f)*NC; z=NZ0+((r/NX)+0.5f)*NC; }
  bool astar(float sx,float sz,int sL,float gx,float gz,int gL,std::vector<float>&px,std::vector<float>&pz)const{ px.clear();pz.clear(); int s=nearestCell(sx,sz,sL),g=nearestCell(gx,gz,gL); if(s<0||g<0)return false; int N=2*NX*NZ; static std::vector<float> gs; static std::vector<int> par; static std::vector<uint8_t> closed; gs.assign(N,1e9f); par.assign(N,-1); closed.assign(N,0);
    auto hf=[&](int a){ float ax,az,bx,bz; cellPos(a,ax,az); cellPos(g,bx,bz); float dx=fabsf(ax-bx),dz=fabsf(az-bz); return (dx+dz)+(1.414f-2.f)*std::min(dx,dz)+((a/(NX*NZ))!=(g/(NX*NZ))?4.f:0.f); };
    std::vector<std::pair<float,int>> open; auto cmp=[](const std::pair<float,int>&a,const std::pair<float,int>&b){return a.first>b.first;}; gs[s]=0; open.push_back({hf(s),s});
    while(!open.empty()){ std::pop_heap(open.begin(),open.end(),cmp); int u=open.back().second; open.pop_back(); if(closed[u])continue; closed[u]=1; if(u==g)break; int L=u/(NX*NZ),r=u-L*NX*NZ,ix=r%NX,iz=r/NX;
      auto relax=[&](int v,float c){ if(closed[v]||!walk[v])return; if(gs[u]+c<gs[v]){ gs[v]=gs[u]+c; par[v]=u; open.push_back({gs[v]+hf(v),v}); std::push_heap(open.begin(),open.end(),cmp); } };
      for(int dz=-1;dz<=1;dz++)for(int dx=-1;dx<=1;dx++){ if(!dx&&!dz)continue; int jx=ix+dx,jz=iz+dz; if(jx<0||jz<0||jx>=NX||jz>=NZ)continue; if(dx&&dz&&(!walk[cellId(L,ix+dx,iz)]||!walk[cellId(L,ix,iz+dz)]))continue; relax(cellId(L,jx,jz),(dx&&dz)?1.414f:1.f); }
      if(u==stairLo)relax(stairHi,8.f); if(u==stairHi)relax(stairLo,8.f); }
    if(!closed[g])return false; std::vector<int> p; for(int u=g;u!=-1;u=par[u])p.push_back(u); std::reverse(p.begin(),p.end()); for(int id:p){ float x,z; cellPos(id,x,z); px.push_back(x); pz.push_back(z); } return true; }
  bool stairOverride(float x,float z,float feetY,int gL,float&tx,float&tz)const{ if(x>6.45f&&x<7.95f&&z>-6.05f&&z<1.0f&&feetY>0.06f&&feetY<3.36f){ cellPos(gL?stairHi:stairLo,tx,tz); return true; }
    if(lvl(feetY)!=gL&&x>6.45f&&x<7.95f&&z>-6.95f&&z<1.95f){ cellPos(gL?stairHi:stairLo,tx,tz); return true; } return false; }
  // الخطوة التالية نحو هدف (للروبوت/الوحش): تتخطى النقاط المرئية مباشرةً
  bool nextWaypoint(float x,float z,float feetY,float gx,float gz,int gL,float&tx,float&tz){ static std::vector<float> px,pz; if(stairOverride(x,z,feetY,gL,tx,tz))return true; int L=lvl(feetY); if(L==gL&&sqf(gx-x)+sqf(gz-z)<1.5f){ tx=gx;tz=gz; return false; } if(!astar(x,z,L,gx,gz,gL,px,pz)||px.size()<2){ tx=gx;tz=gz; return false; }
    size_t k=0; while(k+1<px.size()&&sqf(px[k]-x)+sqf(pz[k]-z)<0.06f)k++; tx=px[k]; tz=pz[k]; return true; }
  int doorNear(float x,float z,float feetY,float r)const{ int best=-1; float bd=r*r; for(size_t i=0;i<doors.size();i++){ const Door&d=doors[i]; if(fabsf(d.y-feetY)>1.5f)continue; float dd=sqf(d.ob.c[0]-x)+sqf(d.ob.c[2]-z); if(dd<bd){bd=dd;best=(int)i;} } return best; }
  // ---------- بدء اللعب ----------
  void resetDoors(){ for(Door&d:doors){ d.open=false; d.swing=0; d.locked=d.exitD; } }
  void startGame(int n){ nPlayers=n; st=PLAY; stT=0; power=false; fusesIn=0; loseT=0; mState=0; pathX.clear(); pathZ.clear(); lastSeenT=99; waitT=0; patrolGoal=-1; monsterOn=true; reportReady=false; resetDoors();
    for(int i=0;i<2;i++){ pl[i]=Player(); pl[i].active=(i<n); pl[i].x=0.f+i*0.9f; pl[i].z=6.6f; pl[i].yaw=PI; feet[i]=0.02f; pl[i].eye=1.6f; }
    mx=0; mz=-25; mfeet=0; myaw=0;
    for(int z=0;z<3;z++){ int k=(int)(rnd()*3)%3; fusePos[z]=fuseOpt[z][k]; fuseTaken[z]=false; }
    pl[0].msg=T_FIND3; pl[0].msgT=5; if(n>1){ pl[1].msg=T_FIND3; pl[1].msgT=5; } }
  void startTest(int views){ st=FPSTEST; testT=0; dts.clear(); reportReady=false; testViews=views; monsterOn=false; nPlayers=views; for(int i=0;i<2;i++){ pl[i]=Player(); pl[i].active=(i<views); } fusesIn=0; resetDoors(); for(int z=0;z<3;z++){ fusePos[z]=fuseOpt[z][0]; fuseTaken[z]=false; } }
  void toMenu(){ st=MENU; stT=0; monsterOn=false; }
  int numViews()const{ if(st==FPSTEST)return testViews; if(st==PLAY||st==WIN||st==LOSE)return nPlayers; return 1; }
  // ---------- تحديث ----------
  void say(Player&p,int m,float s=3.f){ p.msg=m; p.msgT=s; }
  int foundCount()const{ int n=0; for(int k=0;k<3;k++)if(fuseTaken[k])n++; return n; }
  void camPose(int vi,float&x,float&y,float&z,float&yaw,float&pitch)const{
    if(st==PLAY||st==WIN||st==LOSE){ const Player&p=pl[vi]; x=p.x; z=p.z; y=feet[vi]+p.eye+sinf(p.bob)*0.035f*std::min(1.f,p.moved); yaw=p.yaw; pitch=p.pitch; return; }
    float tt=(st==FPSTEST?testT:t); float ph=tt*0.5f+vi*3.1f; float seg=fmodf(ph,12.f); float sw=sinf(tt*1.3f);
    if(vi==0){ if(seg<6){ z=6-seg*5.5f; yaw=PI+0.35f*sw; } else { z=-27+(seg-6)*5.5f; yaw=0.35f*sw; } x=0.2f*sinf(tt); y=1.6f; }
    else { if(seg<6){ z=-2-seg*3.6f; yaw=PI+0.35f*sw; } else { z=-23.6f+(seg-6)*3.6f; yaw=0.35f*sw; } x=0.2f*sinf(tt); y=UPY+1.6f; }
    pitch=0.05f*sinf(tt*0.7f); }
  void update(float dt,const PInput*in){
    t+=dt; stT+=dt; if(dt>0.1f)dt=0.1f; for(Door&d:doors){ float tg=d.open?1.f:0.f; d.swing+=clampf(tg-d.swing,-dt*3.f,dt*3.f); }
    if(st==MENU){ if(in[0].down){ menuSel=(menuSel+1)%4; sfx(SN_CLICK,-8.f); } if(in[0].up){ menuSel=(menuSel+3)%4; sfx(SN_CLICK,-8.f); } if(in[0].ok)sfx(SN_CLICK,-4.f,0.6f); if(in[0].fps)showFps=!showFps; if(in[0].ok){ if(menuSel==0)startGame(1); else if(menuSel==1)startGame(2); else if(menuSel==2)startTest(2); else startTest(1); } return; }
    if(st==FPSTEST){ testT+=dt; dts.push_back(dt); if(in[0].back||in[0].pause){ toMenu(); return; } if(testT>=20.f)finishTest(); return; }
    if(in[0].fps)showFps=!showFps;
    if(st==WIN||st==LOSE){ if(stT>1.5f&&(in[0].ok||in[0].back||in[0].pause))toMenu(); if(monsterOn)updateMonster(dt); return; }
    if(in[0].pause){ toMenu(); return; }
    for(int i=0;i<nPlayers;i++)updatePlayer(i,dt,in[i]);
    if(monsterOn)updateMonster(dt); audioTick(dt);
    bool allDown=true; for(int i=0;i<nPlayers;i++)if(!pl[i].down)allDown=false; if(allDown){ loseT+=dt; if(loseT>1.6f){ st=LOSE; stT=0; } }
    if(power) for(int i=0;i<nPlayers;i++) if(!pl[i].down&&pl[i].z<-30.7f){ st=WIN; stT=0; sfx(SN_STING,0.f,1.15f); }
  }
  void finishTest(){ float tot=0,mxd=0; for(float d:dts){tot+=d; mxd=std::max(mxd,d);} std::vector<float> s=dts; std::sort(s.begin(),s.end()); float p99=s.empty()?0:s[(size_t)((s.size()-1)*0.99f)]; float avg=tot>0?dts.size()/tot:0; char b[512]; snprintf(b,sizeof b,"AVG %.1f FPS  MIN %.1f  1%% LOW %.1f  MAX FRAME %.1f MS  VIEWS %d  FRAMES %d",avg,mxd>0?1.f/mxd:0,p99>0?1.f/p99:0,mxd*1000.f,testViews,(int)dts.size()); report=b; reportReady=true; st=MENU; menuSel=0; stT=0; }
  void followGround(float&fy,float x,float z,float dt){ float g=groundAt(x,z,fy); if(g<-50.f)return; if(g>fy)fy=std::min(g,fy+6.f*dt); else fy=std::max(g,fy-9.f*dt); }
  void updatePlayer(int i,float dt,const PInput&in){ Player&p=pl[i]; if(p.msgT>0)p.msgT-=dt; if(p.down)return;
    if(in.flash){ p.flash=!p.flash; sfx(SN_CLICK,-6.f); } if(p.flash)p.battery=std::max(0.f,p.battery-dt/600.f);
    p.yaw-=in.lx*2.9f*dt; p.pitch=clampf(p.pitch+in.ly*2.2f*dt,-1.1f,1.1f);
    float sp=2.6f; bool run=in.sprint&&p.stam>0.04f&&(fabsf(in.mx)+fabsf(in.my)>0.1f); if(run){ sp=4.4f; p.stam-=0.26f*dt; } else p.stam=std::min(1.f,p.stam+0.16f*dt);
    float fx=sinf(p.yaw),fz=cosf(p.yaw),rx=-cosf(p.yaw),rz=sinf(p.yaw); float vx=(fx*in.my+rx*in.mx),vz=(fz*in.my+rz*in.mx); float m=sqrtf(vx*vx+vz*vz); if(m>1){vx/=m;vz/=m;}
    p.x+=vx*sp*dt; p.z+=vz*sp*dt; collide(p.x,p.z,feet[i],0.3f); followGround(feet[i],p.x,p.z,dt); p.moved=std::min(1.f,m); p.bob+=m*sp*dt*2.2f; runNoise[i]=run&&m>0.2f; stepAcc[i]+=m*sp*dt; { float stride=run?1.9f:1.45f; if(stepAcc[i]>stride){ stepAcc[i]=0; sfx(SN_STEP0+(int)(rnd()*4)%4,run?-8.f:-16.f,rr(0.92f,1.08f)); } }
    if(in.use){ bool did=false; for(int k=0;k<3;k++)if(!fuseTaken[k]&&sqf(fusePos[k].x-p.x)+sqf(fusePos[k].z-p.z)<2.9f&&fabsf(feet[i]-0.f)<1.f){ fuseTaken[k]=true; p.fuses++; sfx(SN_PICKUP,-4.f); say(p,T_FUSE1+std::max(0,foundCount()-1)); did=true; break; }
      if(!did&&!power&&sqf(panelX-p.x)+sqf(panelZ-p.z)<4.f){ did=true; if(p.fuses>0){ fusesIn+=p.fuses; p.fuses=0; sfx(SN_CLANG,-6.f,1.6f); for(int q=0;q<nPlayers;q++)say(pl[q],T_INSTALL,3); if(fusesIn>=3){ power=true; sfx(SN_POWER,-2.f); for(Door&d:doors)if(d.exitD){d.locked=false;} for(int q=0;q<nPlayers;q++)say(pl[q],nPlayers>1?T_POWER2:T_POWER1,6); } } else say(p,T_PANEL_EMPTY,2); }
      if(!did){ int d=doorNear(p.x+sinf(p.yaw)*0.7f,p.z+cosf(p.yaw)*0.7f,feet[i],1.3f); if(d>=0){ Door&D=doors[d]; if(D.locked)say(p,T_LOCKED,2.5f); else { D.open=!D.open; sfxAt(D.exitD?SN_CLANG:SN_DOOR,D.hx,D.hz,-4.f,rr(0.9f,1.1f),18.f); } } } } }
  void audioTick(float dt){ lpAmb=1.f; float tgt=(st==PLAY&&monsterOn&&mState==2&&chaseDist<20.f)?1.f:0.f; chaseK=tgt>chaseK?std::min(tgt,chaseK+dt*2.5f):std::max(tgt,chaseK-dt*0.35f); lpChase=chaseK;
    if(st==PLAY&&monsterOn){ if(mState==2&&prevMState!=2)sfxAt(SN_GROWL,mx,mz,0.f,1.f,30.f); prevMState=mState; float g,pan; if(spatial(mx,mz,11.f,g,pan)){ lpBreath=g*dbLin(-9.f); lpBreathPan=pan; } else lpBreath=0;
      float danger=clampf(1.f-chaseDist/14.f,0,1); heartT-=dt; if(danger>0.12f&&heartT<=0.f){ heartT=0.46f+(1.15f-0.46f)*(1.f-danger); sfx(SN_HEARTBEAT,-18.f+17.f*danger); } } else lpBreath=0; }
  void updateMonster(float dt){
    int tgt=-1; float bd=1e9f; for(int i=0;i<nPlayers;i++){ if(pl[i].down)continue; float d=sqf(pl[i].x-mx)+sqf(pl[i].z-mz)+4.f*sqf(feet[i]-mfeet); if(d<bd){bd=d;tgt=i;} }
    if(tgt<0)return; float dist=sqrtf(bd); chaseDist=dist; bool sees=dist<16.f&&fabsf(feet[tgt]-mfeet)<1.4f&&clear3(mx,mfeet+1.4f,mz,pl[tgt].x,feet[tgt]+1.4f,pl[tgt].z); seesAny=sees;
    bool hears=runNoise[tgt]&&dist<13.f; if(sees||hears){ lastSeenT=0; lsx=pl[tgt].x; lsz=pl[tgt].z; lsL=lvl(feet[tgt]); } else lastSeenT+=dt;
    float speed; float gx,gz; int gL; bool direct=false; int mL=lvl(mfeet);
    if(sees){ mState=2; speed=3.7f; gx=pl[tgt].x; gz=pl[tgt].z; gL=lvl(feet[tgt]); direct=true; }
    else if(lastSeenT<10.f){ mState=1; speed=3.2f; gx=lsx; gz=lsz; gL=lsL; if(mL==gL&&sqf(gx-mx)+sqf(gz-mz)<1.f)lastSeenT=99; }
    else { mState=0; speed=1.8f; if(waitT>0){ waitT-=dt; return; } if(patrolGoal<0||(lvl(mfeet)==patL[patrolGoal]&&sqf(patX[patrolGoal]-mx)+sqf(patZ[patrolGoal]-mz)<1.4f)){ if(patrolGoal>=0){ waitT=1.5f; patrolGoal=-1; return; } patrolGoal=(int)(rnd()*patX.size())%(int)patX.size(); if(rnd()<0.35f){ int q=(int)(rnd()*nPlayers)%nPlayers; int bestk=0; float bdk=1e9f; for(size_t k=0;k<patX.size();k++){ float dd=sqf(patX[k]-pl[q].x)+sqf(patZ[k]-pl[q].z)+(patL[k]!=lvl(feet[q])?400.f:0.f); if(dd<bdk){bdk=dd;bestk=(int)k;} } patrolGoal=bestk; } } gx=patX[patrolGoal]; gz=patZ[patrolGoal]; gL=patL[patrolGoal]; }
    float tx=gx,tz=gz; bool onSt=stairOverride(mx,mz,mfeet,gL,tx,tz); if(onSt){ pathX.clear(); } else if(!direct){ repath-=dt; bool far=sqf(mgx-gx)+sqf(mgz-gz)>1.f; if(repath<=0||far||pathX.empty()){ if(astar(mx,mz,mL,gx,gz,gL,pathX,pathZ)){ pathI=0; } else { pathX.clear(); pathZ.clear(); } repath=0.8f; mgx=gx; mgz=gz; }
      while(pathI+1<pathX.size()&&sqf(pathX[pathI]-mx)+sqf(pathZ[pathI]-mz)<0.04f)pathI++; if(pathI<pathX.size()){ tx=pathX[pathI]; tz=pathZ[pathI]; } }
    else pathX.clear();
    int dn=doorNear(mx,mz,mfeet,1.5f); if(dn>=0&&!doors[dn].open&&!doors[dn].locked){ doors[dn].open=true; sfxAt(SN_DOOR,doors[dn].hx,doors[dn].hz,-4.f,rr(0.9f,1.1f),18.f); }
    float dx=tx-mx,dz=tz-mz,d=sqrtf(dx*dx+dz*dz); if(d>0.01f){ myaw=atan2f(dx,dz); float s=std::min(speed*dt,d); mx+=dx/d*s; mz+=dz/d*s; mstepAcc+=s; if(mstepAcc>(mState==2?1.5f:1.2f)){ mstepAcc=0; sfxAt(SN_MSTEP0+(int)(rnd()*3)%3,mx,mz,mState==2?2.f:-3.f,rr(0.85f,1.1f),24.f); } collide(mx,mz,mfeet,0.3f,true); followGround(mfeet,mx,mz,dt); }
    for(int i=0;i<nPlayers;i++){ if(pl[i].down)continue; if(fabsf(feet[i]-mfeet)<1.5f&&sqf(pl[i].x-mx)+sqf(pl[i].z-mz)<0.85f*0.85f){ pl[i].down=true; sfx(SN_STING,-7.f); if(nPlayers>1)sfxAt(SN_SCREAM,pl[i].x,pl[i].z,2.f,1.f,40.f); say(pl[i],T_CAUGHT,99); if(nPlayers>1)for(int q=0;q<nPlayers;q++)if(q!=i&&!pl[q].down)say(pl[q],T_MATE_CAUGHT,4); } } }
  // ---------- توليد المشهد ----------
  void prepareFrame(){ dyn.clear();
    auto B=[&](float x0,float y0,float z0,float x1,float y1,float z1,float r,float g,float b,float em,float step,int kind){ Obb o=makeObb((x0+x1)*0.5f,(y0+y1)*0.5f,(z0+z1)*0.5f,(x1-x0)*0.5f,(y1-y0)*0.5f,(z1-z0)*0.5f); size_t n=dyn.size(); addObbTiles(dyn,o,r,g,b,em,step,63,kind); for(size_t i=n;i<dyn.size();i++){ dyn[i].bl[0]=dyn[i].bl[1]=dyn[i].bl[2]=0.1f; } };
    for(const Door&d:doors){ float a=(d.yaw+(d.exitD?0.f:1.f)*d.swing*85.f)*PI/180.f; Obb o=makeObb(d.hx+cosf(a)*d.w*0.5f,d.y+1.05f,d.hz-sinf(a)*d.w*0.5f,d.w*0.5f,1.05f,0.04f,d.yaw+d.swing*85.f); size_t n=dyn.size(); if(d.exitD)addObbTiles(dyn,o,power?0.2f:0.5f,power?0.7f:0.12f,power?0.25f:0.1f,power?0.f:0.f,0.5f,63,11); else addObbTiles(dyn,o,0.46f,0.34f,0.22f,0,0.5f,63,6); for(size_t i=n;i<dyn.size();i++){ dyn[i].bl[0]=0.08f;dyn[i].bl[1]=0.09f;dyn[i].bl[2]=0.1f; dyn[i].fl=d.y>1.f?1:0; } }
    for(int k=0;k<3;k++)if(!fuseTaken[k]){ float p=0.8f+0.2f*sinf(t*4+k); const Spot&s=fusePos[k]; B(s.x-0.06f,s.y-0.06f,s.z-0.06f,s.x+0.06f,s.y+0.06f,s.z+0.06f,1.f*p,0.85f*p,0.15f*p,1.f,0.12f,7); }
    { float pr=power?0.2f:0.9f,pg=power?0.9f:0.2f; B(-1.5f,0.9f,-29.0f,-1.36f,1.8f,-28.2f,0.3f,0.32f,0.3f,0,0.5f,7); for(int i=0;i<3;i++){ bool on=i<fusesIn; B(-1.35f,1.55f,-28.8f+i*0.2f-0.03f,-1.31f,1.6f,-28.8f+i*0.2f+0.03f,on?0.2f:pr,on?0.9f:0.15f,0.1f,1.f,0.1f,7); } (void)pg; }
    if(st==PLAY||st==WIN||st==LOSE){ for(int i=0;i<nPlayers;i++){ const Player&p=pl[i]; float f=feet[i]; float c=i?0.2f:0.9f; B(p.x-0.22f,f+0.15f,p.z-0.22f,p.x+0.22f,f+1.35f,p.z+0.22f,0.15f,0.3f+0.2f*(1-c),c*0.6f+0.2f,0,0.6f,20+i); B(p.x-0.15f,f+1.35f,p.z-0.15f,p.x+0.15f,f+1.65f,p.z+0.15f,0.8f,0.65f,0.55f,0,0.4f,20+i); } }
    if(monsterOn&&(st==PLAY||st==LOSE||st==WIN)){ float x=mx,z=mz,f=mfeet; float c=cosf(myaw),s=sinf(myaw);
      B(x-0.25f,f+0.25f,z-0.25f,x+0.25f,f+1.55f,z+0.25f,0.05f,0.045f,0.05f,0,0.5f,9); B(x-0.2f,f+1.55f,z-0.2f,x+0.2f,f+1.95f,z+0.2f,0.12f,0.1f,0.1f,0,0.4f,9);
      float ax=c*0.38f,az=-s*0.38f; B(x+ax-0.07f,f+0.5f,z+az-0.07f,x+ax+0.07f,f+1.5f,z+az+0.07f,0.07f,0.06f,0.06f,0,0.5f,9); B(x-ax-0.07f,f+0.5f,z-az-0.07f,x-ax+0.07f,f+1.5f,z-az+0.07f,0.07f,0.06f,0.06f,0,0.5f,9);
      float ex=s*0.2f,ez=c*0.2f; float sx=c*0.09f,sz=-s*0.09f; for(int e=-1;e<=1;e+=2){ B(x+ex+sx*e-0.04f,f+1.75f,z+ez+sz*e-0.04f,x+ex+sx*e+0.04f,f+1.82f,z+ez+sz*e+0.04f,1.f,0.05f,0.05f,1.f,0.2f,10); } } }
  float flickerMul(int i)const{ if(!monsterOn||pl[i].down)return 1.f; float d=sqrtf(sqf(pl[i].x-mx)+sqf(pl[i].z-mz)); if(fabsf(feet[i]-mfeet)>1.5f||d>11.f)return 1.f; float k=1.f-d/11.f; float w=sinf(t*53.f)+sinf(t*29.f+1.f)+sinf(t*7.f); return w>2.2f-k*1.6f?0.15f:1.f; }
  struct Pend{ float d; float c[12]; float u,v; }; std::vector<Pend> pending;
  struct Scene{ std::vector<float> mat[12],plain,light; void clear(){ for(auto&m:mat)m.clear(); plain.clear(); light.clear(); } };
  static int matOf(int kind){ switch(kind){case 0:return 0;case 1:return 1;case 2:return 2;case 6:return 3;case 11:return 4;case 3:return 5;case 12:return 1;} if(kind>=30&&kind<42)return kind-30; return -1; }
  void buildView(int vi,float aspect,float fovV,Scene&so,float*vpOut){ std::vector<float>&out=so.plain;
    float ex,ey,ez,yaw,pitch; camPose(vi,ex,ey,ez,yaw,pitch); float cp=cosf(pitch),sp=sinf(pitch); float fx=sinf(yaw)*cp,fy=sp,fz=cosf(yaw)*cp; float rx=-cosf(yaw),rz=sinf(yaw); float ux=-sinf(yaw)*sp,uy=cp,uz=-cosf(yaw)*sp;
    float P[16]={0},V[16]={0}; float f=1.f/tanf(fovV*0.5f),zn=0.08f,zf=60.f; P[0]=f/aspect;P[5]=f;P[10]=(zf+zn)/(zn-zf);P[11]=-1;P[14]=2*zf*zn/(zn-zf);
    V[0]=rx;V[4]=0;V[8]=rz;V[12]=-(rx*ex+rz*ez); V[1]=ux;V[5]=uy;V[9]=uz;V[13]=-(ux*ex+uy*ey+uz*ez); V[2]=-fx;V[6]=-fy;V[10]=-fz;V[14]=fx*ex+fy*ey+fz*ez; V[15]=1; mul4(P,V,vpOut);
    struct FL{ float x,y,z,dx,dy,dz,I; bool on; }; FL fls[2]; int nf=0;
    for(int i=0;i<nPlayers&&st!=MENU&&st!=FPSTEST;i++){ const Player&p=pl[i]; float cpp=cosf(p.pitch); FL a; a.dx=sinf(p.yaw)*cpp; a.dy=sinf(p.pitch); a.dz=cosf(p.yaw)*cpp; a.x=p.x+a.dx*0.25f; a.y=feet[i]+p.eye-0.1f; a.z=p.z+a.dz*0.25f; a.I=2.4f*flickerMul(i)*(0.3f+0.7f*clampf(p.battery*5.f,0.f,1.f)); a.on=p.flash&&!p.down; fls[nf++]=a; }
    if(st==FPSTEST||st==MENU){ FL a; a.dx=fx;a.dy=fy;a.dz=fz;a.x=ex;a.y=ey-0.1f;a.z=ez;a.I=2.4f;a.on=true; fls[nf++]=a; }
    float fk[2]={1,1}; { float w=sinf(t*37.f)+sinf(t*5.3f); fk[0]=(w>1.2f)?0.1f:1.f; }
    struct DL{ float x,y,z,R,I,r,g,b; }; DL dl[6]; int nd=0; for(int k=0;k<3;k++)if(!fuseTaken[k]&&nd<6)dl[nd++]={fusePos[k].x,fusePos[k].y,fusePos[k].z,3.5f,0.8f,1.f,0.85f,0.3f}; if(monsterOn&&nd<6)dl[nd++]={mx,mfeet+1.7f,mz,3.2f,0.35f,1.f,0.1f,0.1f};
    const float cosCut=cosf(0.5f); int myFloor=ey>UPY+0.5f?1:0; bool nearStair=(ex>3.5f&&ex<11.f&&ez>-9.f&&ez<4.f);
    int tilesN=0;
    auto light=[&](const Tile&q,float*L){ float lr=q.bl[0]+q.ff[0]*fk[0],lg=q.bl[1]+q.ff[1]*fk[0],lb=q.bl[2]+q.ff[2]*fk[0]; float nx=q.nx,ny=q.ny,nz=q.nz;
      for(int i=0;i<nd;i++){ const DL&l=dl[i]; float dx=l.x-q.cx,dy=l.y-q.cy,dz=l.z-q.cz; float d2=dx*dx+dy*dy+dz*dz; if(d2>=l.R*l.R)continue; float d=sqrtf(d2); float ndl=(nx*dx+ny*dy+nz*dz)/(d+1e-4f); if(ndl<=0.f)continue; float a=1.f-d/l.R; a*=a; float k=l.I*a*(0.3f+0.7f*ndl); lr+=k*l.r;lg+=k*l.g;lb+=k*l.b; }
      for(int i=0;i<nf;i++){ const FL&f2=fls[i]; if(!f2.on)continue; float dx=q.cx-f2.x,dy=q.cy-f2.y,dz=q.cz-f2.z; float d2=dx*dx+dy*dy+dz*dz; if(d2>324.f||d2<1e-4f)continue; float d=sqrtf(d2); float ca=(f2.dx*dx+f2.dy*dy+f2.dz*dz)/d; if(ca<cosCut)continue; float ndl=-(nx*dx+ny*dy+nz*dz)/d; if(ndl<=0.f)continue; float sp2=(ca-cosCut)/(1.f-cosCut); sp2=sqrtf(clampf(sp2*1.6f,0,1)); if(!clear3(f2.x,f2.y,f2.z,q.cx+nx*0.06f,q.cy+ny*0.06f,q.cz+nz*0.06f))continue; float k=f2.I*sp2/(1.f+0.045f*d2)*(0.3f+0.7f*ndl); lr+=k*1.f;lg+=k*0.95f;lb+=k*0.82f; }
      L[0]=lr;L[1]=lg;L[2]=lb; };
    auto uvOf=[&](const Tile&q,int k,float&u,float&v){ float x=q.c[k][0],y=q.c[k][1],z=q.c[k][2]; if(fabsf(q.ny)>0.7f){ float sc=(q.kind==3||q.kind>=30)?0.8f:2.4f; u=x/sc; v=z/sc; } else { float sc=(q.kind==3||q.kind>=30)?0.8f:3.2f; float h=fabsf(q.nx)>fabsf(q.nz)?z:x; u=h/sc; v=1.f-(y-(q.fl?UPY:0.f))/sc; if(q.kind==3||q.kind>=30)v=1.f-y/sc; } };
    auto doTile=[&](const Tile&q){ if(q.kind==20+vi&&(st==PLAY||st==WIN||st==LOSE))return; if(q.fl!=myFloor&&!nearStair)return; float dx=q.cx-ex,dy=q.cy-ey,dz=q.cz-ez; float d2=dx*dx+dy*dy+dz*dz; if(d2>34.f*34.f)return; float along=dx*fx+dy*fy+dz*fz; if(along<-1.3f)return; float L[3]; light(q,L); int m=matOf(q.kind);
      if(q.emis>0||m<0||sortBack){ float col[3]; if(q.emis>0){ col[0]=q.r;col[1]=q.g;col[2]=q.b; } else { col[0]=sqrtf(clampf(q.r*L[0],0,1)); col[1]=sqrtf(clampf(q.g*L[1],0,1)); col[2]=sqrtf(clampf(q.b*L[2],0,1)); } float u,v; palUV(col[0],col[1],col[2],u,v);
        if(sortBack){ Pend p; p.d=d2; for(int k=0;k<4;k++)for(int mm=0;mm<3;mm++)p.c[k*3+mm]=q.c[k][mm]; p.u=u;p.v=v; pending.push_back(p); return; }
        pushTri(out,q.c[0],q.c[1],q.c[2],u,v); pushTri(out,q.c[0],q.c[2],q.c[3],u,v); tilesN++; return; }
      float tr=1.f,tg=1.f,tb=1.f; if(q.kind>=30){ tr=clampf(q.r*1.2f,0.2f,1.3f); tg=clampf(q.g*1.2f,0.2f,1.3f); tb=clampf(q.b*1.2f,0.2f,1.3f); } else if(q.kind==3){ tr=clampf(q.r/0.6f,0.3f,1.4f); tg=clampf(q.g/0.6f,0.3f,1.4f); tb=clampf(q.b/0.6f,0.3f,1.4f); }
      float lc[3]={clampf(1.5f*sqrtf(L[0])*tr,0,1),clampf(1.5f*sqrtf(L[1])*tg,0,1),clampf(1.5f*sqrtf(L[2])*tb,0,1)}; float pu,pv; palUV(lc[0],lc[1],lc[2],pu,pv);
      float uu[4],vv[4]; for(int k=0;k<4;k++)uvOf(q,k,uu[k],vv[k]); std::vector<float>&mo=so.mat[m]; const int ti[6]={0,1,2,0,2,3};
      for(int j=0;j<6;j++){ int k=ti[j]; pushV(mo,q.c[k][0],q.c[k][1],q.c[k][2],uu[k],vv[k]); pushV(so.light,q.c[k][0],q.c[k][1],q.c[k][2],pu,pv); } tilesN++; };
    pending.clear(); for(const Tile&q:tiles)doTile(q); for(const Tile&q:dyn)doTile(q);
    if(sortBack){ std::sort(pending.begin(),pending.end(),[](const Pend&a,const Pend&b){return a.d>b.d;}); for(const Pend&p:pending){ pushTri(out,p.c,p.c+3,p.c+6,p.u,p.v); pushTri(out,p.c,p.c+6,p.c+9,p.u,p.v); tilesN++; } }
    size_t tn=out.size()/15+so.light.size()/5; for(auto&mm:so.mat)tn+=mm.size()/15; nTilesLast=tilesN; nTrisLast=(int)tn; }
  // ---------- الواجهة (نفس تخطيط نسخة الأندرويد: عربية RTL) ----------
  struct Ui{ std::vector<float> tris,dim,txt; };
  static void uiQuad(std::vector<float>&o,float x,float y,float w,float h,float u0,float v0,float u1,float v1){ float p[6][4]={{x,y,u0,v0},{x+w,y,u1,v0},{x+w,y+h,u1,v1},{x,y,u0,v0},{x+w,y+h,u1,v1},{x,y+h,u0,v1}}; for(auto&q:p)for(float c:q)o.push_back(c); }
  static void uiTxt(Ui&u,int id,float x,float y,float sc,int align){ const LTxt&t=LT[id]; float w=t.w*sc,h=t.h*sc; float px=align==0?x:align==1?x-w*0.5f:x-w; uiQuad(u.txt,px,y,w,h,(float)t.x/LT_W,(float)t.y/LT_H,(float)(t.x+t.w)/LT_W,(float)(t.y+t.h)/LT_H); }
  static void uiDim(Ui&u,float x,float y,float w,float h){ uiQuad(u.dim,x,y,w,h,0.5f,0.5f,0.5f,0.5f); }
  static void uiBorder(Ui&u,float x,float y,float w,float h,float t,float r,float g,float b){ hudRect(u.tris,x,y,w,t,r,g,b); hudRect(u.tris,x,y+h-t,w,t,r,g,b); hudRect(u.tris,x,y,t,h,r,g,b); hudRect(u.tris,x+w-t,y,t,h,r,g,b); }
  int objectiveId(int i)const{ int f=foundCount(); if(power)return T_OBJE; if(f>=3)return T_OBJP; return f==0?T_OBJ0:(f==1?T_OBJ1:T_OBJ2); }
  void buildHud(int vi,float W,float H,Ui&u)const{
    float k=H>700?1.f:0.62f; float sc=H>700?3.f:2.f; char b[128];
    if(st==PLAY||st==WIN||st==LOSE){ const Player&p=pl[vi];
      hudRect(u.tris,W*0.5f-2,H*0.5f-2,4,4,0.8f,0.8f,0.78f);
      // أعلى اليسار: البطارية (كما في الأندرويد)
      uiTxt(u,T_BATTERY,34*k,26*k,k,0); hudRect(u.tris,45*k,80*k,282*k,9*k,0.13f,0.11f,0.08f); hudRect(u.tris,45*k,80*k,282*k*p.battery,9*k,0.78f,0.69f,0.5f);
      if(nPlayers>1)uiTxt(u,vi?T_P2:T_P1,34*k,104*k,k,0);
      // أعلى اليمين: الهدف
      uiTxt(u,objectiveId(vi),W-120*k,44*k,k,2);
      // التحمّل (الركض) أسفل اليسار
      hudRect(u.tris,45*k,H-60*k,200*k,6*k,0.1f,0.1f,0.1f); hudRect(u.tris,45*k,H-60*k,200*k*p.stam,6*k,0.35f,0.7f,0.4f);
      bool nearF=false; for(int j=0;j<3;j++)if(!fuseTaken[j]&&sqf(fusePos[j].x-p.x)+sqf(fusePos[j].z-p.z)<2.9f&&fabsf(feet[vi])<1.f)nearF=true; bool nearP=!power&&sqf(panelX-p.x)+sqf(panelZ-p.z)<4.f;
      int dn=doorNear(p.x+sinf(p.yaw)*0.7f,p.z+cosf(p.yaw)*0.7f,feet[vi],1.3f);
      if(!p.down){ int pid=-1; if(nearF)pid=T_TAKE; else if(nearP)pid=p.fuses>0?T_INSTALL:T_PANEL; else if(dn>=0)pid=doors[dn].locked?T_LOCKED:(doors[dn].open?T_CLOSE:T_OPEN); if(pid>=0)uiTxt(u,pid,W*0.5f,H*0.6f,k,1); }
      if(p.msgT>0&&p.msg>=0&&!p.down)uiTxt(u,p.msg,W*0.5f,H*0.30f,k,1);
      if(monsterOn&&!p.down&&seesAny&&chaseDist<14.f)uiTxt(u,T_RUN,W*0.5f,H*0.38f,k,1);
      if(p.down){ uiDim(u,0,0,W,H); uiTxt(u,T_CAUGHT,W*0.5f,H*0.38f,k,1); } }
    if(showFps||st==FPSTEST){ snprintf(b,128,"FPS %d",(int)(fps+0.5f)); hudText(u.tris,W-16-textW(b,sc),H-16-8*sc,sc,b,0.4f,1.f,0.4f); }
    if(st==FPSTEST&&vi==0){ snprintf(b,128,"FPS TEST %d/20 S  (UNCAPPED)  %d VIEW(S)  %d TRIS",(int)testT,testViews,nTrisLast); hudText(u.tris,16,12,sc,b,1.f,1.f,0.4f); hudText(u.tris,16,12+9*sc,sc,"OPTIONS/CIRCLE: CANCEL",0.7f,0.7f,0.7f); } }
  void buildScreen(float W,float H,Ui&u)const{ // طبقة كاملة الشاشة: قائمة / نتائج
    float k=H/1080.f; char b[160];
    if(st==MENU){ uiDim(u,0,0,W,H); uiTxt(u,T_TITLE,W*0.5f,H*0.14f,k,1); uiTxt(u,T_SUB1,W*0.5f,H*0.14f+120*k,k,1); uiTxt(u,T_SUB2,W*0.5f,H*0.14f+158*k,k,1);
      const int items[4]={T_M_ONE,T_M_TWO,T_M_FPS2,T_M_FPS1}; float bw=520*k,bh=78*k,bx=W*0.5f-bw*0.5f,by=H*0.40f;
      for(int i=0;i<4;i++){ float y=by+i*(bh+16*k); bool s=(i==menuSel); uiDim(u,bx,y,bw,bh); uiBorder(u,bx,y,bw,bh,s?3*k:2*k,s?0.88f:0.2f,s?0.77f:0.2f,s?0.55f:0.19f); uiTxt(u,items[i],W*0.5f,y+(bh-LT[items[i]].h*k)*0.5f,k,1); }
      uiTxt(u,T_HELP1,W*0.5f,H*0.90f,k,1); uiTxt(u,T_HELP2,W*0.5f,H*0.90f+34*k,k,1);
      if(reportReady){ float sc=2.5f*k*1.3f; hudText(u.tris,W*0.5f-textW(report.c_str(),sc)*0.5f,H*0.80f,sc,report.c_str(),0.8f,1.f,0.8f); hudText(u.tris,W*0.5f-textW("SAVED TO /DATA/LS_FPS.TXT",sc)*0.5f,H*0.80f+12*sc,sc,"SAVED TO /DATA/LS_FPS.TXT",0.6f,0.6f,0.6f); } }
    if(st==WIN||st==LOSE){ uiDim(u,0,H*0.34f,W,H*0.3f); uiTxt(u,st==WIN?(nPlayers>1?T_ESCAPED2:T_ESCAPED1):T_OVER,W*0.5f,H*0.38f,k,1); if(stT>1.5f)uiTxt(u,T_MENU_X,W*0.5f,H*0.54f,k,1); }
  }
};
// فكّ ضغط أطلس النصوص إلى RGBA (ألوان مضروبة بالألفا): 4 بايت لكل بكسل
static void ltDecode(std::vector<uint8_t>&rgba){ std::vector<uint8_t> a((size_t)LT_W*LT_H,0); size_t o=0; for(unsigned i=0;i+1<LT_RLE_N&&o<a.size();i+=2){ for(int j=0;j<LT_RLE[i+1]&&o<a.size();j++)a[o++]=LT_RLE[i]; }
  rgba.assign((size_t)LT_W*LT_H*4,0); for(int t=0;t<T_COUNT;t++){ const LTxt&r=LT[t]; for(int y=r.y;y<r.y+r.h&&y<LT_H;y++)for(int x=r.x;x<r.x+r.w&&x<LT_W;x++){ int al=a[(size_t)y*LT_W+x]; uint8_t*q=&rgba[((size_t)y*LT_W+x)*4]; q[0]=(uint8_t)(r.r*al/255);q[1]=(uint8_t)(r.g*al/255);q[2]=(uint8_t)(r.b*al/255);q[3]=(uint8_t)al; } } }
// فكّ نسيج RGB565 إلى RGBA8
static void ltexDecode(int i,std::vector<uint8_t>&rgba,int&size){ size=LTEX_S[i]; size_t off=0; for(int k=0;k<i;k++)off+=(size_t)LTEX_S[k]*LTEX_S[k]; rgba.resize((size_t)size*size*4); for(size_t p=0;p<(size_t)size*size;p++){ unsigned v=LTEX[off+p]; rgba[p*4]=(uint8_t)(((v>>11)&31)*255/31); rgba[p*4+1]=(uint8_t)(((v>>5)&63)*255/63); rgba[p*4+2]=(uint8_t)((v&31)*255/31); rgba[p*4+3]=255; } }
} // namespace ls
