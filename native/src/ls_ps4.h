// Last Shift على PS4: يُضمَّن داخل main_ps4.cpp (يستعمل glInit/gpuInit/gpuDraw/gPal هناك). يُفعَّل بـ -DLS_BUILD
// الرسم كله على الـGPU: المشهد مثلثات ملوّنة (نسيج لوحة) + HUD مثلثات؛ لا نسيج واجهة من المعالج. العرض المنقسم: فوق/تحت.
#include "ls_core.h"
#include "ls_audio.h"
static LsMixer gLsMix;
static void* lsAudioThread(void*){ wzlog("ls audio: thread start"); int am=sceSysmoduleLoadModuleInternal((decltype(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE))0x80000001); wzlog("ls audio: module 0x%x",(unsigned)am); int ai=sceAudioOutInit(); wzlog("ls audio: init 0x%x",(unsigned)ai); int h=sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM,ORBIS_AUDIO_OUT_PORT_TYPE_MAIN,0,256,48000,ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO); wzlog("ls audio: open %d",h); if(h<=0)return NULL; static int16_t buf[256*2]; for(;;){ gLsMix.mix(buf,256); sceAudioOutOutput(h,buf); } return NULL; }
#if !WZ_GPU
#error LS_BUILD needs WZ_VARIANT>=4
#endif
static void lsUseScene();
static void lsOrtho(float W,float H,float*o){ float m[16]={2.f/W,0,0,0, 0,-2.f/H,0,0, 0,0,-1,0, -1,1,0,1}; memcpy(o,m,sizeof m); }
static void lsBeginView(int vx,int vy,int vw,int vh){ glViewport(vx,vy,vw,vh); glEnable(GL_SCISSOR_TEST); glScissor(vx,vy,vw,vh); glDepthMask(GL_TRUE); glClearColor(0.01f,0.01f,0.02f,1.f); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); }
static void lsDrawHud(const std::vector<float>&h,float W,float H){ if(h.empty())return; lsUseScene(); float vp[16]; lsOrtho(W,H,vp); glDisable(GL_DEPTH_TEST); gpuDraw(h,vp); if(gDepthBits>0)glEnable(GL_DEPTH_TEST); }
static GLuint gLsTxt=0,gLsDim=0,gLsMat[6]={0,0,0,0,0,0};
static void lsInitMats(){ if(gDepthBits<=0)return; static std::vector<uint8_t> px; for(int i=0;i<6;i++){ int sz; ls::ltexDecode(i,px,sz); glGenTextures(1,&gLsMat[i]); glBindTexture(GL_TEXTURE_2D,gLsMat[i]); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,sz,sz,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data()); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT); } wzlog("ls: mats err=0x%x",(unsigned)glGetError()); }
static void lsInitTex(){ static std::vector<uint8_t> rgba; ls::ltDecode(rgba); glPixelStorei(GL_UNPACK_ALIGNMENT,1); glGenTextures(1,&gLsTxt); glBindTexture(GL_TEXTURE_2D,gLsTxt); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,LT_W,LT_H,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  static const uint8_t dim[4*4]={0,0,0,150, 0,0,0,150, 0,0,0,150, 0,0,0,150}; glGenTextures(1,&gLsDim); glBindTexture(GL_TEXTURE_2D,gLsDim); glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,dim);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  wzlog("ls: text atlas %dx%d err=0x%x",(int)LT_W,(int)LT_H,(unsigned)glGetError()); }
static void lsUseScene(){ for(int i=0;i<8;i++)glDisableVertexAttribArray(i); glDisable(GL_BLEND); glUseProgram(gpPg); glActiveTexture(GL_TEXTURE0); if(gpSam>=0)glUniform1i(gpSam,0); glEnableVertexAttribArray(gpaP); glEnableVertexAttribArray(gpaT); glBindTexture(GL_TEXTURE_2D,gpPal); }
// مستطيلات منسوجة (x,y,u,v) بالبكسل مع مزج شفاف — بنفس شيدر texmap المستعمل في glPresent
static void lsDrawQuads(GLuint tex,const std::vector<float>&q,float W,float H){ if(q.empty())return; for(int i=0;i<8;i++)glDisableVertexAttribArray(i);
  GLfloat id[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; GLfloat pr[16]={2.f/W,0,0,0, 0,-2.f/H,0,0, 0,0,-1,0, -1,1,0,1};
  glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA); glUseProgram(gProg); glUniform1f(uOp,1.f); glUniformMatrix4fv(uMV,1,GL_FALSE,id); glUniformMatrix4fv(uPR,1,GL_FALSE,pr); glUniformMatrix4fv(uTS,1,GL_FALSE,id);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,tex); glUniform1i(uSam,0); glEnableVertexAttribArray(aV);
  size_t nv=q.size()/4; for(size_t o=0;o<nv;o+=60000){ size_t c=std::min<size_t>(60000,nv-o); c-=c%3; if(!c)break; glVertexAttribPointer(aV,4,GL_FLOAT,GL_FALSE,16,&q[o*4]); glDrawArrays(GL_TRIANGLES,0,(GLsizei)c); }
  glDisableVertexAttribArray(aV); glDisable(GL_BLEND); lsUseScene(); }
static void lsDrawUi(const ls::World::Ui&u,float W,float H){ lsDrawQuads(gLsDim,u.dim,W,H); lsDrawHud(u.tris,W,H); lsDrawQuads(gLsTxt,u.txt,W,H); }
static void lsRender(ls::World&w){
  glDisable(GL_CULL_FACE); lsUseScene(); if(gDepthBits>0){ glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); } else glDisable(GL_DEPTH_TEST);
  w.sortBack=(gDepthBits==0); w.prepareFrame(); const int nv=w.numViews(); static ls::World::Scene sc; static ls::World::Ui ui;
  for(int v=0;v<nv;v++){ int vh=nv==2?OUT_H/2:OUT_H; int vy=nv==2?(v==0?OUT_H/2:0):0; lsBeginView(0,vy,OUT_W,vh);
    sc.clear(); float vp[16]; float fov=nv==2?0.72f:1.05f; w.buildView(v,(float)OUT_W/vh,fov,sc,vp); if(gDepthBits>0)glEnable(GL_DEPTH_TEST);
    if(gDepthBits>0){ for(int m=0;m<6;m++){ if(sc.mat[m].empty())continue; glBindTexture(GL_TEXTURE_2D,gLsMat[m]); gpuDraw(sc.mat[m],vp); } }
    glBindTexture(GL_TEXTURE_2D,gpPal); gpuDraw(sc.plain,vp);
    if(gDepthBits>0&&!sc.light.empty()){ glEnable(GL_BLEND); glBlendFunc(GL_DST_COLOR,GL_ZERO); glDepthMask(GL_FALSE); gpuDraw(sc.light,vp); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
    ui.tris.clear(); ui.dim.clear(); ui.txt.clear(); w.buildHud(v,(float)OUT_W,(float)vh,ui); lsDrawUi(ui,(float)OUT_W,(float)vh); }
  glViewport(0,0,OUT_W,OUT_H); glScissor(0,0,OUT_W,OUT_H);
  if(nv==2){ ui.tris.clear(); ui.dim.clear(); ui.txt.clear(); ls::hudRect(ui.tris,0,OUT_H/2-3,OUT_W,6,0,0,0); lsDrawHud(ui.tris,(float)OUT_W,(float)OUT_H); }
  ui.tris.clear(); ui.dim.clear(); ui.txt.clear(); w.buildScreen((float)OUT_W,(float)OUT_H,ui); lsDrawUi(ui,(float)OUT_W,(float)OUT_H);
  for(int i=0;i<8;i++)glDisableVertexAttribArray(i); glDisable(GL_SCISSOR_TEST);
  eglSwapBuffers(gD,gS); }
static void lsReadPad(int h,OrbisPadData&d,uint32_t&prev,ls::PInput&in,bool&conn){
  memset(&d,0,sizeof d); conn=false; if(h<0)return; int rr=scePadReadState(h,&d); if(rr!=0)return; conn=d.connected!=0; uint32_t bt=d.buttons,edge=bt&~prev; prev=bt;
  auto stk=[&](float x,float y,float&ox,float&oy){ float m=sqrtf(x*x+y*y); const float D=0.18f; if(m<D){ox=oy=0;return;} float k=(m-D)/(1-D); if(k>1)k=1; ox=x/m*k; oy=y/m*k; };
  float lx,ly,rx,ry; stk(stickN(d.leftStick.x),-stickN(d.leftStick.y),lx,ly); stk(stickN(d.rightStick.x),-stickN(d.rightStick.y),rx,ry);
  in.mx=lx; in.my=ly; float rm=sqrtf(rx*rx+ry*ry); float cv=rm*rm*1.9f+rm*0.45f; float rk=rm>0.001f?cv/rm:0; in.lx=rx*rk; in.ly=ry*rk*0.8f;
  in.sprint=(bt&ORBIS_PAD_BUTTON_L3)||(bt&ORBIS_PAD_BUTTON_L1); in.use=(edge&ORBIS_PAD_BUTTON_CROSS)!=0; in.flash=(edge&ORBIS_PAD_BUTTON_SQUARE)!=0||(edge&ORBIS_PAD_BUTTON_R2)!=0;
  in.pause=(edge&0x8u)!=0; in.fps=(edge&ORBIS_PAD_BUTTON_TRIANGLE)!=0; in.up=(edge&ORBIS_PAD_BUTTON_UP)!=0; in.down=(edge&ORBIS_PAD_BUTTON_DOWN)!=0; in.ok=(edge&ORBIS_PAD_BUTTON_CROSS)!=0; in.back=(edge&ORBIS_PAD_BUTTON_CIRCLE)!=0; }
static void lsEntry(){
  wzlog("== Last Shift PS4 build %d ==",(int)BUILD_ID);
  OrbisUserServiceInitializeParams up; up.priority=ORBIS_KERNEL_PRIO_FIFO_LOWEST; int m1=sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE); int m2=sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD); wzlog("ls: modules 0x%x 0x%x",(unsigned)m1,(unsigned)m2);
  int u=sceUserServiceInitialize(&up); int uid=0; int g1=sceUserServiceGetInitialUser(&uid); wzlog("ls: user init 0x%x initial 0x%x uid %d",(unsigned)u,(unsigned)g1,uid);
  int p=scePadInit(); padH=scePadOpen(uid,0,0,NULL); wzlog("ls: pad init 0x%x open %d",(unsigned)p,padH);
  if(!gpuInit()){ wzlog("ls: gpuInit FAILED"); for(;;)sceKernelUsleep(100000); }
  lsInitTex(); lsInitMats(); { pthread_t at; int pr=pthread_create(&at,NULL,lsAudioThread,NULL); wzlog("ls audio thread create %d",pr); } static ls::World w; w.init(); w.toMenu(); wzlog("ls: world ready tiles %d",(int)w.tiles.size());
  static OrbisPadData d0,d1; uint32_t prev0=0,prev1=0; int padH2=-1; uint64_t last=sceKernelGetProcessTime(); float fpsT=0; int fpsN=0; int frame=0; bool wasTest=false;
  for(;;){ frame++; uint64_t now=sceKernelGetProcessTime(); float dt=(now-last)/1e6f; last=now; if(dt<=0)dt=0.001f; if(dt>0.1f)dt=0.1f;
    fpsT+=dt; fpsN++; if(fpsT>=0.5f){ w.fps=fpsN/fpsT; fpsT=0; fpsN=0; }
    ls::PInput in[2]; bool c0=false,c1=false; if(padH<0)padH=scePadOpen(uid,0,0,NULL); lsReadPad(padH,d0,prev0,in[0],c0);
    if(w.st==ls::PLAY&&w.nPlayers==2||w.st==ls::MENU){ if(padH2<0&&frame%60==1){ OrbisUserServiceLoginUserIdList ul; memset(&ul,0xFF,sizeof ul); if(sceUserServiceGetLoginUserIdList(&ul)==0)for(int k=0;k<4&&padH2<0;k++){ if(ul.userId[k]!=-1&&ul.userId[k]!=uid){ int h=scePadOpen(ul.userId[k],0,0,NULL); wzlog("ls: pad2 user %d -> %d",(int)ul.userId[k],h); if(h>=0)padH2=h; } }
        if(padH2<0){ int h=scePadOpen(uid,0,1,NULL); wzlog("ls: pad2 same user idx1 -> %d",h); if(h>=0)padH2=h; } }
      if(padH2>=0){ lsReadPad(padH2,d1,prev1,in[1],c1); if(!c1&&frame%120==0){ /* اليد انقطعت */ } } }
    in[1].ok=in[1].up=in[1].down=in[1].back=in[1].pause=in[1].fps=false; if(w.st==ls::PLAY){ in[0].up=in[0].down=false; }
    w.update(dt,in); for(auto&e:w.sfxq)gLsMix.push(e.snd,e.vol,e.pitch,e.pan); w.sfxq.clear(); gLsMix.loops(w.lpAmb,w.lpChase,w.lpBreath,w.lpBreathPan);
    if(wasTest&&w.reportReady&&w.st==ls::MENU){ FILE*fp=fopen("/data/ls_fps.txt","a"); if(fp){ fprintf(fp,"build %d: %s\n",(int)BUILD_ID,w.report.c_str()); fclose(fp); } wzlog("ls: fps test: %s",w.report.c_str()); wasTest=false; w.reportReady=true; }
    if(w.st==ls::FPSTEST)wasTest=true;
    lsRender(w);
    if(frame<=3||frame%600==0)wzlog("ls: frame %d fps %.1f tris %d state %d",frame,w.fps,w.nTrisLast,(int)w.st);
    if(w.st!=ls::FPSTEST){ uint32_t el=(uint32_t)((sceKernelGetProcessTime()-now)/1000); if(el<16)sceKernelUsleep((16-el)*1000); } // سقف 60 إلا في اختبار الفريمات (بلا سقف)
  } }
