// اختبار Last Shift على الكمبيوتر: منطق + هندسة + لقطات بمُرسِم برمجي (نفس المثلثات التي تذهب للـGPU)
#include <ctime>
#include "ls_core.h"
#include "ls_audio.h"
#include <cstdio>
using namespace ls;
static std::vector<uint8_t> MATX[12]; static int MATS[12];
static void raster(const std::vector<float>&tv,const float*vp,int W,int H,std::vector<uint8_t>&img,std::vector<float>&zb,int ox,int oy,int mat=-1,int mode=0){
  for(size_t i=0;i+14<tv.size();i+=15){ float X[3],Y[3],Z[3],Wc[3]; bool ok=true; for(int k=0;k<3;k++){ const float*p=&tv[i+k*5]; float cx=vp[0]*p[0]+vp[4]*p[1]+vp[8]*p[2]+vp[12],cy=vp[1]*p[0]+vp[5]*p[1]+vp[9]*p[2]+vp[13],cz=vp[2]*p[0]+vp[6]*p[1]+vp[10]*p[2]+vp[14],cw=vp[3]*p[0]+vp[7]*p[1]+vp[11]*p[2]+vp[15]; if(cw<0.08f){ok=false;break;} X[k]=(cx/cw*0.5f+0.5f)*W; Y[k]=(1-(cy/cw*0.5f+0.5f))*H; Z[k]=cz/cw; Wc[k]=cw; } if(!ok)continue;
    float r,g,b; if(mat<0)palRGB(tv[i+3],tv[i+4],r,g,b); else r=g=b=0; int x0=std::max(0,(int)floorf(std::min(X[0],std::min(X[1],X[2])))),x1=std::min(W-1,(int)ceilf(std::max(X[0],std::max(X[1],X[2])))),y0=std::max(0,(int)floorf(std::min(Y[0],std::min(Y[1],Y[2])))),y1=std::min(H-1,(int)ceilf(std::max(Y[0],std::max(Y[1],Y[2]))));
    float d=(Y[1]-Y[2])*(X[0]-X[2])+(X[2]-X[1])*(Y[0]-Y[2]); if(fabsf(d)<1e-6f)continue;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){ float px=x+0.5f,py=y+0.5f; float a=((Y[1]-Y[2])*(px-X[2])+(X[2]-X[1])*(py-Y[2]))/d,bb=((Y[2]-Y[0])*(px-X[2])+(X[0]-X[2])*(py-Y[2]))/d,c=1-a-bb; if(a<0||bb<0||c<0)continue; float z=a*Z[0]+bb*Z[1]+c*Z[2]; size_t zi=(size_t)y*W+x; uint8_t*q=&img[(zi)*3]; if(mode==1){ if(z>zb[zi]+1e-6f)continue; float lr,lg,lb; palRGB(tv[i+3],tv[i+4],lr,lg,lb); q[0]=(uint8_t)(q[0]*lr);q[1]=(uint8_t)(q[1]*lg);q[2]=(uint8_t)(q[2]*lb); continue; } if(z>=zb[zi])continue; zb[zi]=z; if(mat>=0){ float iw0=a/Wc[0],iw1=bb/Wc[1],iw2=c/Wc[2],is=iw0+iw1+iw2; float u=(tv[i+3]*iw0+tv[i+8]*iw1+tv[i+13]*iw2)/is,v=(tv[i+4]*iw0+tv[i+9]*iw1+tv[i+14]*iw2)/is; int sz=MATS[mat]; u-=floorf(u); v-=floorf(v); int tx=std::min(sz-1,(int)(u*sz)),ty=std::min(sz-1,(int)(v*sz)); const uint8_t*p=&MATX[mat][((size_t)ty*sz+tx)*4]; r=p[0]/255.f;g=p[1]/255.f;b=p[2]/255.f; } q[0]=(uint8_t)(r*255);q[1]=(uint8_t)(g*255);q[2]=(uint8_t)(b*255); } } }
static void ppm(const char*f,const std::vector<uint8_t>&img,int W,int H){ FILE*fp=fopen(f,"wb"); fprintf(fp,"P6\n%d %d\n255\n",W,H); fwrite(img.data(),1,img.size(),fp); fclose(fp); }
static std::vector<uint8_t> ATLAS;
static void drawUi(const World::Ui&u,std::vector<uint8_t>&img,int W,int H,int ox,int oy,int vw,int vh){
  auto fill=[&](const std::vector<float>&v,int mode){ for(size_t i=0;i+23<v.size();i+=24){ // quad = 6 رؤوس × 4
      float x0=v[i],y0=v[i+1],x1=v[i+4],y1=v[i+9]; float u0=v[i+2],v0=v[i+3],u1=v[i+6],v1=v[i+11]; for(int y=std::max(0,(int)y0);y<std::min(vh,(int)ceilf(y1));y++)for(int x=std::max(0,(int)x0);x<std::min(vw,(int)ceilf(x1));x++){ uint8_t*q=&img[((size_t)(y+oy)*W+x+ox)*3]; if(mode==0){ for(int c=0;c<3;c++)q[c]=(uint8_t)(q[c]*0.4f); } else { float fu=u0+(u1-u0)*((x+0.5f-x0)/(x1-x0)),fv=v0+(v1-v0)*((y+0.5f-y0)/(y1-y0)); int tx=(int)(fu*LT_W),ty=(int)(fv*LT_H); if(tx<0||ty<0||tx>=LT_W||ty>=LT_H)continue; const uint8_t*p=&ATLAS[((size_t)ty*LT_W+tx)*4]; for(int c=0;c<3;c++)q[c]=(uint8_t)(p[c]+q[c]*(255-p[3])/255); } } } };
  fill(u.dim,0); fill(u.txt,1); }
static void drawTris(const std::vector<float>&hud,std::vector<uint8_t>&img,int W,int H,int ox,int oy,int vw,int vh){ for(size_t i=0;i+14<hud.size();i+=15){ float r,g,b; palRGB(hud[i+3],hud[i+4],r,g,b); float x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(int k=0;k<3;k++){ x0=std::min(x0,hud[i+k*5]);x1=std::max(x1,hud[i+k*5]);y0=std::min(y0,hud[i+k*5+1]);y1=std::max(y1,hud[i+k*5+1]); } for(int y=std::max(0,(int)y0);y<std::min(vh,(int)ceilf(y1));y++)for(int x=std::max(0,(int)x0);x<std::min(vw,(int)ceilf(x1));x++){ uint8_t*q=&img[((size_t)(y+oy)*W+x+ox)*3]; q[0]=(uint8_t)(r*255);q[1]=(uint8_t)(g*255);q[2]=(uint8_t)(b*255);} } }
static void renderScreen(World&w,int W,int H,std::vector<uint8_t>&img){ if(ATLAS.empty())ltDecode(ATLAS); img.assign((size_t)W*H*3,0); int nv=w.numViews(); w.prepareFrame();
  for(int v=0;v<nv;v++){ int vh=nv==2?H/2:H,oy=nv==2?(v==0?0:H/2):0; std::vector<uint8_t> sub((size_t)W*vh*3,10); std::vector<float> zb((size_t)W*vh,2.f); World::Scene sc; World::Ui ui; float vp[16]; float fov=nv==2?0.70f:1.05f; if(MATX[0].empty())for(int k=0;k<12;k++)ltexDecode(k,MATX[k],MATS[k]); w.buildView(v,(float)W/vh,fov,sc,vp); for(int k=0;k<12;k++)if(!sc.mat[k].empty())raster(sc.mat[k],vp,W,vh,sub,zb,0,0,k); raster(sc.plain,vp,W,vh,sub,zb,0,0); raster(sc.light,vp,W,vh,sub,zb,0,0,-1,1);
    memcpy(&img[(size_t)oy*W*3],sub.data(),sub.size()); w.buildHud(v,(float)W,(float)vh,ui); drawTris(ui.tris,img,W,H,0,oy,W,vh); drawUi(ui,img,W,H,0,oy,W,vh); }
  World::Ui sc; w.buildScreen((float)W,(float)H,sc); drawUi(sc,img,W,H,0,0,W,H); drawTris(sc.tris,img,W,H,0,0,W,H); }
// روبوت: يمشي بالمسار (A*) نحو هدف ويفتح الأبواب في طريقه
static int botFrame=0;
static bool walk(World&w,int pi,float gx,float gz,int gL,PInput&in,float arrive=1.2f){ Player&p=w.pl[pi]; float tx,tz; w.nextWaypoint(p.x,p.z,w.feet[pi],gx,gz,gL,tx,tz); p.yaw=atan2f(tx-p.x,tz-p.z); in.my=1; in.mx=0;
  int d=w.doorNear(p.x+sinf(p.yaw)*0.7f,p.z+cosf(p.yaw)*0.7f,w.feet[pi],1.3f); if(d>=0&&!w.doors[d].open&&!w.doors[d].locked)in.use=true; return sqf(gx-p.x)+sqf(gz-p.z)<arrive; }
int main(int argc,char**argv){ int fails=0; auto CHECK=[&](bool c,const char*m){ printf("%s %s\n",c?"OK  ":"FAIL",m); if(!c)fails++; };
  clock_t c0=clock(); World w; w.init(); printf("init %.2f s  tiles %zu boxes %zu doors %zu lamps %zu\n",(double)(clock()-c0)/CLOCKS_PER_SEC,w.tiles.size(),w.boxes.size(),w.doors.size(),w.lamps.size());
  CHECK(w.tiles.size()>2000&&w.tiles.size()<60000,"tile count sane");
  int nw=0; for(auto v:w.walk)nw+=v; printf("walkable cells %d\n",nw); CHECK(nw>1500,"nav grid has walkable cells"); CHECK(w.stairLo>=0&&w.stairHi>=0&&w.stairLo/(w.NX*w.NZ)==0&&w.stairHi/(w.NX*w.NZ)==1,"stairs link both floors");
  { std::vector<float> px,pz; bool ok=w.astar(0,6.6f,0,0,-24,1,px,pz); CHECK(ok&&px.size()>10,"A* finds a route ground->first floor via the stairs"); printf("   route %zu cells\n",px.size()); }
  // صعود السلالم على الأقدام
  w.startGame(1); w.monsterOn=false; PInput in[2]; { bool up=false; for(int i=0;i<60*60&&!up;i++){ in[0]=PInput(); botFrame++; Player&p=w.pl[0]; walk(w,0,0,-22.f,1,in[0]); w.update(1/60.f,in); if(w.feet[0]>3.3f)up=true; } CHECK(up,"player climbs the ramp to the first floor on foot"); printf("   feet %.2f at %.1f %.1f\n",w.feet[0],w.pl[0].x,w.pl[0].z); }
  // 1) روبوت يكمل اللعبة بدون وحش
  w.startGame(1); w.monsterOn=false; float tt=0; for(;tt<900&&w.st==PLAY;tt+=1/60.f){ Player&p=w.pl[0]; in[0]=PInput(); bool arrived;
    if(w.power){ walk(w,0,0,-31.4f,0,in[0]); }
    else if(p.fuses>0){ arrived=walk(w,0,0,-28.2f,0,in[0],1.0f); if(sqf(w.panelX-p.x)+sqf(w.panelZ-p.z)<3.f)in[0].use=true; }
    else { int k=-1; for(int i=0;i<3;i++)if(!w.fuseTaken[i]){k=i;break;} walk(w,0,w.fusePos[k].x,w.fusePos[k].z,0,in[0],0.5f); if(sqf(p.x-w.fusePos[k].x)+sqf(p.z-w.fusePos[k].z)<2.5f&&w.feet[0]<1.f)in[0].use=true; }
    w.update(1/60.f,in); }
  printf("   bot at %.1f %.1f fuses %d in panel %d power %d\n",w.pl[0].x,w.pl[0].z,w.pl[0].fuses,w.fusesIn,(int)w.power); CHECK(w.st==WIN,"bot completes the game (3 fuses, panel, doors, exit) without the monster"); printf("   finished at %.1f s\n",tt);
  // 2) الوحش يمسك لاعبين ساكنين
  w.startGame(2); for(tt=0;tt<420&&w.st==PLAY;tt+=1/60.f){ in[0]=PInput();in[1]=PInput(); w.update(1/60.f,in); } CHECK(w.st==LOSE,"monster finds idle players (lose)"); printf("   lose at %.1f s  monster %.1f %.1f\n",tt,w.mx,w.mz);
  // 3) دوريات: يزور مواقع كثيرة في الطابقين ولا يعلق
  w.startGame(1); w.pl[0].x=100; w.pl[0].z=100; bool seenGoal[18]={0}; bool upper=false,lower=false; float lastMove=0; float px0=w.mx,pz0=w.mz; float stuckMax=0,stuckT=0; for(tt=0;tt<900;tt+=1/60.f){ in[0]=PInput(); w.pl[0].x=100; w.pl[0].z=100; w.pl[0].down=false; w.st=PLAY; w.update(1/60.f,in); if(w.patrolGoal>=0)seenGoal[w.patrolGoal]=true; if(w.mfeet>3.f)upper=true; else lower=true; if(sqf(w.mx-px0)+sqf(w.mz-pz0)<0.0001f&&w.waitT<=0){ stuckT+=1/60.f; stuckMax=std::max(stuckMax,stuckT); if(stuckT>5.f&&stuckT<5.02f&&false)printf("   stuck at %.2f %.2f feet %.2f goal %d state %d path %zu/%zu\n",w.mx,w.mz,w.mfeet,w.patrolGoal,w.mState,w.pathI,w.pathX.size()); } else stuckT=0; px0=w.mx;pz0=w.mz; } int vis=0; for(int i=0;i<18;i++)vis+=seenGoal[i]; printf("   patrol goals %d/18, both floors %d/%d, longest stand-still %.1f s\n",vis,(int)lower,(int)upper,stuckMax); CHECK(vis>=12&&upper&&lower,"monster patrols many places on both floors"); CHECK(stuckMax<3.f,"monster never gets stuck");
  // 4) اختبار الفريمات
  w.toMenu(); w.menuSel=2; in[0]=PInput(); in[0].ok=true; w.update(0.016f,in); CHECK(w.st==FPSTEST,"fps test starts"); in[0]=PInput(); for(int i=0;i<1300;i++)w.update(0.016f,in); CHECK(w.st==MENU&&w.reportReady,"fps test finishes with report"); printf("   %s\n",w.report.c_str());
  // 5) لقطات
  std::vector<uint8_t> img;
  w.startGame(2); w.monsterOn=true; w.mx=0; w.mz=-2; w.mfeet=0; w.pl[0].x=0;w.pl[0].z=5;w.pl[0].yaw=PI; w.pl[1].x=0.5f;w.pl[1].z=-9;w.pl[1].yaw=PI; w.feet[1]=0; w.showFps=true; w.fps=60; renderScreen(w,1280,720,img); ppm("/tmp/ls_split.ppm",img,1280,720); printf("tris view1 %d tiles %d\n",w.nTrisLast,w.nTilesLast);
  w.startGame(1); w.monsterOn=false; w.pl[0].x=0;w.pl[0].z=6.6f;w.pl[0].yaw=PI; renderScreen(w,1280,720,img); ppm("/tmp/ls_solo.ppm",img,1280,720);
  w.startGame(1); w.monsterOn=false; w.pl[0].x=0;w.pl[0].z=-14;w.pl[0].yaw=PI; renderScreen(w,1280,720,img); ppm("/tmp/ls_hall.ppm",img,1280,720);
  w.startGame(1); w.monsterOn=false; w.pl[0].x=0;w.pl[0].z=-14;w.pl[0].yaw=PI*0.5f; w.feet[0]=UPY; w.pl[0].z=-14.f; renderScreen(w,1280,720,img); ppm("/tmp/ls_up.ppm",img,1280,720);
  w.startGame(1); w.monsterOn=false; w.pl[0].x=7.2f;w.pl[0].z=-7.f;w.pl[0].yaw=0; renderScreen(w,1280,720,img); ppm("/tmp/ls_stairs.ppm",img,1280,720);
  w.startGame(1); w.monsterOn=false; w.pl[0].x=-3.2f;w.pl[0].z=-11.f;w.pl[0].yaw=-PI*0.5f; renderScreen(w,1280,720,img); ppm("/tmp/ls_room2.ppm",img,1280,720);
  w.startGame(1); w.monsterOn=false; w.pl[0].x=-3.5f;w.pl[0].z=-26.f;w.pl[0].yaw=-PI*0.75f; renderScreen(w,1280,720,img); ppm("/tmp/ls_room3.ppm",img,1280,720);
  w.toMenu(); renderScreen(w,1280,720,img); ppm("/tmp/ls_menu.ppm",img,1280,720);
  { World::Scene tv; float vp[16]; w.startGame(2); w.prepareFrame(); clock_t c=clock(); for(int i=0;i<200;i++){ tv.clear(); w.buildView(0,2.f,0.8f,tv,vp);} printf("buildView avg %.3f ms, tris %d\n",(double)(clock()-c)/CLOCKS_PER_SEC*1000/200,w.nTrisLast); }
  { LsMixer mx; mx.loops(1,1,1,0); mx.push(SN_DOOR,1,1,0.5f); static int16_t b[2*2048]; double e=0; for(int i=0;i<50;i++){ mx.mix(b,2048); for(int k=0;k<4096;k++)e+=fabs((double)b[k]); } CHECK(e>1e5,"audio mixer produces sound"); }
  { World w2; w2.init(); w2.startGame(1); PInput in[2]; in[0].my=1; w2.sfxq.clear(); for(int i=0;i<200;i++)w2.update(1/60.f,in); CHECK(!w2.sfxq.empty(),"walking makes footstep sounds"); }
  printf("%s\n",fails?"FAILED":"ALL OK"); return fails?1:0; }
