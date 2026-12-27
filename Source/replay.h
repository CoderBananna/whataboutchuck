// Flight Deck, GPL-2.0-or-later. Keep only P-51 instrument updates.
// The optional 3D study reads numeric samples when the flight is over.
#pragma once
#include <deque>
namespace replay {
using Reading=std::array<int,11>;
static std::deque<Reading> recent;
static unsigned seen=0;
static void sample(int frame){
 if(seen==airgauges::updates)return;
 seen=airgauges::updates;
 if(!seen)return;
 const auto& p=airgauges::history[(seen-1)%airgauges::History];
 if(p.plane!=0)return;
 Reading row{};
 row[0]=frame;
 for(int j=0;j<10;j++){
  const auto& d=airgauges::location[0][j];
  if(!d.r)continue;
  const auto& hand=p.hands[j];
  if(hand.angle>=0)row[j+1]=hand.angle;
  else {
   if(hand.tipX==d.x&&hand.tipY==d.y)return;
   float phase=std::atan2((hand.tipX-d.x)/p.aspect,float(d.y-hand.tipY));
   row[j+1]=(int(std::lround(phase*2880/airgauges::Tau))+2880)%2880;
  }
 }
 if(recent.size()>=4096)recent.pop_front();
 recent.push_back(row);
}
static void save(){
 if(recent.size()<2)return;
 std::ofstream stream("../P-51 instruments.csv",std::ios::trunc);
 if(!stream)return;
 stream<<"frame,alt,vsi,spd,hdg,dir,thr,fuel,hyd,oil,temp\n";
 for(const auto& a:recent)for(int i=0;i<11;i++)stream<<a[i]<<(i<10?',':'\n');
}
}
