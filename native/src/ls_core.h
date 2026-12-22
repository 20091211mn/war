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
namespace ls {
static const float PI=3.14159265f;
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static inline float sqf(float v){return v*v;}
struct Aabb{ float x0,y0,z0,x1,y1,z1; };
struct Tile{ float c[4][3]; float cx,cy,cz,nx,ny,nz; float r,g,b; float emis; int zone; int kind; };
struct Light{ float x,y,z; float R; float I; int zone; float r,g,b; };
struct PInput{ float mx=0,my=0,lx=0,ly=0; bool sprint=false,use=false,flash=false,pause=false,fps=false,up=false,down=false,ok=false,back=false; bool connected=true; };
struct Player{ float x=0,z=0,yaw=0,pitch=0,stam=1,bob=0,eye=1.6f; bool down=false,flash=true,active=false; int fuses=0; std::string msg; float msgT=0; float moved=0; };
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

// ---------- بناء المجسمات (مربعات مقسّمة) ----------
static void addBox(std::vector<Tile>&out,const float*lo,const float*hi,float r,float g,float b,float emis,float step,int faceMask,int kind){
  for(int f=0;f<6;f++){ if(!(faceMask&(1<<f)))continue; int a=f>>1; float sg=(f&1)?1.f:-1.f; int u=(a+1)%3,v=(a+2)%3; int nu=std::max(1,(int)ceilf((hi[u]-lo[u])/step-0.001f)),nv=std::max(1,(int)ceilf((hi[v]-lo[v])/step-0.001f));
    float pa=sg>0?hi[a]:lo[a];
    for(int i=0;i<nu;i++)for(int j=0;j<nv;j++){ float u0=lo[u]+(hi[u]-lo[u])*i/nu,u1=lo[u]+(hi[u]-lo[u])*(i+1)/nu,v0=lo[v]+(hi[v]-lo[v])*j/nv,v1=lo[v]+(hi[v]-lo[v])*(j+1)/nv;
      Tile t; memset(&t,0,sizeof t); float uu[4]={u0,u1,u1,u0},vv[4]={v0,v0,v1,v1}; for(int k=0;k<4;k++){ t.c[k][a]=pa; t.c[k][u]=uu[k]; t.c[k][v]=vv[k]; }
      float cc[3]; cc[a]=pa; cc[u]=(u0+u1)*0.5f; cc[v]=(v0+v1)*0.5f; t.cx=cc[0];t.cy=cc[1];t.cz=cc[2]; float n[3]={0,0,0}; n[a]=sg; t.nx=n[0];t.ny=n[1];t.nz=n[2];
      float k=((i+j)&1)?0.94f:1.f; t.r=r*k;t.g=g*k;t.b=b*k; t.emis=emis; t.kind=kind; out.push_back(t); } } }

// ---------- العالم ----------
struct World{
  // الخريطة: ممر طويل (x -30..30 ، |z|<2) و10 غرف (5 شمال + 5 جنوب) ، ارتفاع 3م
  std::vector<Aabb> solid; std::vector<Tile> tiles,dyn; std::vector<Light> lamps; std::vector<bool> lampFlick; Aabb exitDoor; bool doorOpen=false;
  std::vector<float> nodeX,nodeZ; std::vector<std::vector<int>> adj; int roomNode[10]; int corrNode[5];
  float fuseX[3],fuseZ[3],fuseY[3]; bool fuseTaken[3]; int fuseRoom[3]; int fusesIn=0; bool power=false; float panelX=0,panelZ=-13.2f;
  Player pl[2]; int nPlayers=1; State st=MENU; int menuSel=0; float t=0; float stT=0; bool showFps=false; float fps=0; bool sortBack=false; bool monsterOn=true;
  // الوحش
  float mx=-26,mz=0,myaw=0; int mState=0; std::vector<int> path; float repath=0,lastSeenT=99,lsx=0,lsz=0; int patrolGoal=-1; float waitT=0; bool seesAny=false; float chaseDist=99; float loseT=0;
  uint32_t rs=777;
  // اختبار الفريمات
  float testT=0; std::vector<float> dts; std::string report; bool reportReady=false; int testViews=2;
  // الإحصاءات
  int nTilesLast=0,nTrisLast=0;

  float rnd(){ rs=rs*1664525u+1013904223u; return ((rs>>8)&0xFFFF)/65536.f; }
  static int zoneAt(float x,float z){ if(fabsf(x)>=30||fabsf(z)>=14.2f)return 11; if(fabsf(z)<2.f)return 0; int k=(int)floorf((x+30.f)/12.f); if(k<0)k=0; if(k>4)k=4; return z<0?1+k:6+k; }
  void box(float x0,float y0,float z0,float x1,float y1,float z1,float r,float g,float b,int kind,bool col=true,float emis=0,float step=1.f,int mask=63){ float lo[3]={x0,y0,z0},hi[3]={x1,y1,z1}; addBox(tiles,lo,hi,r,g,b,emis,step,mask,kind); if(col)solid.push_back({x0,y0,z0,x1,y1,z1}); }
  void wallX(float x0,float x1,float z0,float z1){ box(x0,0,z0,x1,3,z1,0.7f,0.7f,0.7f,0,true,0,1.f,0x3C|3); } // كل الأوجه عدا الأسفل والأعلى
  void init(){
    solid.clear(); tiles.clear(); lamps.clear(); lampFlick.clear();
    // أرضية وسقف
    for(int zone=0;zone<1;zone++){ (void)zone; }
    box(-30,-0.1f,-14.2f,30,0,14.2f,0.5f,0.55f,0.52f,1,false,0,1.f,1<<3);   // أرضية (وجه علوي فقط)
    box(-30,3,-14.2f,30,3.1f,14.2f,0.72f,0.74f,0.72f,2,false,0,1.5f,1<<2);   // سقف (وجه سفلي فقط)
    // جدران
    wallX(-30.1f,-29.9f,-14.2f,14.2f); wallX(29.9f,30.1f,-14.2f,14.2f); // غربي/شرقي
    wallX(-30,30,-14.2f,-14.0f); wallX(-30,30,14.0f,14.2f);                // شمالي/جنوبي خارجي
    for(int k=1;k<5;k++){ float x=-30+12*k; wallX(x-0.1f,x+0.1f,-14.2f,-2.0f); wallX(x-0.1f,x+0.1f,2.0f,14.2f); } // فواصل الغرف
    for(int k=0;k<5;k++){ float x0=-30+12*k,x1=x0+12,xc=x0+6; wallX(x0,xc-1.f,-2.2f,-2.0f); wallX(xc+1.f,x1,-2.2f,-2.0f); wallX(x0,xc-1.f,2.0f,2.2f); wallX(xc+1.f,x1,2.0f,2.2f); }
    // مجسمات الغرف: سرير + خزانة
    for(int k=0;k<5;k++)for(int s=0;s<2;s++){ float xc=-24+12*k; float sg=s?1.f:-1.f; float zb=sg*13.0f; // خلف الغرفة
      float zl=sg>0?zb-1.5f:zb-0.5f, zh=sg>0?zb+0.5f:zb+1.5f; (void)zl;(void)zh;
      float b0=sg>0?11.4f:-13.4f; box(xc+2.5f,0.25f,b0,xc+3.5f,0.75f,b0+2.0f,0.78f,0.82f,0.88f,3); box(xc+2.5f,0,b0,xc+3.5f,0.25f,b0+2.0f,0.3f,0.3f,0.33f,3,false);
      box(xc+2.6f,0.75f,b0,xc+3.4f,0.95f,b0+0.5f,0.9f,0.9f,0.92f,3,false);
      float c0=sg>0?12.3f:-13.7f; box(xc-5.1f,0,c0,xc-4.3f,1.7f,c0+1.4f,0.45f,0.5f,0.55f,3);
      float zc=sg*7.5f; box(xc-3.5f,0,zc-0.3f,xc-3.0f,1.6f,zc+0.2f,0.6f,0.6f,0.62f,3,false); // حامل مصل (شكل فقط)
    }
    // نقالات في الممر
    float gx[3]={-18,6,18}; for(int i=0;i<3;i++){ box(gx[i]-1,0.4f,-1.9f,gx[i]+1,0.75f,-1.1f,0.82f,0.84f,0.86f,3); box(gx[i]-1,0,-1.85f,gx[i]+1,0.4f,-1.15f,0.28f,0.28f,0.3f,3,false); }
    box(-7,0,1.1f,-5,0.9f,1.9f,0.5f,0.55f,0.6f,3);
    // لوحة الكهرباء في الغرفة الشمالية الوسطى (الغرفة رقم 2)
    box(-0.8f,0.9f,-14.0f,0.8f,1.9f,-13.85f,0.25f,0.3f,0.3f,3,false);
    // لافتة الخروج على الجدار الشرقي
    box(29.7f,1.2f,-0.8f,29.9f,2.2f,0.8f,0.1f,0.8f,0.25f,4,false,1.f,0.4f,1);
    // باب الخروج (يُرسم ديناميكياً)
    exitDoor={26.9f,0,-2.0f,27.3f,3,2.0f};
    // مصابيح: الممر + غرف (بعضها مطفأ)
    for(int i=0;i<7;i++){ float x=-27+9*i; lamps.push_back({x,2.9f,0,10.f,0.95f,0,0.8f,1.f,0.9f}); lampFlick.push_back(i==2||i==5); box(x-0.5f,2.93f,-0.25f,x+0.5f,3.0f,0.25f,1,1,0.95f,5,false,1.f,1.f,1<<2); }
    for(int k=0;k<5;k++)for(int s=0;s<2;s++){ int idx=k+s*5; bool on=(idx%3!=1); float x=-24+12*k,z=s?-1:-1; z=(s?8.f:-8.f); lamps.push_back({x,2.9f,z,8.f,on?0.55f:0.f,1+k+s*5,0.9f,0.95f,1.f}); lampFlick.push_back(idx==3||idx==6); if(on)box(x-0.4f,2.93f,z-0.2f,x+0.4f,3.0f,z+0.2f,1,1,0.95f,5,false,1.f,1.f,1<<2); }
    // لون الجدران والأرضيات بحسب المنطقة + بقع
    for(auto&q:tiles){ float fx=q.cx+q.nx*0.15f,fz=q.cz+q.nz*0.15f; q.zone=zoneAt(fx,fz);
      if(q.kind==0){ float r=0.6f,g=0.72f,b=0.66f; if(q.zone!=0){ r=0.74f;g=0.72f;b=0.62f; } float dado=(q.cy<0.95f)?0.68f:1.f; if(q.cy>2.7f){dado=0.85f;} int h=((int)(q.cx*7.3f)*73+(int)(q.cz*5.1f)*131+(int)(q.cy*3))&63; float n=0.92f+0.016f*(h&7); q.r=r*dado*n;q.g=g*dado*n;q.b=b*dado*n; if(q.cy<2.5f&&h==9){q.r*=0.5f;q.g*=0.35f;q.b*=0.35f;} }
      else if(q.kind==1){ bool alt=(((int)floorf(q.cx)+(int)floorf(q.cz))&1); float r,g,b; if(q.zone==0){ r=alt?0.5f:0.42f; g=alt?0.56f:0.48f; b=alt?0.52f:0.45f; } else { r=alt?0.42f:0.36f; g=alt?0.46f:0.4f; b=alt?0.52f:0.46f; } int h=((int)floorf(q.cx*3.f)*37+(int)floorf(q.cz*3.f)*101)&127; if(h<2){ r=0.32f;g=0.04f;b=0.04f; } q.r=r;q.g=g;q.b=b; }
    }
    // عقد المسارات
    nodeX.clear(); nodeZ.clear(); adj.clear(); auto addN=[&](float x,float z){ nodeX.push_back(x); nodeZ.push_back(z); adj.push_back({}); return (int)nodeX.size()-1; };
    auto link=[&](int a,int b){ adj[a].push_back(b); adj[b].push_back(a); };
    for(int k=0;k<5;k++){ corrNode[k]=addN(-24+12*k,0); if(k)link(corrNode[k-1],corrNode[k]); }
    for(int k=0;k<5;k++)for(int s=0;s<2;s++){ float x=-24+12*k; int d=addN(x,s?2.1f:-2.1f); int r=addN(x,s?8.f:-8.f); roomNode[k+s*5]=r; link(corrNode[k],d); link(d,r); }
    exitDoor={26.9f,0,-2.0f,27.3f,3,2.0f};
  }
  // ---------- مساعدات ----------
  bool rayBox(float ax,float ay,float az,float bx,float by,float bz,const Aabb&b)const{ float d[3]={bx-ax,by-ay,bz-az},o[3]={ax,ay,az},lo[3]={b.x0,b.y0,b.z0},hi[3]={b.x1,b.y1,b.z1}; float t0=0,t1=1; for(int i=0;i<3;i++){ if(fabsf(d[i])<1e-6f){ if(o[i]<lo[i]||o[i]>hi[i])return false; } else { float a=(lo[i]-o[i])/d[i],c=(hi[i]-o[i])/d[i]; if(a>c)std::swap(a,c); t0=std::max(t0,a); t1=std::min(t1,c); if(t0>t1)return false; } } return true; }
  bool clear3(float ax,float ay,float az,float bx,float by,float bz)const{ for(const Aabb&b:solid) if(rayBox(ax,ay,az,bx,by,bz,b))return false; if(!doorOpen&&rayBox(ax,ay,az,bx,by,bz,exitDoor))return false; return true; }
  bool clear2(float ax,float az,float bx,float bz)const{ return clear3(ax,0.5f,az,bx,0.5f,bz); }
  void collide(float&x,float&z,float r)const{
    for(int it=0;it<3;it++){ for(size_t i=0;i<solid.size()+1;i++){ const Aabb*b; if(i<solid.size())b=&solid[i]; else { if(doorOpen)break; b=&exitDoor; } if(b->y1<0.3f&&false)continue;
        float cx=clampf(x,b->x0,b->x1),cz=clampf(z,b->z0,b->z1); float dx=x-cx,dz=z-cz; float d2=dx*dx+dz*dz;
        if(d2<r*r){ if(d2>1e-8f){ float d=sqrtf(d2); x=cx+dx/d*r; z=cz+dz/d*r; } else { float l=x-b->x0,rr=b->x1-x,u=z-b->z0,dd=b->z1-z; float m=std::min(std::min(l,rr),std::min(u,dd)); if(m==l)x=b->x0-r; else if(m==rr)x=b->x1+r; else if(m==u)z=b->z0-r; else z=b->z1+r; } } } } }
  int nearestNode(float x,float z)const{ int best=-1; float bd=1e9f; for(size_t i=0;i<nodeX.size();i++){ float d=sqf(nodeX[i]-x)+sqf(nodeZ[i]-z); if(d<bd&&clear2(x,z,nodeX[i],nodeZ[i])){bd=d;best=(int)i;} } if(best<0){ for(size_t i=0;i<nodeX.size();i++){ float d=sqf(nodeX[i]-x)+sqf(nodeZ[i]-z); if(d<bd){bd=d;best=(int)i;} } } return best; }
  std::vector<int> bfs(int a,int b)const{ std::vector<int> prev(nodeX.size(),-2); std::vector<int> q; q.push_back(a); prev[a]=-1; for(size_t h=0;h<q.size();h++){ int u=q[h]; if(u==b)break; for(int v:adj[u])if(prev[v]==-2){prev[v]=u;q.push_back(v);} } std::vector<int> p; if(prev[b]==-2)return p; for(int u=b;u!=-1;u=prev[u])p.push_back(u); std::reverse(p.begin(),p.end()); return p; }

  // نقطة المسار التالية من (x,z) نحو (gx,gz): تتخطى عقدة قريبة إذا كانت التالية مرئية (لا ذهاب وإياب)
  bool nextWaypoint(float x,float z,float gx,float gz,float&tx,float&tz)const{ if(clear2(x,z,gx,gz)){ tx=gx;tz=gz; return false; } int a=nearestNode(x,z),b=nearestNode(gx,gz); std::vector<int> p=bfs(a,b); if(p.empty()){ tx=gx;tz=gz; return false; }
    while(p.size()>1&&sqf(nodeX[p[0]]-x)+sqf(nodeZ[p[0]]-z)<400.f&&clear2(x,z,nodeX[p[1]],nodeZ[p[1]]))p.erase(p.begin());
    tx=nodeX[p[0]]; tz=nodeZ[p[0]]; return true; }
  // ---------- بدء اللعب ----------
  void startGame(int n){ nPlayers=n; st=PLAY; stT=0; doorOpen=false; power=false; fusesIn=0; loseT=0; mState=0; path.clear(); lastSeenT=99; waitT=0; patrolGoal=-1; monsterOn=true; reportReady=false;
    for(int i=0;i<2;i++){ pl[i]=Player(); pl[i].active=(i<n); pl[i].x=-27.f+i*1.6f; pl[i].z=(i?0.7f:-0.7f); pl[i].yaw=-PI*0.5f+PI*0.5f*0; pl[i].yaw=PI*0.5f; /* ينظر نحو +x */ }
    mx=26.f; mz=0.f; myaw=0;
    int rooms[9],c=0; for(int r=0;r<10;r++)if(r!=2)rooms[c++]=r; for(int i=8;i>0;i--){ int j=(int)(rnd()*(i+1)); if(j>i)j=i; std::swap(rooms[i],rooms[j]); }
    for(int i=0;i<3;i++){ int r=rooms[i]; fuseRoom[i]=r; int k=r%5,s=r/5; float xc=-24+12*k; float c0=s?12.3f:-13.7f; fuseX[i]=xc-4.7f; fuseZ[i]=c0+0.7f; fuseY[i]=1.85f; fuseTaken[i]=false; }
    pl[0].msg="FIND 3 FUSES"; pl[0].msgT=5; if(n>1){ pl[1].msg="FIND 3 FUSES"; pl[1].msgT=5; } }
  void startTest(int views){ st=FPSTEST; testT=0; dts.clear(); reportReady=false; testViews=views; monsterOn=false; doorOpen=false; nPlayers=views; for(int i=0;i<2;i++){ pl[i]=Player(); pl[i].active=(i<views); } fusesIn=0; for(int i=0;i<3;i++){ fuseTaken[i]=false; fuseX[i]=-24+12*i; fuseZ[i]=-13.7f; fuseY[i]=1.85f; } }
  void toMenu(){ st=MENU; stT=0; monsterOn=false; }
  int numViews()const{ if(st==FPSTEST)return testViews; if(st==PLAY||st==WIN||st==LOSE)return nPlayers; return 1; }

  // ---------- تحديث ----------
  void say(Player&p,const char*m,float s=3.f){ p.msg=m; p.msgT=s; }
  void camPose(int vi,float&x,float&y,float&z,float&yaw,float&pitch)const{
    if(st==PLAY||st==WIN||st==LOSE){ const Player&p=pl[vi]; x=p.x; z=p.z; y=p.eye+sinf(p.bob)*0.035f*std::min(1.f,p.moved); yaw=p.yaw; pitch=p.pitch; return; }
    float tt=(st==FPSTEST?testT:t); float ph=tt*0.5f+vi*3.1f; // مسار الكاميرا للقائمة/اختبار الفريمات
    float seg=fmodf(ph,12.f); if(seg<6){ x=-27+seg*9.f; z=0.3f*sinf(tt); yaw=PI*0.5f+0.5f*sinf(tt*1.3f); } else { x=27-(seg-6)*9.f; z=-0.3f*sinf(tt); yaw=-PI*0.5f+0.5f*sinf(tt*1.1f); }
    y=1.6f; pitch=0.05f*sinf(tt*0.7f); }
  void update(float dt,const PInput*in){
    t+=dt; stT+=dt; if(dt>0.1f)dt=0.1f;
    if(st==MENU){ camAdvance(dt); if(in[0].down)menuSel=(menuSel+1)%4; if(in[0].up)menuSel=(menuSel+3)%4; if(in[0].fps)showFps=!showFps; if(in[0].ok){ if(menuSel==0)startGame(1); else if(menuSel==1)startGame(2); else if(menuSel==2)startTest(2); else startTest(1); } return; }
    if(st==FPSTEST){ testT+=dt; dts.push_back(dt); if(in[0].back||in[0].pause){ toMenu(); return; } if(testT>=20.f)finishTest(); return; }
    if(in[0].fps)showFps=!showFps;
    if(st==WIN||st==LOSE){ if(stT>1.5f&&(in[0].ok||in[0].back||in[0].pause))toMenu(); updateMonsterOnly(dt); return; }
    if(in[0].pause){ toMenu(); return; }
    for(int i=0;i<nPlayers;i++)updatePlayer(i,dt,in[i]);
    if(monsterOn)updateMonster(dt);
    bool allDown=true; for(int i=0;i<nPlayers;i++)if(!pl[i].down)allDown=false; if(allDown){ loseT+=dt; if(loseT>1.6f){ st=LOSE; stT=0; } }
    if(power) for(int i=0;i<nPlayers;i++) if(!pl[i].down&&pl[i].x>28.2f){ st=WIN; stT=0; }
  }
  void camAdvance(float){ }
  void finishTest(){ float tot=0,mxd=0; for(float d:dts){tot+=d; mxd=std::max(mxd,d);} std::vector<float> s=dts; std::sort(s.begin(),s.end()); float p99=s.empty()?0:s[(size_t)((s.size()-1)*0.99f)]; float avg=tot>0?dts.size()/tot:0; char b[512]; snprintf(b,sizeof b,"AVG %.1f FPS  MIN %.1f  1%% LOW %.1f  MAX FRAME %.1f MS  VIEWS %d  FRAMES %d",avg,mxd>0?1.f/mxd:0,p99>0?1.f/p99:0,mxd*1000.f,testViews,(int)dts.size()); report=b; reportReady=true; st=MENU; menuSel=0; stT=0; }
  void updatePlayer(int i,float dt,const PInput&in){ Player&p=pl[i]; if(p.msgT>0)p.msgT-=dt; if(p.down)return;
    if(in.flash)p.flash=!p.flash;
    p.yaw-=in.lx*2.9f*dt; p.pitch=clampf(p.pitch+in.ly*2.2f*dt,-1.1f,1.1f);
    float sp=2.7f; bool run=in.sprint&&p.stam>0.04f&&(fabsf(in.mx)+fabsf(in.my)>0.1f); if(run){ sp=4.5f; p.stam-=0.26f*dt; } else p.stam=std::min(1.f,p.stam+0.16f*dt);
    float fx=sinf(p.yaw),fz=cosf(p.yaw),rx=-cosf(p.yaw),rz=sinf(p.yaw); float vx=(fx*in.my+rx*in.mx),vz=(fz*in.my+rz*in.mx); float m=sqrtf(vx*vx+vz*vz); if(m>1){vx/=m;vz/=m;}
    p.x+=vx*sp*dt; p.z+=vz*sp*dt; collide(p.x,p.z,0.3f); p.moved=std::min(1.f,m); p.bob+=m*sp*dt*2.2f; runNoise[i]=run&&m>0.2f;
    if(in.use){ bool did=false; for(int k=0;k<3;k++)if(!fuseTaken[k]&&sqf(fuseX[k]-p.x)+sqf(fuseZ[k]-p.z)<4.f){ fuseTaken[k]=true; p.fuses++; say(p,"GOT A FUSE"); did=true; break; }
      if(!did&&sqf(panelX-p.x)+sqf(panelZ-p.z)<6.f){ if(p.fuses>0){ fusesIn+=p.fuses; p.fuses=0; did=true; char b[64]; snprintf(b,64,"FUSES %d/3",fusesIn); for(int q=0;q<nPlayers;q++)say(pl[q],b,3); if(fusesIn>=3){ power=true; doorOpen=true; for(int q=0;q<nPlayers;q++)say(pl[q],"POWER ON - RUN TO THE EXIT",6); } } else say(p,"NEED FUSES",2); } } }
  bool runNoise[2]={false,false};
  void updateMonsterOnly(float dt){ if(monsterOn)updateMonster(dt); }
  void updateMonster(float dt){
    // أقرب لاعب حيّ
    int tgt=-1; float bd=1e9f; for(int i=0;i<nPlayers;i++){ if(pl[i].down)continue; float d=sqf(pl[i].x-mx)+sqf(pl[i].z-mz); if(d<bd){bd=d;tgt=i;} }
    if(tgt<0){ return; } float dist=sqrtf(bd); chaseDist=dist; bool sees=dist<16.f&&clear3(mx,1.2f,mz,pl[tgt].x,1.2f,pl[tgt].z); seesAny=sees;
    bool hears=runNoise[tgt]&&dist<13.f; if(sees||hears){ lastSeenT=0; lsx=pl[tgt].x; lsz=pl[tgt].z; } else lastSeenT+=dt;
    float speed; float gx,gz; bool direct=false;
    if(sees){ mState=2; speed=3.9f; gx=pl[tgt].x; gz=pl[tgt].z; direct=true; }
    else if(lastSeenT<9.f){ mState=1; speed=3.3f; gx=lsx; gz=lsz; if(sqf(gx-mx)+sqf(gz-mz)<1.f)lastSeenT=99; }
    else { mState=0; speed=1.9f; if(waitT>0){ waitT-=dt; return; } if(patrolGoal<0||sqf(nodeX[patrolGoal]-mx)+sqf(nodeZ[patrolGoal]-mz)<1.2f){ if(patrolGoal>=0){ waitT=1.5f; patrolGoal=-1; return; } patrolGoal=roomNode[(int)(rnd()*10)%10]; } gx=nodeX[patrolGoal]; gz=nodeZ[patrolGoal]; }
    if(!direct){ float tx,tz; nextWaypoint(mx,mz,gx,gz,tx,tz); gx=tx; gz=tz; }
    float dx=gx-mx,dz=gz-mz,d=sqrtf(dx*dx+dz*dz); if(d>0.01f){ myaw=atan2f(dx,dz); float s=std::min(speed*dt,d); mx+=dx/d*s; mz+=dz/d*s; collide(mx,mz,0.3f); }
    for(int i=0;i<nPlayers;i++){ if(pl[i].down)continue; if(sqf(pl[i].x-mx)+sqf(pl[i].z-mz)<0.85f*0.85f){ pl[i].down=true; say(pl[i],"YOU WERE CAUGHT",99); if(nPlayers>1)for(int q=0;q<nPlayers;q++)if(q!=i&&!pl[q].down)say(pl[q],"YOUR FRIEND WAS CAUGHT!",4); } } }

  // ---------- توليد المشهد ----------
  void prepareFrame(){ dyn.clear(); // كائنات متحركة
    auto B=[&](float x0,float y0,float z0,float x1,float y1,float z1,float r,float g,float b,float em,float step,int kind){ float lo[3]={x0,y0,z0},hi[3]={x1,y1,z1}; size_t o=dyn.size(); addBox(dyn,lo,hi,r,g,b,em,step,63,kind); for(size_t i=o;i<dyn.size();i++){ Tile&q=dyn[i]; q.zone=zoneAt(q.cx+q.nx*0.15f,q.cz+q.nz*0.15f); } };
    if(!doorOpen){ B(exitDoor.x0,0,exitDoor.z0,exitDoor.x1,3,exitDoor.z1,0.55f,0.1f,0.1f,0,1.f,6); }
    for(int k=0;k<3;k++)if(!fuseTaken[k]){ float p=0.8f+0.2f*sinf(t*4+k); B(fuseX[k]-0.1f,fuseY[k]-0.1f,fuseZ[k]-0.1f,fuseX[k]+0.1f,fuseY[k]+0.1f,fuseZ[k]+0.1f,1.f*p,0.85f*p,0.15f*p,1.f,0.2f,7); }
    float pr=power?0.2f:0.9f,pg=power?0.9f:0.2f; B(-0.5f,1.1f,-13.85f,0.5f,1.7f,-13.78f,pr,pg,0.15f,1.f,0.5f,7);
    if(st==PLAY||st==WIN||st==LOSE){ for(int i=0;i<nPlayers;i++){ const Player&p=pl[i]; if(p.down&&false)continue; float c=i?0.2f:0.9f; // لاعب: جسم + رأس
        B(p.x-0.22f,0.15f,p.z-0.22f,p.x+0.22f,1.35f,p.z+0.22f,0.15f,0.3f+0.2f*(1-c),c*0.6f+0.2f,0,0.6f,20+i); B(p.x-0.15f,1.35f,p.z-0.15f,p.x+0.15f,1.65f,p.z+0.15f,0.8f,0.65f,0.55f,0,0.4f,20+i); } }
    if(monsterOn&&(st==PLAY||st==LOSE||st==WIN)){ float x=mx,z=mz; float c=cosf(myaw),s=sinf(myaw); // وحش طويل نحيل بذراعين طويلتين وعينين حمراوين
        B(x-0.25f,0.25f,z-0.25f,x+0.25f,1.55f,z+0.25f,0.05f,0.045f,0.05f,0,0.5f,9); B(x-0.2f,1.55f,z-0.2f,x+0.2f,1.95f,z+0.2f,0.12f,0.1f,0.1f,0,0.4f,9);
        float ax=c*0.38f,az=-s*0.38f; B(x+ax-0.07f,0.5f,z+az-0.07f,x+ax+0.07f,1.5f,z+az+0.07f,0.07f,0.06f,0.06f,0,0.5f,9); B(x-ax-0.07f,0.5f,z-az-0.07f,x-ax+0.07f,1.5f,z-az+0.07f,0.07f,0.06f,0.06f,0,0.5f,9);
        float ex=s*0.2f,ez=c*0.2f; float sx=c*0.09f,sz=-s*0.09f; for(int e=-1;e<=1;e+=2){ B(x+ex+sx*e-0.04f,1.75f,z+ez+sz*e-0.04f,x+ex+sx*e+0.04f,1.82f,z+ez+sz*e+0.04f,1.f,0.05f,0.05f,1.f,0.2f,10); } }
    // اللمبات الديناميكية
  }
  float flickerMul(int i)const{ if(!monsterOn||pl[i].down)return 1.f; float d=sqrtf(sqf(pl[i].x-mx)+sqf(pl[i].z-mz)); if(d>11.f)return 1.f; float k=1.f-d/11.f; float w=sinf(t*53.f)+sinf(t*29.f+1.f)+sinf(t*7.f); return w>2.2f-k*1.6f?0.15f:1.f; }
  // يبني مثلثات المشهد للعرض vi ويحسب مصفوفة الإسقاط
  void buildView(int vi,float aspect,float fovV,std::vector<float>&out,float*vpOut){
    float ex,ey,ez,yaw,pitch; camPose(vi,ex,ey,ez,yaw,pitch); float cp=cosf(pitch),sp=sinf(pitch); float fx=sinf(yaw)*cp,fy=sp,fz=cosf(yaw)*cp; float rx=-cosf(yaw),rz=sinf(yaw); float ux=-sinf(yaw)*sp,uy=cp,uz=-cosf(yaw)*sp;
    float P[16]={0},V[16]={0}; float f=1.f/tanf(fovV*0.5f),zn=0.08f,zf=60.f; P[0]=f/aspect;P[5]=f;P[10]=(zf+zn)/(zn-zf);P[11]=-1;P[14]=2*zf*zn/(zn-zf);
    V[0]=rx;V[4]=0;V[8]=rz;V[12]=-(rx*ex+rz*ez); V[1]=ux;V[5]=uy;V[9]=uz;V[13]=-(ux*ex+uy*ey+uz*ez); V[2]=-fx;V[6]=-fy;V[10]=-fz;V[14]=fx*ex+fy*ey+fz*ez; V[15]=1; mul4(P,V,vpOut);
    // الأضواء
    std::vector<Light> L=lamps; for(size_t i=0;i<L.size();i++){ if(lampFlick[i]){ float w=sinf(t*37.f+i*2.f)+sinf(t*5.3f+i); if(w>1.2f)L[i].I*=0.1f; } if(!power&&L[i].zone==0&&false)L[i].I*=0.5f; if(power&&L[i].zone==0)L[i].g=1.f; }
    for(int k=0;k<3;k++)if(!fuseTaken[k])L.push_back({fuseX[k],fuseY[k],fuseZ[k],5.f,0.8f,zoneAt(fuseX[k],fuseZ[k]),1.f,0.85f,0.3f});
    L.push_back({0,1.5f,-13.4f,5.f,0.6f,3,power?0.3f:1.f,power?1.f:0.3f,0.2f});
    if(monsterOn)L.push_back({mx,1.7f,mz,3.2f,0.35f,zoneAt(mx,mz),1.f,0.1f,0.1f});
    struct FL{ float x,y,z,dx,dy,dz,I; bool on; }; FL fls[2]; int nf=0;
    for(int i=0;i<nPlayers&&st!=MENU&&st!=FPSTEST;i++){ const Player&p=pl[i]; float yw=p.yaw,pc=p.pitch; float cpp=cosf(pc); FL a; a.dx=sinf(yw)*cpp; a.dy=sinf(pc); a.dz=cosf(yw)*cpp; a.x=p.x+a.dx*0.25f; a.y=p.eye-0.1f; a.z=p.z+a.dz*0.25f; a.I=2.4f*flickerMul(i); a.on=p.flash&&!p.down; fls[nf++]=a; }
    if(st==FPSTEST||st==MENU){ FL a; a.dx=fx;a.dy=fy;a.dz=fz;a.x=ex;a.y=ey-0.1f;a.z=ez;a.I=2.4f;a.on=true; fls[nf++]=a; }
    const float cosCut=cosf(0.5f); // نصف زاوية 28.6 درجة
    struct Item{ float d; size_t i; }; std::vector<Item> order; int tilesN=0;
    auto shade=[&](const Tile&q,float*col){ float lr=0.045f,lg=0.055f,lb=0.08f; float nx=q.nx,ny=q.ny,nz=q.nz;
      for(const Light&l:L){ if(l.I<=0.f||l.zone!=q.zone)continue; float dx=l.x-q.cx,dy=l.y-q.cy,dz=l.z-q.cz; float d2=dx*dx+dy*dy+dz*dz; if(d2>=l.R*l.R)continue; float d=sqrtf(d2); float ndl=(nx*dx+ny*dy+nz*dz)/(d+1e-4f); if(ndl<=0.f)continue; float a=1.f-d/l.R; a*=a; float k=l.I*a*(0.3f+0.7f*ndl); lr+=k*l.r;lg+=k*l.g;lb+=k*l.b; }
      for(int i=0;i<nf;i++){ const FL&f2=fls[i]; if(!f2.on)continue; float dx=q.cx-f2.x,dy=q.cy-f2.y,dz=q.cz-f2.z; float d2=dx*dx+dy*dy+dz*dz; if(d2>324.f||d2<1e-4f)continue; float d=sqrtf(d2); float ca=(f2.dx*dx+f2.dy*dy+f2.dz*dz)/d; if(ca<cosCut)continue; float ndl=-(nx*dx+ny*dy+nz*dz)/d; if(ndl<=0.f)continue; float sp2=(ca-cosCut)/(1.f-cosCut); sp2=sqrtf(clampf(sp2*1.6f,0,1)); if(!clear3(f2.x,f2.y,f2.z,q.cx+nx*0.06f,q.cy+ny*0.06f,q.cz+nz*0.06f))continue; float k=f2.I*sp2/(1.f+0.045f*d2)*(0.3f+0.7f*ndl); lr+=k*1.f;lg+=k*0.95f;lb+=k*0.82f; }
      if(q.emis>0){ col[0]=q.r;col[1]=q.g;col[2]=q.b; return; }
      col[0]=sqrtf(clampf(q.r*lr,0,1)); col[1]=sqrtf(clampf(q.g*lg,0,1)); col[2]=sqrtf(clampf(q.b*lb,0,1)); };
    auto doTile=[&](const Tile&q){ if(q.kind==20+vi&&(st==PLAY||st==WIN||st==LOSE))return; float dx=q.cx-ex,dy=q.cy-ey,dz=q.cz-ez; float d2=dx*dx+dy*dy+dz*dz; if(d2>34.f*34.f)return; float along=dx*fx+dy*fy+dz*fz; if(along<-1.3f)return; float col[3]; shade(q,col); float u,v; palUV(col[0],col[1],col[2],u,v);
      if(sortBack){ // بلا depth: نخزّن ونرتّب
        pending.push_back({d2,{q.c[0][0],q.c[0][1],q.c[0][2],q.c[1][0],q.c[1][1],q.c[1][2],q.c[2][0],q.c[2][1],q.c[2][2],q.c[3][0],q.c[3][1],q.c[3][2]},u,v}); return; }
      pushTri(out,q.c[0],q.c[1],q.c[2],u,v); pushTri(out,q.c[0],q.c[2],q.c[3],u,v); tilesN++; };
    pending.clear(); for(const Tile&q:tiles)doTile(q); for(const Tile&q:dyn)doTile(q);
    if(sortBack){ std::sort(pending.begin(),pending.end(),[](const Pend&a,const Pend&b){return a.d>b.d;}); for(const Pend&p:pending){ pushTri(out,p.c,p.c+3,p.c+6,p.u,p.v); pushTri(out,p.c,p.c+6,p.c+9,p.u,p.v); tilesN++; } }
    nTilesLast=tilesN; nTrisLast=(int)(out.size()/15); }
  struct Pend{ float d; float c[12]; float u,v; }; std::vector<Pend> pending;

  // ---------- الواجهة ----------
  const char* objective(int i,char*buf)const{ const Player&p=pl[i]; if(power)snprintf(buf,96,"GET TO THE EXIT!"); else if(p.fuses>0)snprintf(buf,96,"PUT THE FUSE IN THE PANEL (NORTH ROOM 3)"); else snprintf(buf,96,"FIND FUSES: %d/3 IN THE PANEL",fusesIn); return buf; }
  void buildHud(int vi,float W,float H,std::vector<float>&o)const{
    float sc=H>700?3.f:2.f; char b[128];
    if(st==PLAY||st==WIN||st==LOSE){ const Player&p=pl[vi]; hudRect(o,W*0.5f-2,H*0.5f-2,4,4,0.9f,0.9f,0.9f);
      objective(vi,b); hudText(o,16,12,sc,b,0.95f,0.95f,0.7f);
      if(nPlayers>1){ snprintf(b,128,"P%d",vi+1); hudText(o,W-16-textW(b,sc),12,sc,b,vi?0.4f:1.f,0.8f,vi?1.f:0.4f); }
      snprintf(b,128,"FUSES %d  IN PANEL %d/3  %s",p.fuses,fusesIn,p.flash?"LIGHT ON":"LIGHT OFF"); hudText(o,16,12+9*sc,sc,b,0.8f,0.9f,0.8f);
      hudRect(o,16,H-16-8,200,8,0.1f,0.1f,0.1f); hudRect(o,17,H-15-8,198*p.stam,6,0.3f,0.8f,0.4f); hudText(o,16,H-16-8-9*sc,sc,"STAMINA",0.7f,0.7f,0.7f);
      bool nearF=false; for(int k=0;k<3;k++)if(!fuseTaken[k]&&sqf(fuseX[k]-p.x)+sqf(fuseZ[k]-p.z)<4.f)nearF=true; bool nearP=sqf(panelX-p.x)+sqf(panelZ-p.z)<6.f;
      if(!p.down&&nearF)hudText(o,W*0.5f-textW("X: TAKE THE FUSE",sc)*0.5f,H*0.62f,sc,"X: TAKE THE FUSE",1.f,0.95f,0.4f); else if(!p.down&&nearP)hudText(o,W*0.5f-textW("X: USE THE PANEL",sc)*0.5f,H*0.62f,sc,"X: USE THE PANEL",1.f,0.95f,0.4f);
      if(p.msgT>0&&!p.msg.empty())hudText(o,W*0.5f-textW(p.msg.c_str(),sc)*0.5f,H*0.30f,sc,p.msg.c_str(),1.f,0.7f,0.5f);
      if(monsterOn&&!p.down&&seesAny&&chaseDist<14.f)hudText(o,W*0.5f-textW("RUN!",sc*2)*0.5f,H*0.4f,sc*2,"RUN!",1.f,0.15f,0.1f);
      if(p.down)hudRect(o,0,0,W,H,0.25f,0.0f,0.0f); if(p.down)hudText(o,W*0.5f-textW("YOU WERE CAUGHT",sc*2)*0.5f,H*0.42f,sc*2,"YOU WERE CAUGHT",1.f,0.2f,0.2f); }
    if(showFps||st==FPSTEST){ snprintf(b,128,"FPS %d",(int)(fps+0.5f)); hudText(o,W-16-textW(b,sc),(nPlayers>1&&st==PLAY)?12+9*sc:12,sc,b,0.4f,1.f,0.4f); }
    if(st==FPSTEST&&vi==0){ snprintf(b,128,"FPS TEST %d/20 S  (UNCAPPED)  %d VIEW(S)  %d TRIS",(int)testT,testViews,nTrisLast); hudText(o,16,12,sc,b,1.f,1.f,0.4f); hudText(o,16,12+9*sc,sc,"OPTIONS/CIRCLE: CANCEL",0.7f,0.7f,0.7f); } }
  void buildScreen(float W,float H,std::vector<float>&o)const{ // طبقة كاملة الشاشة: قائمة / نتائج
    float sc=H>700?4.f:2.f; char b[160];
    if(st==MENU){ hudRect(o,0,H*0.18f-sc*2,W,sc*40,0.0f,0.0f,0.0f); hudText(o,W*0.5f-textW("LAST SHIFT",sc*2.5f)*0.5f,H*0.2f,sc*2.5f,"LAST SHIFT",0.9f,0.15f,0.12f);
      hudText(o,W*0.5f-textW("PS4 EDITION",sc)*0.5f,H*0.2f+sc*2.5f*9,sc,"PS4 EDITION",0.7f,0.7f,0.7f);
      const char*items[4]={"ONE PLAYER","TWO PLAYERS - SPLIT SCREEN","FPS TEST - 2 VIEWS","FPS TEST - 1 VIEW"};
      hudRect(o,W*0.2f,H*0.45f-sc*2,W*0.6f,sc*9*4+sc*14,0,0,0);
      for(int i=0;i<4;i++){ bool s=(i==menuSel); snprintf(b,160,"%s%s",s?"> ":"  ",items[i]); hudText(o,W*0.5f-textW("> TWO PLAYERS - SPLIT SCREEN",sc)*0.5f,H*0.45f+i*sc*11,sc,b,s?1.f:0.6f,s?0.9f:0.6f,s?0.3f:0.6f); }
      hudText(o,W*0.5f-textW("UP/DOWN + X   TRIANGLE: FPS COUNTER",sc*0.75f)*0.5f,H*0.45f+4*sc*11+sc*3,sc*0.75f,"UP/DOWN + X   TRIANGLE: FPS COUNTER",0.7f,0.7f,0.7f);
      hudText(o,W*0.5f-textW("L STICK MOVE  R STICK LOOK  L3 RUN  SQUARE LIGHT  X USE",sc*0.7f)*0.5f,H*0.86f,sc*0.7f,"L STICK MOVE  R STICK LOOK  L3 RUN  SQUARE LIGHT  X USE",0.6f,0.6f,0.6f);
      hudText(o,W*0.5f-textW("2 PLAYERS: SECOND CONTROLLER",sc*0.7f)*0.5f,H*0.86f+sc*9,sc*0.7f,"2 PLAYERS: SECOND CONTROLLER",0.6f,0.6f,0.6f);
      if(reportReady){ hudText(o,W*0.5f-textW("LAST FPS TEST",sc)*0.5f,H*0.7f,sc,"LAST FPS TEST",1.f,1.f,0.4f); hudText(o,W*0.5f-textW(report.c_str(),sc*0.65f)*0.5f,H*0.7f+sc*10,sc*0.65f,report.c_str(),0.8f,1.f,0.8f); hudText(o,W*0.5f-textW("SAVED TO /DATA/LS_FPS.TXT",sc*0.65f)*0.5f,H*0.7f+sc*20,sc*0.65f,"SAVED TO /DATA/LS_FPS.TXT",0.6f,0.6f,0.6f); } }
    if(st==WIN){ hudRect(o,0,H*0.36f,W,sc*30,0,0,0); hudText(o,W*0.5f-textW("YOU ESCAPED!",sc*2.5f)*0.5f,H*0.4f,sc*2.5f,"YOU ESCAPED!",0.4f,1.f,0.4f); if(stT>1.5f)hudText(o,W*0.5f-textW("X: MENU",sc)*0.5f,H*0.4f+sc*25,sc,"X: MENU",0.8f,0.8f,0.8f); }
    if(st==LOSE){ hudRect(o,0,H*0.36f,W,sc*30,0,0,0); hudText(o,W*0.5f-textW("GAME OVER",sc*2.5f)*0.5f,H*0.4f,sc*2.5f,"GAME OVER",1.f,0.2f,0.2f); if(stT>1.5f)hudText(o,W*0.5f-textW("X: MENU",sc)*0.5f,H*0.4f+sc*25,sc,"X: MENU",0.8f,0.8f,0.8f); }
    if(st==MENU&&showFps){ snprintf(b,160,"FPS %d",(int)(fps+0.5f)); hudText(o,W-16-textW(b,sc),12,sc,b,0.4f,1.f,0.4f); } }
};
} // namespace ls
