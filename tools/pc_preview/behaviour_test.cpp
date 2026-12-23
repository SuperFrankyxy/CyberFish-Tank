// v1.4.4 行为测试: 入水边 / 整趟朝向不变 / 靠近时倾斜 / 一碰到就抓 / 救龙虾 / 惊吓范围
#include <stdio.h>
#include "../../CyberFishTank/app.h"
int main(){
  int trips=0, opposite=0, grabs=0, faceFlips=0, gaveUp=0, lobLeft=0, lobRight=0;
  float maxGrab=0, maxNearTilt=0, maxTilt=0, maxJump=0;
  for(int run=0; run<40; run++){
    g_rng=0xA11CEu+run*7919u; settingsDefault(g_set); worldInit();
    // 让龙虾分布在左边或右边
    for(int i=0;i<MAX_ENT;i++) if(E[i].alive&&E[i].sp==SP_LOBSTER){ E[i].x = (run&1)? frange(40,200) : frange(280,440); E[i].y=sandY(E[i].x); }
    g_diverT=1; bool started=false, done=false; float face0=0, lobX=0; float hx0=0,hy0=0;
    for(int f=0; f<30*45 && !done; f++){
      int prev=DV.st; bool hadCarry=DV.carry;
      if(DV.st==DV_DIVE && DV.prey>=0){ float hx,hy,gx,gy; diverHand(hx,hy); lobGrabPoint(E[DV.prey],gx,gy); float d=sqrtf((gx-hx)*(gx-hx)+(gy-hy)*(gy-hy)); if(d<20&&fabsf(DV.ang)>maxNearTilt) maxNearTilt=fabsf(DV.ang); hx0=hx; hy0=hy; }
      worldUpdate(1/30.f);
      if(DV.st==DV_JUMP && !started){ started=true; trips++; face0=DV.face; lobX=E[DV.prey].x;
        bool lobOnLeft = lobX<240; if(lobOnLeft) lobLeft++; else lobRight++;
        bool enterRight = DV.jx0>240; if(lobOnLeft==enterRight) opposite++; }
      if(started && DV.st!=DV_IDLE){ if(DV.face!=face0) faceFlips++; if(DV.st!=DV_SPIN && fabsf(DV.ang)>maxTilt) maxTilt=fabsf(DV.ang); }
      if(!hadCarry && DV.carry && prev==DV_DIVE){ grabs++; if(g_grabDist>maxGrab) maxGrab=g_grabDist;
        float hx,hy; diverHand(hx,hy); float j=sqrtf((hx-hx0)*(hx-hx0)+(hy-hy0)*(hy-hy0)); if(j>maxJump) maxJump=j; }
      if(prev==DV_DIVE && DV.st==DV_RISE && !DV.carry) gaveUp++;
      if(started && DV.st==DV_IDLE) done=true;
    }
  }
  printf("潜水员 %d 趟 (龙虾在左 %d / 在右 %d): 从龙虾另一边入水 %d 趟\n", trips, lobLeft, lobRight, opposite);
  printf("整趟朝向变化 %d 次 (应为 0); 身体最大倾斜 %.2f 弧度, 伸手时最大倾斜 %.2f 弧度\n", faceFlips, maxTilt, maxNearTilt);
  printf("抓到 %d 次, 放弃 %d 次; 抓的瞬间手离龙虾背最远 %.2f 像素 (< %.0f); 一碰到当帧就抓走, 拎起时手位移 %.2f 像素\n", grabs, gaveUp, maxGrab, DIVER_TOUCH, maxJump);
  // 惊吓范围
  int tot=0, scared=0;
  for(int run=0; run<20; run++){
    g_rng=0xBEEFu+run*31u; settingsDefault(g_set); worldInit();
    for(int f=0; f<30*5; f++) worldUpdate(1/30.f);
    for(int i=0;i<MAX_ENT;i++) if(E[i].alive) tot++;
    scareAt(240,240);
    for(int i=0;i<MAX_ENT;i++) if(E[i].alive && E[i].flee>0) scared++;
  }
  printf("惊吓范围: 屏幕中间双击 20 次, 平均每次吓到 %.1f 只 (鱼缸里平均 %.1f 只)\n", scared/20.0, tot/20.0);
  // 救龙虾
  g_rng=0x5u; settingsDefault(g_set); worldInit(); g_diverT=1; bool rel=false;
  for(int f=0; f<30*60; f++){ worldUpdate(1/30.f); if(DV.carry && DV.st==DV_RISE && DV.t>1.0f && !rel){ scareAt(DV.x,DV.y); rel=true; } }
  printf("双击拎着龙虾的潜水员: 救下 %d 只, 现在龙虾 %d 只, 待补 %d (应为 1 / 0)\n", g_lobstersSaved, countAlive(SP_LOBSTER), countPending(SP_LOBSTER));
}
