// اختبار Last Shift على الكمبيوتر: منطق + هندسة + لقطات بمُرسِم برمجي (نفس المثلثات التي تذهب للـGPU)
#include <ctime>
#include "ls_core.h"
#include <cstdio>
using namespace ls;
static void raster(const std::vector<float>&tv,const float*vp,int W,int H,std::vector<uint8_t>&img,std::vector<float>&zb,int ox,int oy){
  for(size_t i=0;i+14<tv.size();i+=15){ float X[3],Y[3],Z[3],Wc[3]; bool ok=true; for(int k=0;k<3;k++){ const float*p=&tv[i+k*5]; float cx=vp[0]*p[0]+vp[4]*p[1]+vp[8]*p[2]+vp[12],cy=vp[1]*p[0]+vp[5]*p[1]+vp[9]*p[2]+vp[13],cz=vp[2]*p[0]+vp[6]*p[1]+vp[10]*p[2]+vp[14],cw=vp[3]*p[0]+vp[7]*p[1]+vp[11]*p[2]+vp[15]; if(cw<0.08f){ok=false;break;} X[k]=(cx/cw*0.5f+0.5f)*W; Y[k]=(1-(cy/cw*0.5f+0.5f))*H; Z[k]=cz/cw; Wc[k]=cw; } if(!ok)continue;
    float r,g,b; palRGB(tv[i+3],tv[i+4],r,g,b); int x0=std::max(0,(int)floorf(std::min(X[0],std::min(X[1],X[2])))),x1=std::min(W-1,(int)ceilf(std::max(X[0],std::max(X[1],X[2])))),y0=std::max(0,(int)floorf(std::min(Y[0],std::min(Y[1],Y[2])))),y1=std::min(H-1,(int)ceilf(std::max(Y[0],std::max(Y[1],Y[2]))));
    float d=(Y[1]-Y[2])*(X[0]-X[2])+(X[2]-X[1])*(Y[0]-Y[2]); if(fabsf(d)<1e-6f)continue;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){ float px=x+0.5f,py=y+0.5f; float a=((Y[1]-Y[2])*(px-X[2])+(X[2]-X[1])*(py-Y[2]))/d,bb=((Y[2]-Y[0])*(px-X[2])+(X[0]-X[2])*(py-Y[2]))/d,c=1-a-bb; if(a<0||bb<0||c<0)continue; float z=a*Z[0]+bb*Z[1]+c*Z[2]; size_t zi=(size_t)y*W+x; if(z>=zb[zi])continue; zb[zi]=z; uint8_t*q=&img[(zi)*3]; q[0]=(uint8_t)(r*255);q[1]=(uint8_t)(g*255);q[2]=(uint8_t)(b*255); } } }
static void ppm(const char*f,const std::vector<uint8_t>&img,int W,int H){ FILE*fp=fopen(f,"wb"); fprintf(fp,"P6\n%d %d\n255\n",W,H); fwrite(img.data(),1,img.size(),fp); fclose(fp); }
static void renderScreen(World&w,int W,int H,std::vector<uint8_t>&img){ img.assign((size_t)W*H*3,0); int nv=w.numViews(); w.prepareFrame();
  for(int v=0;v<nv;v++){ int vh=nv==2?H/2:H,oy=nv==2?(v==0?0:H/2):0; std::vector<uint8_t> sub((size_t)W*vh*3,10); std::vector<float> zb((size_t)W*vh,2.f),tv,hud; float vp[16]; float fov=nv==2?0.70f:1.05f; w.buildView(v,(float)W/vh,fov,tv,vp); raster(tv,vp,W,vh,sub,zb,0,0);
    // HUD (إسقاط مباشر بالبكسل)
    w.buildHud(v,(float)W,(float)vh,hud); for(size_t i=0;i+14<hud.size();i+=15){ float r,g,b; palRGB(hud[i+3],hud[i+4],r,g,b); float x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(int k=0;k<3;k++){ x0=std::min(x0,hud[i+k*5]);x1=std::max(x1,hud[i+k*5]);y0=std::min(y0,hud[i+k*5+1]);y1=std::max(y1,hud[i+k*5+1]); } for(int y=std::max(0,(int)y0);y<std::min(vh,(int)ceilf(y1));y++)for(int x=std::max(0,(int)x0);x<std::min(W,(int)ceilf(x1));x++){ uint8_t*q=&sub[((size_t)y*W+x)*3]; q[0]=(uint8_t)(r*255);q[1]=(uint8_t)(g*255);q[2]=(uint8_t)(b*255);} }
    memcpy(&img[(size_t)oy*W*3],sub.data(),sub.size()); }
  std::vector<float> sc; w.buildScreen((float)W,(float)H,sc); for(size_t i=0;i+14<sc.size();i+=15){ float r,g,b; palRGB(sc[i+3],sc[i+4],r,g,b); float x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(int k=0;k<3;k++){ x0=std::min(x0,sc[i+k*5]);x1=std::max(x1,sc[i+k*5]);y0=std::min(y0,sc[i+k*5+1]);y1=std::max(y1,sc[i+k*5+1]); } for(int y=std::max(0,(int)y0);y<std::min(H,(int)ceilf(y1));y++)for(int x=std::max(0,(int)x0);x<std::min(W,(int)ceilf(x1));x++){ uint8_t*q=&img[((size_t)y*W+x)*3]; q[0]=(uint8_t)(r*255);q[1]=(uint8_t)(g*255);q[2]=(uint8_t)(b*255);} } }
// روبوت: يمشي عبر العقد إلى هدف
static bool walk(World&w,int pi,float gx,float gz,float dt,PInput&in){ Player&p=w.pl[pi]; float tx,tz; w.nextWaypoint(p.x,p.z,gx,gz,tx,tz); p.yaw=atan2f(tx-p.x,tz-p.z); in.my=1; in.mx=0; return sqf(gx-p.x)+sqf(gz-p.z)<1.2f; }
int main(int argc,char**argv){ int fails=0; auto CHECK=[&](bool c,const char*m){ printf("%s %s\n",c?"OK  ":"FAIL",m); if(!c)fails++; };
  World w; w.init(); printf("tiles %zu solids %zu nodes %zu\n",w.tiles.size(),w.solid.size(),w.nodeX.size());
  CHECK(w.tiles.size()>2000&&w.tiles.size()<20000,"tile count sane");
  for(const Tile&q:w.tiles){ if(!(std::isfinite(q.cx)&&std::isfinite(q.r))){ CHECK(false,"finite tile"); break; } }
  // 1) روبوت يكمل اللعبة بدون وحش
  w.startGame(1); w.monsterOn=false; PInput in[2]; float tt=0; int step=0; bool done=false; float tgx=0,tgz=0;
  for(;tt<400&&w.st==PLAY;tt+=1/60.f){ Player&p=w.pl[0]; in[0]=PInput(); bool arrived;
    if(w.power){ tgx=29.f;tgz=0; arrived=walk(w,0,tgx,tgz,1/60.f,in[0]); }
    else if(p.fuses>0){ tgx=0;tgz=-12.6f; arrived=walk(w,0,tgx,tgz,1/60.f,in[0]); if(arrived)in[0].use=true; }
    else { int k=-1; for(int i=0;i<3;i++)if(!w.fuseTaken[i]){k=i;break;} tgx=w.fuseX[k];tgz=w.fuseZ[k]; // اذهب إلى نقطة قرب الخزانة
      float ax=tgx+0.9f,az=tgz>0?tgz-0.4f:tgz+1.4f; (void)ax; arrived=walk(w,0,tgx+1.2f,tgz>0?tgz-1.f:tgz+1.f,1/60.f,in[0]); if(arrived||sqf(p.x-tgx)+sqf(p.z-tgz)<2.2f)in[0].use=true; }
    w.update(1/60.f,in); }
  printf("   bot at %.1f %.1f fuses %d target %.1f %.1f\n",w.pl[0].x,w.pl[0].z,w.pl[0].fuses,tgx,tgz);
  CHECK(w.st==WIN,"bot completes game (3 fuses, panel, exit) without monster"); printf("   finished at %.1f s fusesIn=%d\n",tt,w.fusesIn);
  // 2) الوحش يمسك لاعباً ساكناً
  w.startGame(2); for(tt=0;tt<240&&w.st==PLAY;tt+=1/60.f){ in[0]=PInput();in[1]=PInput(); w.update(1/60.f,in); } printf("   m %.1f %.1f state %d goal %d wait %.1f pl %.1f down %d/%d\n",w.mx,w.mz,w.mState,w.patrolGoal,w.waitT,w.pl[0].x,(int)w.pl[0].down,(int)w.pl[1].down); CHECK(w.st==LOSE,"monster finds idle players (lose)"); printf("   lose at %.1f s\n",tt);
  // 3) الوحش لا يعلق: يتجوّل 10 دقائق ويزور غرفاً مختلفة (لاعب بعيد لا يُرى)
  w.startGame(1); w.pl[0].x=100.f; w.pl[0].z=100.f; w.pl[0].down=false; bool rooms[10]={0}; for(tt=0;tt<900;tt+=1/60.f){ in[0]=PInput(); w.pl[0].x=100.f; w.pl[0].z=100.f; w.pl[0].down=false; w.st=PLAY; w.update(1/60.f,in); w.pl[0].x=100; if(w.st!=PLAY)break; int z=World::zoneAt(w.mx,w.mz); if(z>=1&&z<=10)rooms[z-1]=true; } int vis=0; for(int i=0;i<10;i++)vis+=rooms[i]; printf("   patrol visited %d/10 rooms\n",vis); CHECK(vis>=5,"monster patrols many rooms (not stuck)");
  // 4) اختبار الفريمات (منطقي)
  w.toMenu(); w.menuSel=2; in[0]=PInput(); in[0].ok=true; w.update(0.016f,in); CHECK(w.st==FPSTEST,"fps test starts"); in[0]=PInput(); for(int i=0;i<1300;i++)w.update(0.016f,in); CHECK(w.st==MENU&&w.reportReady,"fps test finishes with report"); printf("   %s\n",w.report.c_str());
  // 5) لقطات
  w.startGame(2); w.monsterOn=true; w.mx=-14; w.mz=0; w.pl[0].x=-24;w.pl[0].z=0;w.pl[0].yaw=PI*0.5f; w.pl[1].x=-12;w.pl[1].z=-8;w.pl[1].yaw=PI*0.2f; w.showFps=true; w.fps=60;
  std::vector<uint8_t> img; renderScreen(w,1280,720,img); ppm("/tmp/ls_split.ppm",img,1280,720); printf("tris view1 %d tiles %d\n",w.nTrisLast,w.nTilesLast);
  w.startGame(1); w.pl[0].x=-26;w.pl[0].z=0;w.pl[0].yaw=PI*0.5f; w.mx=-14;w.mz=0; renderScreen(w,1280,720,img); ppm("/tmp/ls_solo.ppm",img,1280,720);
  w.toMenu(); renderScreen(w,1280,720,img); ppm("/tmp/ls_menu.ppm",img,1280,720);
  w.startGame(1); w.pl[0].x=-24;w.pl[0].z=-7;w.pl[0].yaw=PI; w.pl[0].pitch=-0.2f; w.monsterOn=false; renderScreen(w,1280,720,img); ppm("/tmp/ls_room.ppm",img,1280,720);
  // قياس زمن توليد المثلثات
  { std::vector<float> tv; float vp[16]; w.prepareFrame(); clock_t c=clock(); for(int i=0;i<200;i++){ tv.clear(); w.buildView(0,2.f,0.8f,tv,vp);} printf("buildView avg %.3f ms, tris %zu\n",(double)(clock()-c)/CLOCKS_PER_SEC*1000/200,tv.size()/15); }
  printf("%s\n",fails?"FAILED":"ALL OK"); return fails?1:0; }
