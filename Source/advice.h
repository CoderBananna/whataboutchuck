// Advice categories are recognised in the actual displayed English lines.
// The silhouette, label and colour are local. The message stays verbatim.
enum class Badge {Wings,Hit,Ammo,Bail,Lock,Break,Fuel,GearUp,Chaff,Flare,LowAmmo,Ease,
 Approach,GearDown,Level,Speed,Power,Flaps,Brakes,Throttle,Pull,Complete,Climb,Damage};
static Badge identify(std::string words){
 for(auto& c:words)if(c>='a'&&c<='z')c-=32;
 auto has=[&](const char* term){return words.find(term)!=std::string::npos;};
 using B=Badge;
 if(has("CONGRAT")||has("GOT HIM"))return B::Hit;
 if(has("SAVE YOUR"))return B::Ammo;
 if(has("SILK"))return B::Bail;
 if(has("LOCK"))return B::Lock;
 if(has("BANDIT")||has("BREAK"))return B::Break;
 if(has("FUEL"))return B::Fuel;
 if(has("RAISE"))return B::GearUp;
 if(has("CHAFF"))return B::Chaff;
 if(has("FLARE"))return B::Flare;
 if(has("AMMO"))return B::LowAmmo;
 if(has("EASE"))return B::Ease;
 if(has("CLOSER"))return B::Approach;
 if(has("LOWER")||has("GEAR"))return B::GearDown;
 if(has("LEVEL"))return B::Level;
 if(has("FAST"))return B::Speed;
 if(has("THRUST"))return B::Power;
 if(has("FLAPS"))return B::Flaps;
 if(has("BRAKES"))return B::Brakes;
 if(has("CHOP"))return B::Throttle;
 if(has("CUT THE")||has("PULL UP"))return B::Pull;
 if(has("ACCOMPL"))return B::Complete;
 if(has("PULL BACK"))return B::Climb;
 if(has("POUNDING"))return B::Damage;
 return B::Wings;
}
static C tint(Badge id){
 using B=Badge;
 switch(id){
 case B::Hit:case B::Complete:return 0x85f4b9;
 case B::Damage:case B::Bail:case B::Flare:case B::Chaff:case B::Break:return 0xff795a;
 case B::GearUp:case B::GearDown:case B::Brakes:case B::Flaps:case B::Level:return 0x8be0ff;
 case B::Approach:case B::Lock:case B::Ammo:return 0xb6b2ff;
 default:return gold;
 }
}
static void insignia(Board& v,int x,int y,Badge kind){
 using B=Badge;
 C c=tint(kind);
 int cx=x*4,cy=y*4;
 auto pen=CreatePen(PS_SOLID,3,Board::rgb(c));
 auto before=SelectObject(v.dc,pen);auto brush=SelectObject(v.dc,GetStockObject(DC_BRUSH));
 SetDCBrushColor(v.dc,Board::rgb(navy));
 Ellipse(v.dc,cx-35,cy-35,cx+35,cy+35);
 SelectObject(v.dc,GetStockObject(NULL_BRUSH));
 auto circle=[&](int a,int b,int r){Ellipse(v.dc,cx+a-r,cy+b-r,cx+a+r,cy+b+r);};
 auto l=[&](int a,int b,int x1,int y1){
  MoveToEx(v.dc,cx+a,cy+b,nullptr);LineTo(v.dc,cx+x1,cy+y1);
 };
 auto arrow=[&](int a,int b,int d,int h){
  l(a,b,a,b+d*h);l(a-7,b+8*d,a,b);l(a,b,a+7,b+8*d);
 };
 switch(kind){
 case B::Wings:case B::Hit:case B::Complete:{
  if(kind==B::Hit){circle(0,0,14);l(-7,0,-1,6);l(-1,6,10,-6);}
  else{for(int i=0;i<5;i++){
   float a=i*2.513274f,b=a+2.513274f;
   l(int(15*std::sin(a)),int(-15*std::cos(a)),int(15*std::sin(b)),int(-15*std::cos(b)));
  }}
  for(int s:{-1,1})for(int i=0;i<3;i++)l(15*s,i*5-5,(26-3*i)*s,i*5-5);
  if(kind==B::Complete)l(-10,19,10,19);
  break;}
 case B::Ammo:case B::LowAmmo:
  for(int i=kind==B::LowAmmo?0:-1;i<=1;++i){
   int a=i*13;l(a-4,-9,a,-17);l(a,-17,a+4,-9);l(a-4,-9,a-4,15);
   l(a+4,-9,a+4,15);l(a-6,16,a+6,16);l(a-4,10,a+4,10);
  }
  if(kind==B::LowAmmo){l(-15,-15,-15,4);circle(-15,13,2);}break;
 case B::Bail:
  Arc(v.dc,cx-20,cy-16,cx+20,cy+16,cx+20,cy,cx-20,cy);
  l(-20,0,20,0);for(int s:{-1,1}){l(s*19,0,0,13);l(s*7,0,0,13);}l(0,13,0,21);break;
 case B::Lock:case B::Approach:
  circle(0,0,14);
  for(int s:{-1,1}){
   l(10*s,0,24*s,0);l(0,10*s,0,24*s);
   if(kind==B::Approach){l(23*s,-6,17*s,0);l(17*s,0,23*s,6);}
  }if(kind==B::Lock)circle(0,0,2);break;
 case B::Break:
  l(15,17,15,-6);l(15,-6,8,-13);l(8,-13,-18,-13);l(-18,-13,-9,-21);l(-18,-13,-9,-4);
  l(-8,3,-8,12);circle(-8,18,2);break;
 case B::Fuel:
  Rectangle(v.dc,cx-14,cy-17,cx+6,cy+15);Rectangle(v.dc,cx-10,cy-13,cx+2,cy-3);
  l(-18,16,10,16);l(6,0,16,9);l(16,9,16,-10);l(16,-10,9,-17);break;
 case B::GearDown:case B::GearUp:
  l(-20,-15,2,-15);l(-9,-15,-9,1);circle(-9,10,9);circle(-9,10,2);
  arrow(13,kind==B::GearUp?-16:16,kind==B::GearUp?1:-1,32);break;
 case B::Chaff:case B::Flare:
  l(-17,15,0,-3);l(-16,7,-7,15);
  for(int i=0;i<8;i++){
   float a=i*.785398f;int x1=int(14*std::cos(a)),y1=int(14*std::sin(a));
   if(kind==B::Chaff)circle(6+x1,-6+y1,2);else l(6+x1/3,-6+y1/3,6+x1,-6+y1);
  }break;
 case B::Level:case B::Flaps:case B::Brakes:
  circle(0,0,6);l(-22,0,22,0);
  for(int i:{-1,1}){
   if(kind==B::Level){l(i*12,-7,i*12,7);l(i*20,-4,i*20,4);}
   else if(kind==B::Flaps)l(i*10,0,i*22,14);
   else{l(i*8,0,i*18,-12);l(i*8,0,i*18,12);}
  }break;
 case B::Throttle:case B::Power:
  l(-17,-16,-17,17);l(-6,-16,-6,17);l(-20,16,-3,16);l(-20,-16,-3,-16);
  {int h=kind==B::Power?-8:8;l(-21,h,-1,h);l(-21,h+4,-1,h+4);}
  arrow(13,kind==B::Power?-16:16,kind==B::Power?1:-1,32);break;
 case B::Speed:case B::Ease:
  circle(0,0,20);l(0,5,kind==B::Speed?11:-11,-11);circle(0,5,3);
  for(int i=-1;i<2;i++)l(13*i,-13+5*std::abs(i),10*i,-9+5*std::abs(i));break;
 case B::Damage:
  l(0,-21,-21,16);l(0,-21,21,16);l(-21,16,21,16);l(0,-8,0,4);circle(0,10,2);break;
 case B::Pull:case B::Climb:
  arrow(0,-19,1,36);l(-21,12,0,1);l(0,1,21,12);
  if(kind==B::Pull)l(-16,19,16,19);break;
 }
 SelectObject(v.dc,brush);SelectObject(v.dc,before);DeleteObject(pen);
}
// The DOS dispatch table at 4380h chooses between three actual stills.
// Keep the restored portrait for ordinary advice. For the two reactions
// use the matching expression from this player's own 2A.LIB. Cache a
// centred square from each tile, keeping samples inside its 64x42 edges.
static const C* reaction(unsigned expression){
 if(expression<1||expression>2)return nullptr;
 static const auto faces=[](){
  std::array<std::vector<C>,2> frames;
  std::vector<C> sheet;std::vector<uint8_t> indices;
  if(!cockpit::picture("2a.lib",0x19d04,320*91,sheet,indices))return frames;
  for(int n=0;n<2;n++){
   auto& face=frames[n];face.resize(148*148);
   auto source=sheet.data()+49*320+(n?192:256);
   for(int j=0;j<148;j++)for(int i=0;i<148;i++){
    float x=11+(i+.5f)*42/148-.5f,y=std::clamp((j+.5f)*42/148-.5f,0.f,41.f);
    auto a=source+320*int(y)+int(x),b=a+(y>=41?0:320);
    int u=int((x-int(x))*256),v=int((y-int(y))*256);
    face[j*148+i]=cockpit::blend(cockpit::blend(a[0],a[1],u),cockpit::blend(b[0],b[1],u),v);
   }
  }
  return frames;
 }();
 const auto& face=faces[expression-1];
 return face.empty()?nullptr:face.data();
}
static C advisor(Board& v,int x,int y){
 std::string words,rows[2];
 for(const auto& t:cue::lines())if(t.ip==0x01c1&&t.x>=x&&t.x<x+72&&t.y>=y+48&&t.y<y+70){
  auto& a=rows[t.y-y<59?0:1];if(!a.empty())a+=" ";a+=t.text;
 }
 words=rows[0]+" "+rows[1];auto id=identify(words);auto tone=tint(id);
 v.box(x,y,72,70,navy);
 // This is also the fallback if the reaction sheet isn't available.
 static std::vector<C> crop;
 static const bool have=[](){
  std::vector<C> title;
  if(!readPanelImage("Hangar","title",title,1280,800)||title.size()!=1280*800)return false;
  // The original 4:3 title was normalised to a 1280 x 800 DIB. Keep
  // the original facial proportions after the 4:3 display correction.
  crop.resize(148*148);
  for(int j=0;j<148;j++)for(int i=0;i<148;i++){
   int sx=656+int(4.1f*i),sy=27+int(3.65f*j);
   C rb=0,g=0;
   for(int a=0;a<4;a++)for(int b=0;b<4;b++){
    C p=title[(sy+b)*1280+sx+a];rb+=p&0xff00ff;g+=p&0xff00;
   }
   crop[148*j+i]=((rb>>4)&0xff00ff)|((g>>4)&0xff00);
  }return true;
 }();
 const C* portrait=reaction(cue::live.expression);
 if(!portrait&&have)portrait=crop.data();
 GdiFlush();
 if(portrait){
  for(int j=0;j<148;j++)
   std::copy_n(portrait+j*148,148,v.image+(4*(y+11)+j)*1280+(x+3)*4);
  v.box(x+40,y+11,29,37,sea);
  for(int j=0;j<3;j++){
   int w=10-2*j;
   line(v,4*(x+54-w),4*(y+14)+6*j,8*w,0,tone,3);
   line(v,4*(x+54-w),4*(y+45)-6*j,8*w,0,tone,3);
  }
 }
 v.box(x+3,y+48,66,1,tone);
 insignia(v,x+(portrait?54:36),y+29,id);
 for(int i=0;i<2;i++)v.label(x+2,y+50+9*i,68,rows[i],i==0?tone:ink,26,true,true);
 return tone;
}
