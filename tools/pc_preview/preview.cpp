// 电脑端预览: 模拟 150 秒, 检查局部刷新 = 整屏刷新; 保存潜水员各阶段画面 (龙虾在左边的情况)
#include <stdio.h>
#include <chrono>
#include "../../CyberFishTank/app.h"
static uint16_t fbD[SCR_W*SCR_H], fbR[SCR_W*SCR_H], scr[SCR_W*SCR_H], bgA[SCR_W*SCR_H];
static void blit(int x,int y,int w,int h,const uint16_t*p){ for(int j=0;j<h;j++) memcpy(scr+(y+j)*SCR_W+x,p+j*w,w*2); }
static void save(const char* fn,const uint16_t*fb){ FILE*f=fopen(fn,"wb"); fprintf(f,"P6 %d %d 255\n",SCR_W,SCR_H);
 for(int i=0;i<SCR_W*SCR_H;i++){uint16_t p=fb[i]; unsigned char c[3]={(unsigned char)((p>>11)<<3|(p>>13)),(unsigned char)(((p>>5)&63)<<2|((p>>9)&3)),(unsigned char)((p&31)<<3|((p>>2)&7))}; fwrite(c,1,3,f);} fclose(f);}
static void pos(const char*k,float x,float y){ FILE*f=fopen("pos.txt","a"); fprintf(f,"%s %.0f %.0f\n",k,x,y); fclose(f); }
int main(){
  settingsDefault(g_set); g_bg=bgA; appInit();
  for(int i=0;i<MAX_ENT;i++) if(E[i].alive&&E[i].sp==SP_LOBSTER){ E[i].x=110; E[i].y=sandY(110); }   // 龙虾在左边
  const float dt=1/30.f; double tD=0; int frames=0, bad=0; bool sv[6]={0};
  auto frame=[&](){
    appRender(fbR,0,240,nullptr,true); appRender(fbR,240,480,nullptr,true);
    auto t0=std::chrono::steady_clock::now();
    appRender(fbD,0,240); appRender(fbD,240,480);
    tD+=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
    appFlush(fbD,blit); frames++;
    if(memcmp(scr,fbR,sizeof scr)) bad++;
  };
  appUpdate(0.0001f); frame();
  for(int i=1;i<=30*150;i++){
    float hx=0,hy=0; if(DV.st!=DV_IDLE) diverHand(hx,hy);
    if(!sv[0]&&DV.st==DV_JUMP&&DV.t>1.0f){ save("s_jump.ppm",scr); pos("jump",DV.x,DV.y); sv[0]=1; }
    if(!sv[1]&&DV.st==DV_DIVE&&DV.t>2.5f){ save("s_dive.ppm",scr); pos("dive",DV.x,DV.y); sv[1]=1; }
    if(!sv[2]&&DV.st==DV_DIVE&&DV.prey>=0){ float gx,gy; lobGrabPoint(E[DV.prey],gx,gy); if((gx-hx)*(gx-hx)+(gy-hy)*(gy-hy)<9*9){ save("s_reach.ppm",scr); pos("reach",gx,gy); sv[2]=1; } }
    if(!sv[3]&&DV.carry&&DV.st==DV_RISE&&DV.t<0.1f){ save("s_grab.ppm",scr); pos("grab",hx,hy); sv[3]=1; }
    if(!sv[4]&&DV.carry&&DV.st==DV_RISE&&DV.t>2.0f){ save("s_rise.ppm",scr); pos("rise",DV.x,DV.y); sv[4]=1; }
    if(!sv[5]&&DV.carry&&DV.st==DV_EXIT&&DV.t>1.0f){ save("s_exit.ppm",scr); pos("exit",DV.x,DV.y); sv[5]=1; }
    appUpdate(dt); frame();
  }
  printf("frames %d, 局部刷新不一致帧 %d, 渲染 %.2f ms/帧; 潜水员出场 %d, 抓走 %d\n",frames,bad,tD/frames*1000,g_diverTrips,g_lobstersTaken);
}
