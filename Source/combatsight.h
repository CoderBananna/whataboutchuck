// Flight Deck sight and windscreen observer. GPL-2.0-or-later.
// No aiming calculations here. The game places its pipper and labels.
#pragma once
#include "flighttext.h"
namespace cue {
static bool targets=true;
static int hitCount=0,labelCount=0;static bool hasRing=false;
static std::vector<vc::Face> geometry,fractures;
static bool requestInfo=true;
static int deadline=0,step=0,settle=0;
// Ask for the game's own Target Info once on entering flight. Later menu
// choices and Ctrl+T remain under the pilot's control. F11 is the local gate.
static void sync(int tick,bool fly){
 if(step){
  if(!fly||tick>=deadline){
   if(fly&&step==1){sendKey(RETROK_t,true,true);step=2;deadline=tick+5;}
   else if(fly&&step==2){sendKey(RETROK_t,false,true);step=3;deadline=tick+3;}
   else{sendKey(RETROK_t,false,true);sendKey(RETROK_LCTRL,false,true);step=0;}
  }
  return;
 }
 if(!fly||!targets||!requestInfo||tick-observed>15){settle=0;return;}
 if(++settle<13||held.count(RETROK_LCTRL)||held.count(RETROK_t)||held.count(RETROK_LALT))return;
 requestInfo=false;
 if(info==0){sendKey(RETROK_LCTRL,true,true);step=1;deadline=tick+3;}
}
static inline C at(const C* src,int x,int y){return src[y*320+x]&0xffffff;}
static bool glass[38][48]{};
static bool loadGlass(){
 std::ifstream file("2a.lib",std::ios::binary);
 unsigned char data[228];file.seekg(15255);
 if(!file.read((char*)data,sizeof data))return false;
 unsigned count=0;
 for(int y=0;y<38;++y)for(int x=0;x<48;++x){
  count+=(glass[y][x]=(data[y*6+x/8]&(128>>(x%8)))!=0);
 }
 return count==441;
}
static bool glassColour(C c){return c==0xffffff||c==0xaaaaaa||c==0x00aaaa||c==0x0000aa;}
static void cracks(int x,int y,float baseline){
 // The laminated screen sits ahead of the sight. Each eye sees the same
 // fracture from its own position. Segments follow BULLETM.MSK.
 auto pt=[&](float a,float b){
  int i=int(a),j=int(b);float dx=0,dy=0,num=0;
  for(int v=std::max(0,j-1);v<=std::min(37,j+1);++v)
   for(int u=std::max(0,i-1);u<=std::min(47,i+1);++u)if(glass[v][u]){
    dx+=u-i;dy+=v-j;num+=1;
   }
  if(num>1&&num<6){a+=.86f*dx/num;b+=.86f*dy/num;}
  float depth=.57f-.09f*std::abs((x+a-160)/160.f);
  return vc::Point{(x+a-159)*depth/200.f,(baseline-y-b)*depth/166.667f,depth};
 };
 for(int j=0;j<38;j++)for(int i=0;i<48;i++){
  if(!glass[j][i])continue;
  bool right=i<47&&glass[j][i+1],down=j<37&&glass[j+1][i];
  bool thick=i>0&&j>0&&right&&down&&glass[j][i-1]&&glass[j-1][i];
  C rgb=thick?0x879ca5:0xe3f8ff;
  if(right)fractures.push_back({{pt(i,j),pt(i+1,j)},rgb,8});
  if(down)fractures.push_back({{pt(i,j),pt(i,j+1)},rgb,8});
  if(!down&&j<37){
   for(int d:{-1,1})if(i+d>=0&&i+d<48&&glass[j+1][i+d]&&!glass[j][i+d])
    fractures.push_back({{pt(i,j),pt(i+d,j+1)},0xf1fcff,8});
  }
 }
}
static void windshield(const C* src,float baseline){
 static const bool loaded=loadGlass();if(!loaded)return;
 // Match long separated branches then score the complete silhouette and
 // its negative space. Clouds, white paint and HUD characters fail this.
 for(int j=0;j<132&&hitCount<12;++j)for(int i=6;i<315;++i){
  if(at(src,i,j)!=0xffffff)continue;
  int x=i-19,y=j-12;
  auto lit=[&](int xx,int yy){
    int a=x+xx,b=y+yy;return a>=0&&a<320&&b>=0&&b<200&&glassColour(at(src,a,b));
  };
  if(!lit(20,12)||!lit(21,12)||!lit(18,13)||!lit(20,18)||(lit(23,17)&&lit(23,18)&&lit(23,19)))continue;
  int matches=0,total=0,extra=0,free=0;
  for(int b=0;b<38;++b)for(int a=0;a<48;++a){
   if(x+a<0||x+a>=320||y+b<0||y+b>=200)continue;
   if(glass[b][a]){++total;matches+=lit(a,b);}
   else{++free;extra+=lit(a,b);}
  }
  if(total>=175&&matches*100>=total*79&&extra*100<free*45){
   ++hitCount;cracks(x,y,baseline);i+=32;
  }
 }
}
}
#include "combatdrawing.h"
