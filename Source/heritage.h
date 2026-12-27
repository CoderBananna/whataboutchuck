// Air Combat Flight Deck, GPL-2.0-or-later.
// Additional inspection models. Local coordinates use metres on the ramp.
// This header is included inside showplanes::workshop after Model.
enum HistoricType {Emil=109, Zerstorer=110, Komet=163, Schwalbe=262, Jug=47,
 Fortress=17, Yak=9, Superfortress=29, Fresco=117, Thud=105, Buff=52, Sentinel=5};
inline constexpr int historic[]={Emil,Zerstorer,Komet,Schwalbe,Jug,Fortress,Yak,Superfortress,Fresco,Thud,Buff,Sentinel};
inline bool extra(int n){for(int v:historic)if(n==v)return true;return false;}
struct Heritage : Model {
 using Model::Model;
 C accent=0x525c47,trim=0x222b32;
 float marking=1.4f,markR=.29f,unitZ=.2f,unitR=.07f,wingR=.37f;
 const char* unitCode="7";
 const char* serial="109";
 bool german() const {return id==Emil||id==Zerstorer||id==Komet||id==Schwalbe;}
 bool heavy() const {return id==Fortress||id==Superfortress||id==Buff;}
 float scale() const {return std::max(1.f,wing.span/8.f);}
 void plan(){
  prop=id==Jug||id==Yak||id==Sentinel||id==Emil||id==Zerstorer||id==Fortress||id==Superfortress;
  east=id==Yak||id==Fresco;
  auto colours=[&](C top,C side,C shade,C end){coat=top;belly=side;accent=shade;tip=end;};
  auto marks=[&](float z,float r,float n,float nr,float wr,const char* no,const char* fin){
   marking=z;markR=r;unitZ=n;unitR=nr;wingR=wr;unitCode=no;serial=fin;
  };
  switch(id){
   case Emil:
    height=1.521f;slope=.205f;colours(0x667766,0xb1c6c6,0x37443d,0xf0bc39);
    wing={4.936f,2.193f,1.135f,-1.05f,.493f,-.364f,.538f};
    tail={1.52f,1.028f,.526f,3.548f,.336f,.46f,.03f};
    rings={{-3.046f,0,.263f,.311f},{-2.823f,-.033f,.356f,.414f},{-2.438f,-.038f,.389f,.483f},
     {-1.59f,0,.405f,.482f},{-1.382f,.02f,.419f,.546f},{-.962f,.018f,.429f,.553f},{-.411f,0,.463f,.588f},
     {.322f,0,.47f,.602f},{.914f,.024f,.406f,.58f},{1.458f,.045f,.357f,.515f},{1.992f,.06f,.324f,.458f},
     {2.56f,.099f,.27f,.421f},{3.14f,.118f,.19f,.344f},{3.67f,.135f,.144f,.278f},{4.299f,.16f,.055f,.205f}};
    marks(1.94f,.322f,1.074f,.097f,.451f,"4","791");break;
   case Zerstorer:
    height=1.807f;slope=.143f;colours(0x505e53,0x96abb5,0x304337,0x738073);
    wing={8.122f,3.57f,1.158f,-1.675f,1.326f,-.313f,.609f};
    tail={2.596f,1.68f,.894f,4.969f,.777f,.083f,.068f};
    rings={{-4.79f,.058f,.072f,.087f},{-4.512f,.059f,.358f,.32f},{-4.09f,.063f,.478f,.486f},
     {-3.23f,.04f,.59f,.605f},{-2.52f,0,.64f,.688f},{-1.767f,0,.654f,.715f},{-.49f,0,.65f,.74f},
     {.832f,.027f,.624f,.685f},{1.62f,.053f,.553f,.634f},{2.65f,.078f,.488f,.576f},{3.59f,.112f,.381f,.491f},
     {4.61f,.142f,.293f,.422f},{5.34f,.162f,.223f,.342f},{6.383f,.15f,.086f,.19f}};
    marks(2.89f,.419f,1.77f,.119f,.592f,"3U","58");break;
   case Komet:
    height=1.143f;slope=.061f;colours(0x727c6c,0xbac3be,0x3c4b43,0xb63428);
    wing={4.665f,3.36f,1.06f,-1.593f,2.587f,-.026f,.186f};
    rings={{-2.638f,-.031f,.092f,.12f},{-2.487f,0,.316f,.32f},{-2.11f,0,.536f,.488f},
     {-1.75f,0,.625f,.57f},{-1.004f,.026f,.711f,.644f},{-.3f,.07f,.742f,.685f},
     {.423f,.106f,.656f,.66f},{1.259f,.084f,.536f,.532f},{2.134f,.068f,.403f,.419f},{2.831f,.031f,.229f,.254f}};
    marks(1.221f,.34f,.35f,.094f,.503f,"14","18");break;
   case Schwalbe:
    height=1.665f;colours(0x7a8676,0xb6c9c7,0x445249,0xa53525);
    wing={6.265f,3.36f,1.138f,-2.068f,2.147f,-.449f,.614f};
    tail={2.264f,1.563f,.61f,3.236f,1.088f,.561f,.088f};
    rings={{-5.231f,-.011f,.043f,.059f},{-5.09f,-.036f,.183f,.223f},{-4.629f,0,.34f,.366f},
     {-4.077f,.018f,.466f,.517f},{-3.288f,0,.548f,.617f},{-2.58f,0,.622f,.723f},{-1.698f,.044f,.654f,.803f},
     {-.678f,.075f,.702f,.826f},{.157f,.076f,.658f,.798f},{.914f,.073f,.573f,.714f},
     {1.874f,.063f,.482f,.61f},{2.62f,.053f,.381f,.505f},{3.66f,.076f,.284f,.388f},{4.832f,.083f,.142f,.213f}};
    marks(1.86f,.397f,.728f,.11f,.575f,"11","32");break;
   case Jug:
    height=1.943f;slope=.175f;colours(0xb6bfc3,0x89979e,0x575443,0xc33624);
    wing={6.219f,3.105f,1.417f,-1.668f,.922f,-.495f,.658f};
    tail={2.302f,1.49f,.723f,3.83f,.916f,.284f,.06f};
    rings={{-3.999f,.034f,.66f,.713f},{-3.746f,0,.729f,.775f},{-3.224f,0,.743f,.809f},
     {-2.285f,0,.744f,.827f},{-1.812f,0,.678f,.855f},{-1.105f,.024f,.704f,.914f},{-.177f,.069f,.732f,.936f},
     {.834f,.088f,.701f,.922f},{1.572f,.084f,.667f,.831f},{2.203f,.062f,.595f,.741f},{2.871f,.019f,.461f,.637f},
     {3.322f,.031f,.393f,.548f},{4.09f,.058f,.298f,.446f},{4.939f,.083f,.131f,.292f},{5.421f,.098f,.082f,.214f}};
    marks(1.467f,.401f,.016f,.115f,.568f,"MX","423");break;
   case Yak:
    height=1.512f;slope=.167f;colours(0x748496,0x98c1ce,0x484f56,0xbc2f27);
    wing={5.f,2.586f,1.158f,-1.394f,.948f,-.454f,.491f};
    tail={1.808f,1.184f,.529f,3.63f,.592f,.167f,.084f};
    rings={{-3.622f,0,.279f,.296f},{-3.244f,0,.365f,.431f},{-2.856f,0,.381f,.477f},{-2.17f,.01f,.425f,.49f},
     {-1.309f,.015f,.439f,.533f},{-.56f,0,.466f,.586f},{.24f,.013f,.48f,.602f},{.855f,.063f,.449f,.589f},
     {1.692f,.074f,.373f,.54f},{2.551f,.077f,.304f,.419f},{3.125f,.104f,.228f,.341f},{3.82f,.129f,.17f,.281f},{4.611f,.147f,.079f,.217f}};
    marks(1.654f,.357f,.783f,.101f,.492f,"27","9");break;
   case Sentinel:
    height=1.212f;slope=.139f;colours(0x686b48,0x989f91,0x464935,0xc4c5b8);
    wing={5.185f,1.637f,1.344f,-.951f,.158f,1.027f,.225f};
    tail={1.734f,1.168f,.525f,3.64f,.48f,.073f,.056f};
    rings={{-2.218f,-.017f,.318f,.296f},{-1.849f,-.033f,.37f,.39f},{-1.082f,-.031f,.409f,.453f},
     {-.12f,-.059f,.422f,.471f},{.822f,-.048f,.41f,.47f},{1.527f,.022f,.333f,.465f},{2.37f,.061f,.288f,.39f},
     {3.086f,.08f,.214f,.313f},{3.747f,.093f,.14f,.24f},{4.531f,.103f,.067f,.176f}};
    marks(1.947f,.255f,1.15f,.058f,.403f,"L5","236");break;
   case Fresco:
    height=1.616f;colours(0x778364,0x97a9b0,0x394e3d,0x99502b);
    wing={4.812f,3.278f,1.214f,-2.206f,4.344f,-.221f,-.213f};
    tail={1.752f,1.521f,.485f,3.73f,1.675f,1.299f,-.069f};
    rings={{-4.995f,0,.475f,.487f},{-4.79f,0,.582f,.598f},{-4.324f,0,.702f,.729f},
     {-3.72f,0,.744f,.827f},{-3.074f,0,.788f,.895f},{-2.19f,0,.834f,.947f},{-1.38f,0,.84f,.967f},
     {-.37f,0,.789f,.919f},{.737f,0,.726f,.803f},{1.762f,.061f,.641f,.699f},{2.96f,.079f,.55f,.548f},
     {3.856f,.06f,.492f,.483f},{4.763f,.004f,.457f,.463f},{5.286f,0,.418f,.428f}};
    marks(1.557f,.39f,-3.453f,.11f,.472f,"302","17");break;
   case Thud:
    height=1.894f;colours(0x737d57,0xaebcb9,0x414e40,0x9b8058);
    wing={5.322f,5.838f,1.45f,-3.035f,4.384f,-.358f,.115f};
    tail={2.662f,2.804f,.913f,6.149f,2.159f,-.028f,-.36f};
    rings={{-9.867f,-.062f,.068f,.07f},{-9.339f,-.037f,.287f,.288f},{-8.347f,0,.543f,.556f},
     {-7.613f,.021f,.598f,.605f},{-6.448f,.037f,.652f,.742f},{-5.454f,.051f,.69f,.82f},{-4.268f,.049f,.724f,.86f},
     {-3.092f,.032f,.918f,.951f},{-1.424f,.029f,.959f,.972f},{.706f,.053f,.872f,.952f},
     {2.007f,.094f,.918f,.992f},{3.49f,.1f,.949f,.959f},{4.805f,.086f,.879f,.89f},
     {5.965f,.05f,.796f,.78f},{7.453f,.04f,.673f,.691f},{8.22f,0,.619f,.623f}};
    marks(-4.47f,.306f,-6.514f,.087f,.485f,"105","632");break;
   case Fortress:
    height=3.135f;slope=.119f;colours(0x73744d,0xa2a89e,0x565c42,0xdaaa38);
    wing={15.82f,5.018f,1.644f,-2.512f,1.669f,-.348f,1.424f};
    tail={6.328f,2.93f,1.284f,9.349f,1.639f,.324f,.337f};
    rings={{-7.652f,.083f,.077f,.092f},{-7.401f,.071f,.513f,.563f},{-6.874f,.064f,.749f,.795f},
     {-6.413f,.049f,.879f,.912f},{-5.41f,.024f,1.002f,1.036f},{-4.241f,.041f,1.104f,1.134f},
     {-2.911f,.061f,1.177f,1.189f},{-.517f,.065f,1.194f,1.202f},{1.963f,.081f,1.09f,1.161f},
     {4.202f,.101f,.98f,1.026f},{6.778f,.121f,.758f,.819f},{8.725f,.155f,.594f,.692f},
     {10.134f,.163f,.476f,.58f},{11.469f,.144f,.408f,.447f},{12.73f,.097f,.21f,.25f}};
    marks(5.076f,.68f,3.153f,.173f,1.051f,"DS","42");break;
   case Superfortress:
    height=3.315f;colours(0xc9cfd3,0x949faa,0x86929b,0xbb3428);
    wing={21.55f,6.636f,1.927f,-3.643f,3.006f,.017f,2.135f};
    tail={6.592f,3.765f,1.288f,13.029f,2.223f,.751f,.298f};
    rings={{-12.493f,-.095f,.08f,.092f},{-12.264f,-.042f,.713f,.812f},{-11.744f,0,1.234f,1.271f},
     {-10.931f,0,1.561f,1.626f},{-9.725f,0,1.736f,1.721f},{-8.314f,0,1.782f,1.789f},
     {-6.415f,0,1.799f,1.801f},{-4.018f,0,1.79f,1.788f},{-.061f,0,1.789f,1.793f},
     {3.454f,0,1.792f,1.786f},{6.993f,.071f,1.641f,1.646f},{9.557f,.187f,1.375f,1.367f},
     {12.408f,.489f,1.012f,1.017f},{14.901f,.622f,.808f,.812f},{16.727f,.68f,.617f,.618f},{17.42f,.676f,.302f,.372f}};
    marks(8.083f,.963f,4.596f,.241f,1.297f,"66","441");break;
   case Buff:
    height=4.03f;colours(0x696c50,0x303636,0x3d5343,0xa38b63);
    wing={28.18f,9.27f,2.485f,-5.805f,18.921f,1.024f,-2.16f};
    tail={8.028f,5.822f,2.112f,15.682f,5.121f,1.42f,.308f};
    rings={{-23.42f,.146f,.202f,.188f},{-22.86f,.198f,.758f,.747f},{-21.024f,.301f,1.346f,1.293f},
     {-19.366f,.297f,1.706f,1.64f},{-17.613f,.234f,1.821f,1.979f},{-14.549f,.163f,1.858f,2.114f},
     {-11.201f,.072f,1.872f,2.086f},{-7.007f,0,1.894f,2.061f},{-3.447f,0,1.897f,2.028f},
     {1.312f,0,1.866f,2.068f},{6.462f,.176f,1.743f,1.957f},{10.431f,.824f,1.617f,1.652f},
     {13.38f,1.712f,1.28f,1.324f},{17.408f,1.95f,.847f,.855f},{20.516f,2.05f,.735f,.721f},{23.314f,2.259f,.341f,.407f}};
    marks(6.81f,1.012f,-16.217f,.219f,1.392f,"52","615");break;
  }
 }

 C paint(float a,float b,float up)const{
  if(up<-.43f)return belly;
  float m=std::sin(1.78f*a+1.51f*b)+.63f*std::cos(1.13f*a-2.91f*b);
  if(id==Thud||id==Buff)return m>.776f?tip:m<-.023f?accent:coat;
  if(id==Fresco||id==Yak||id==Schwalbe||id==Komet)return m>.12f?accent:coat;
  if(id==Emil||id==Zerstorer)return up<.11f?belly:m>0?coat:accent;
  return coat;
 }
 void hull(){
  float size=scale();
  for(int i=1;i<int(rings.size());++i)for(int j=-6;j<18;j++){
   auto a=rings[i-1],b=rings[i];
   float t=(j+.5f)*pi/12.f,u=std::sin(t);
   C c=paint(i*.83f,j*.32f,u);
   bool glass=false;
   switch(id){
    case Emil:if(i<4||i==13)c=tip;break;
    case Zerstorer:if(i==10)c=ivory;break;
    case Jug:
     if(i<=2)c=((j+i)%2?tip:ivory);
     if(i>2&&i<=5&&u>.6f)c=accent;
     if(i>=10&&i<=12)c=i==11?ink:ivory;
     break;
    case Thud:if(i<=3)c=0x303133;break;
    case Fresco:if(i==1)c=steel;break;
    case Schwalbe:if(i==11)c=tip;break;
    case Superfortress:glass=(i<=2&&u>-.58f)||(i<=4&&u>.23f&&u<.971f);break;
    case Fortress:glass=i<=3;break;
    case Buff:
     if(i<=2)c=0x20252d;
     if(i==4&&u>.237f&&u<.697f)glass=true;
     break;
    default:break;
   }
   float k=.816f+.224f*u+.047f*std::cos(t)+.035f*std::cos(j+13.1f*i);
   V p=circumference(a,j),q=circumference(a,j+1),r=circumference(b,j+1),s=circumference(b,j);
   quad(p,q,r,s,light(glass?0x598499:c,k),glass?192:255);
   if(glass){line(p,q,.016f*size,trim);line(p,s,.013f*size,trim);}
   else if(i>1){
    V e=circumference(a,j,.003f*size),h=circumference(a,j+1,.003f*size);
    quad(e,h,blend(h,r,.014f),blend(e,s,.014f),light(c,k*.67f));
    if(i%2==0&&j%3==0)line(e,blend(e,s,.064f),.008f*size,light(c,1.093f));
   }
  }
  for(auto p:{rings.front(),rings.back()})for(int i=0;i<24;i++)
   face({circumference(p,i),circumference(p,i+1),{0,axis(p.z)+p.y,p.z}},light(coat,.8f));
  for(float s:{-1.f,1.f}){
   emblem([&](float x,float y,float h){return flank(s,marking-x*s,y,.023f*size+h);},markR);
   code([&](float x,float y){return flank(s,unitZ+x*s,y,.023f*size);},unitCode,unitR,
         id==Fresco?red:german()||id==Yak||id==Fortress||id==Sentinel||id==Buff?ivory:navy);
   if(id==Superfortress||id==Fortress||id==Buff){
    float radius=(id==Buff?.17f:.115f);
    int n=id==Buff?5:3;
    for(int j=0;j<n;j++){
     float z=id==Superfortress?-8.49f+j*1.073f:id==Fortress?-6.223f+j*.394f:-18.57f+j*.71f;
     V p=flank(s,z,id==Buff?.048f:0,.028f);
     rod(p,p+V{s*.011f,0,0},radius,trim,10);
     rod(p+V{s*.011f,0,0},p+V{s*.022f,0,0},radius*.765f,0x446c7b,10);
    }
   }
   if(id==Buff||id==Superfortress){
    float z=id==Buff?-11.42f:-5.327f;
    auto door=[&](float x,float y){return flank(s,z+x,y,.029f);};
    for(float k:{-1.f,1.f}){
     line(door(k*.437f,-.675f),door(k*.437f,.538f),.017f,trim);
     line(door(-.437f,k*.607f-.067f),door(.437f,k*.607f-.067f),.017f,trim);
    }
    line(door(-.1f,.057f),door(.14f,.057f),.029f,ivory);
   }
  }
 }
 V skin(float x,float q,bool rear=false,float offset=0)const{
  auto f=rear?tail:wing;
  float a=std::abs(x)/f.span;
  float edge=std::clamp((a-.88f)/.12f,0.f,1.f);
  float clip=id==Yak||id==Jug?.73f:id==Emil||id==Buff?.035f:.33f;
  if(rear)clip=.29f;
  float chord=(f.root+(f.tip-f.root)*a)*(1-clip*edge*edge);
  float sweep=f.sweep*a;
  if(!rear&&id==Fresco)sweep+=.238f*(1-std::abs(a-.5f)*2);
  if(!rear&&id==Komet)sweep+=.31f*std::sin(a*pi);
  float z=f.lead+sweep+q*chord+.54f*f.tip*clip*edge*edge;
  float y=axis(z)+f.y+f.rise*a+offset+chord*std::sin(q*pi)*(rear?.034f:prop?.062f:.044f);
  return {x,y,z};
 }
 void foil(float side,bool rear=false){
  Foil f=rear?tail:wing;
  const float stations[]={0,.111f,.209f,.295f,.398f,.457f,.522f,.634f,.71f,.789f,.873f,.934f,.977f,1.f};
  const float chord[]={0,.082f,.326f,.564f,.752f,1};
  auto p=[&](float a,float b,float offset=0){return skin(side*a*f.span,b,rear,offset);};
  for(int i=1;i<=13;i++){
   float x=stations[i-1],u=stations[i];
   for(int j=1;j<=5;j++){
    float y=chord[j-1],v=chord[j];
    C c=paint(i*.65f,(side==1?j:6-j)*.68f,1.f);
    if(id==Jug&&!rear&&i>=3&&i<=7)c=i%2?ivory:ink;
    if(id==Sentinel&&!rear&&i>=5&&i<=7)c=i==6?ink:ivory;
    if(i>=12&&(id==Jug||id==Fortress||id==Emil||id==Yak))c=tip;
    if(j==5)c=light(c,.859f);
    quad(p(x,y),p(u,y),p(u,v),p(x,v),light(c,.971f+.03f*std::sin(i*13+j)+.03f*j));
    if(j==5||(!rear&&j==2)){
     float e=std::max(.004f,.012f*scale()/f.root);
     quad(p(x,y,.005f),p(u,y,.005f),p(u,y+e,.005f),p(x,y+e,.005f),light(c,.45f));
    }
    if(!rear&&i%2==1)quad(p(x,y,.005f),p(x,v,.005f),p(x+.0021f,v,.005f),p(x+.0021f,y,.005f),light(c,.66f));
   }
   auto lower=[&](float x){return blend(p(x,0),p(x,1),.38f)-V{0,(rear?.019f:.03f)*(f.root+x*(f.tip-f.root)),0};};
   quad(p(x,0),p(u,0),lower(u),lower(x),light(belly,.78f));
   quad(lower(x),lower(u),p(u,1),p(x,1),light(belly,.67f));
   if(i==13)for(int j=1;j<=5;j++)face({p(u,chord[j-1]),p(u,chord[j]),lower(u)},tip);
  }
  if(rear)return;
  if(german()||east||side<0){
   float centre=heavy()?.742f:.679f;
   if(id==Thud)centre=.621f;
   emblem([&](float x,float y,float layer){
    float t=centre+x*side/f.span;
    float q=((f.root+centre*(f.tip-f.root))*.422f+(centre-t)*f.sweep-y)/(f.root+t*(f.tip-f.root));
    return p(t,q,.033f*scale()+layer);
   },wingR);
  }
  if(!east&&!german()&&!prop&&side>0){
   code([&](float x,float y){float t=.7f+x/f.span;return p(t,.43f-y/(f.root+t*(f.tip-f.root)),.039f*scale());},
        "USAF",.097f*scale(),id==Buff?ink:ivory);
  }
  auto cap=p(.508f,.39f,.032f*scale());
  rod(cap,cap+V{0,.016f,0},.078f*scale(),trim,9);
  rod(cap+V{0,.017f,0},cap+V{0,.027f,0},.056f*scale(),red,9);
  V lamp=p(.993f,.389f);
  rod(lamp,lamp+V{.063f*side*scale(),0,0},.042f*scale(),side<0?red:0x17935a,8);
  if(id==Jug||id==Emil){
   int n=id==Emil?1:4;
   for(int i=0;i<n;i++){
    V k=p((id==Emil?.401f:.329f)+.029f*i,0);
    rod(k,k+V{0,0,-.255f+i*.037f},id==Emil?.044f:.032f,ink,7);
   }
  }
  if(id==Fresco)for(float x:{.352f,.586f,.785f})for(int i=1;i<5;i++){
   auto a=p(x,chord[i-1]),b=p(x,chord[i]);V h{0,.124f,0};
   quad(a,b,b+h,a+h,light(coat,.7f));line(a+h,b+h,.008f,steel);
  }
  if(id==Emil||id==Yak){
   V a=p(id==Emil?.33f:.172f,.464f);
   a.y-=.296f;
   box(a,.477f,.259f,.756f,belly);
   box(a+V{0,.003f,-.38f},.39f,.128f,.014f,ink);
  }
 }
 void rudder(float lateral,float base,float z,float h,float w,float rake,float bottom=0){
  auto p=[&](float u,float v,float s){
   float q=std::max(v,0.f),top=std::max(0.f,(q-.829f)/.171f);
   float rounding=(id==Emil||id==Yak||id==Jug||id==Fortress||id==Zerstorer||id==Sentinel)?.293f:.026f;
   float r=1-q*.596f-rounding*top*top;
   return V{lateral+s*.041f*scale()*(1-.45f*q),base+h*v,z+w*(q*rake+.068f*top*top+(u-.91f)*r)};
  };
  for(float s:{-1.f,1.f}){
   for(int i=0;i<9;i++){
    float a=bottom+(1-bottom)*i/9.f,b=bottom+(1-bottom)*(i+1)/9.f;
    C c=paint(.3f,i*.41f,1);
    if(i==8||((id==Jug||id==Yak)&&i>6))c=tip;
    quad(p(0,a,s),p(0,b,s),p(.684f,b,s),p(.684f,a,s),c);
    quad(p(.684f,a,s),p(.684f,b,s),p(1,b,s),p(1,a,s),light(c,.86f));
    line(p(.684f,a,s),p(.684f,b,s),.008f*scale(),trim);
    if(s>0)for(float u:{0.f,1.f})quad(p(u,a,-1),p(u,a,1),p(u,b,1),p(u,b,-1),light(c,.69f));
   }
   auto decal=[&](float x,float y,float add){
    float q=.626f+y/h;
    V mid=p(.362f,q,s);
    return mid+V{s*(.009f*scale()+add),0,x*s-y*.27f};
   };
   if(east)emblem(decal,.276f);
   else code([&](float x,float y){return decal(x,y,.012f);},serial,.048f*scale(),id==Superfortress||id==Jug?navy:ivory);
  }
  quad(p(0,1,-1),p(0,1,1),p(1,1,1),p(1,1,-1),tip);
 }

 // The 109 and 110 use flat panes over a rectangular sill. The other
 // fighters use blown hoods fitted to the crown of their individual bodies.
 void glazing(float front,float aft,float w,float h,float base,bool flat=false,int seats=1){
  int sections=seats==2?10:6;
  auto pane=[&](int i,int j){
   float u=i/float(sections),z=front+(aft-front)*u;
   float lift=flat?std::min(1.f,std::min(u*4+.15f,(1.f-u)*3+.261f)):
       std::pow(std::max(.003f,std::sin(pi*u)),.641f)*(1.046f-.16f*u);
   float breadth=(.735f+.265f*lift)*w;
   if(flat){
    float xx[]={1,.785f,0,-.785f,-1};
    return V{breadth*xx[j],axis(z)+base+(j==0||j==4?0:h*lift),z};
   }
   return V{breadth*std::cos(j*pi/8),axis(z)+base+h*lift*std::sin(j*pi/8),z};
  };
  int n=flat?4:8;auto metal=id==Jug||id==Superfortress?steel:accent;
  V a=pane(1,0),b=pane(sections-1,0);
  quad(a,b,pane(sections-1,n),pane(1,n),0x212527);
  for(int i=0;i<seats;i++){
   float z=front+(aft-front)*(.625f+i)/seats;
   box({0,axis(z)+base+h*.333f,z},w*.913f,h*.643f,.114f,0x574331);
   box({0,axis(z)+base+h*.698f,z},w*.53f,h*.21f,.144f,0x392b22);
   for(float s:{-1.f,1.f})line({w*.196f*s,axis(z)+base+h*.689f,z-.083f},{w*.32f*s,axis(z)+base+h*.061f,z-.106f},.021f,0xaf9c75);
  }
  for(int i=1;i<=sections;i++){
   for(int j=0;j<n;j++){
    V a=pane(i-1,j),b=pane(i,j),c=pane(i,j+1),d=pane(i-1,j+1);
    bool spine=i==sections&&id!=Sentinel;
    quad(a,b,c,d,spine?metal:light(0x548199,.88f+.11f*std::sin(pi*j/n)),spine?255:150);
    if(j==0||j==n/2||(flat&&j%2))line(a,b,j==0?.029f:.014f,metal);
    if(j==n-1)line(c,d,.024f,metal);
    if((flat&&i<sections&&i>0&&(seats==2||i%2==0))||i==2||i==sections-1)line(b,c,.019f,metal);
   }
   for(int j:{0,n}){
    V a=pane(i-1,j),b=pane(i,j);
    float k=j?-1.f:1.f;
    auto edge=[&](V p){
     Section q=at(p.z);
     return flank(k,p.z,std::max(0.f,base-q.y-.229f),.01f);
    };
    quad(a,b,edge(b),edge(a),coat);
   }
  }
  if(flat)for(int i:{0,sections}){
   quad(pane(i,0),pane(i,1),pane(i,3),pane(i,4),0x518296,171);
   for(int j=0;j<4;j++)line(pane(i,j),pane(i,j+1),.016f,metal);
  }
 }
 void propeller(V c,float r,int blades,bool pointed){
  V axisDir{0,slope,-1.f},up{0,1,slope};
  c=c+axisDir*(r*.105f);float phase=id==Sentinel?.563f:blades==3?-.14f:.785f;
  for(int k=0;k<blades;k++){
   float a=2*pi*k/blades+phase;
   V dir=(V{1,0,0}*std::sin(a)+up*std::cos(a))*r;
   V across=(V{1,0,0}*std::cos(a)-up*std::sin(a))*r;
   auto edge=[&](float p,float w){return c+dir*p+across*w+axisDir*(w*(1.27f-p)*r);};
   float length[]={.047f,.271f,.607f,.917f,.981f,1};
   float width[]={.021f,.061f,.083f,.061f,.047f,.012f};
   for(int j=1;j<=5;j++){
    float x=length[j-1],y=length[j];
    C shade=j>=4&&!german()&&id!=Yak?ochre:0x252928;
    quad(edge(x,-width[j-1]),edge(x,width[j-1]),edge(y,width[j]),edge(y,-width[j]),shade);
    line(edge(x,-width[j-1]),edge(y,-width[j]),.007f*r,0x696c65);
   }
  }
  float d=r*(pointed?.193f:.108f);
  C cap=pointed?id==Zerstorer?0xd6c389:tip:steel;
  rod(c-axisDir*(r*.115f),c+axisDir*(d*.146f),d,cap,14,d*.932f);
  rod(c+axisDir*(d*.143f),c+axisDir*(d*.891f),d*.94f,cap,14,d*(pointed?.56f:.77f));
  rod(c+axisDir*(d*.889f),c+axisDir*(d*1.191f),d*(pointed?.567f:.771f),cap,14,d*.213f);
  if(id==Emil||id==Yak)rod(c+axisDir*(d*1.199f),c+axisDir*(d*1.26f),d*.153f,ink,8);
 }
 void radial(V c,float r){
  V z{0,-slope,1};
  rod(c,c-z*.029f,r,steel,18,r*.959f);
  rod(c-z*.03f,c-z*.034f,r*.782f,ink,18);
  for(int i=0;i<9;i++){
   float a=i*pi/4.5f;V dir{std::cos(a),std::sin(a),slope*std::sin(a)};
   rod(c+dir*(r*.142f)-z*.056f,c+dir*(r*.716f)-z*.056f,r*.085f,0x4e565a,5,-1,false);
  }
 }
 // Local nacelle axes remain parallel to the centreline on the ramp.
 void pod(float x,float nose,float centre,float r,float len,bool jet=false){
  V a{x,centre,nose},axisDir{0,-slope,1};
  float taper[]={0,.086f,.36f,.541f,.735f,.948f,1};
  float radii[]={.886f,.986f,1,.984f,.789f,.406f,.091f};
  float stream[]={.715f,.813f,1,.991f,.932f,.759f,.697f};
  auto shape=jet?stream:radii;
  for(int j=1;j<=6;j++){
   float t=taper[j-1],u=taper[j];
   C c=jet?(j==1?steel:j==6?0x565858:j>=4?accent:coat):
       (j==1?id==Zerstorer?tip:id==Fortress?0x53573e:steel:j==3?accent:coat);
   rod(a+axisDir*(len*t),a+axisDir*(len*u),r*shape[j-1],c,14,r*shape[j],false);
  }
  if(jet){
   rod(a,a-axisDir*.032f,r*.712f,steel,14);
   rod(a-axisDir*.033f,a-axisDir*.035f,r*.614f,ink,14);
   rod(a-axisDir*.036f,a-axisDir*.197f,r*.225f,steel,11,.018f);
   V b=a+axisDir*len;
   rod(b,b+axisDir*.044f,.71f*r,steel,14);
   rod(b+axisDir*.045f,b+axisDir*.05f,r*.617f,ink,14);
   if(id==Schwalbe)rod(b+axisDir*.056f,b+axisDir*.358f,r*.34f,0x65594c,10,.03f);
  }else{
   if(id!=Zerstorer)radial(a,r*.889f);
   else{
    rod(a,a-axisDir*.03f,r*.877f,tip,14);
    for(float s:{-1.f,1.f})for(int i=0;i<6;i++){
     V p=a+V{s*r*.95f,-.081f,.67f+i*.138f};
     rod(p,p+V{.076f*s,-.029f,.106f},.041f,0x423f3b,6);
    }
   }
   propeller(a,id==Fortress?1.747f:id==Superfortress?2.54f:1.55f,id==Superfortress?4:3,id==Zerstorer);
  }
 }
 void tank(V a,float width,float l){
  for(int i=0;i<10;i++){
   float k=-1+i*.2f,m=k+.2f;
   auto r=[&](float t){return width*std::sqrt(std::max(.001f,1-t*t));};
   rod(a+V{0,0,l*k},a+V{0,0,l*m},r(k),i==1?steel:belly,10,r(m),false);
  }
 }
 void engines(){
  float nose=rings.front().z;
  V hub{0,axis(nose)+rings.front().y,nose},tail{0,axis(rings.back().z),rings.back().z},z{0,0,1};
  if(id==Jug||id==Emil||id==Yak||id==Sentinel){
   if(id==Jug)radial(hub,.661f);
   propeller(hub,id==Jug?1.996f:id==Yak?1.486f:id==Emil?1.483f:.975f,id==Jug?4:id==Sentinel?2:3,id==Emil||id==Yak);
   for(float s:{-1.f,1.f}){
    if(id==Jug){
     for(int i=0;i<7;i++){
      float a=-.442f+i*.143f;auto k=flank(s,-2.267f,a,.018f);
      line(k,k+V{s*.041f,0,.196f},.041f,0x323c3c);
     }
    }else if(id!=Sentinel)for(int i=0;i<6;i++){
     V p=flank(s,nose+.772f+i*.109f,-.026f);
     rod(p,p+V{s*.067f,-.025f,.113f},.044f,0x3f3830,7);
    }
    else box(hub+V{.208f*s,.026f,-.021f},.16f,.125f,.048f,ink);
   }
   if(id==Emil||id==Yak){
    V k{0,axis(nose+1.f)-.453f,nose+.97f};
    box(k,.384f,.293f,.566f,belly);box(k+V{0,-.032f,-.286f},.327f,.163f,.017f,trim);
   }
  }
  if(id==Komet){
   nozzle(tail+V{0,.031f,0},.193f,.205f);
   rod(hub,hub-z*.13f,.06f,ink,7);
   for(int i=0;i<3;i++)line(hub-z*.119f,hub-z*.124f+V{.128f*std::cos(2*pi*i/3),.128f*std::sin(2*pi*i/3),0},.015f,steel);
  }
  if(id==Thud){
   nozzle(tail,.621f,.42f);
   rod(hub,hub-z*1.179f,.036f,steel,7,.009f);
   // Reverse-swept intake lips with deep dark throats.
   for(float s:{-1.f,1.f}){
    V a{s*.716f,2.377f,-3.42f},b{s*1.747f,1.96f,-4.27f},c{s*1.52f,1.4f,-4.104f},d{s*.689f,1.368f,-3.112f};
    V e{s*1.033f,2.318f,.21f},f{s*1.863f,1.964f,-1.71f},g{s*1.735f,1.19f,-.408f},h{s*.79f,1.303f,.31f};
    quad(a,b,c,d,0x1f2524);quad(a,b,f,e,accent);quad(b,c,g,f,coat);quad(c,d,h,g,belly);
    quad(e,f,g,h,coat);line(a,b,.034f,steel);line(b,c,.029f,steel);line(d,c,.026f,steel);
    line(a,d,.051f,belly);line(blend(a,b,.17f),blend(d,c,.17f),.037f,steel);
    V fix=skin(2.88f*s,.442f);
    box(fix+V{0,-.382f,0},.163f,.796f,1.153f,accent);tank(fix+V{0,-.952f,0},.379f,2.612f);
   }
  }
  if(id==Fresco){
   rod(hub,hub-z*.04f,.474f,steel,20);
   rod(hub-z*.041f,hub-z*.044f,.436f,ink,20);box(hub-z*.061f,.055f,.841f,.071f,steel);
   nozzle(tail,.43f,.239f);
   for(float s:{-1.f,1.f}){
    V p=skin(2.556f*s,.39f);
    box(p+V{0,-.19f,0},.097f,.472f,.78f,steel);tank(p+V{0,-.56f,0},.252f,1.337f);
    rod(hub+V{.318f*s,-.527f,.881f},hub+V{.318f*s,-.52f,-.22f},s>0?.039f:.063f,trim,8);
   }
  }
  for(float s:{-1.f,1.f}){
   if(id==Schwalbe)pod(s*2.597f,-2.901f,.871f,.497f,4.544f,true);
   if(id==Zerstorer)pod(s*2.554f,-3.756f,axis(-3.756f)-.078f,.477f,5.631f);
   if(id==Fortress||id==Superfortress)for(bool inside:{true,false}){
    bool b=id==Fortress;
    float x=s*(b?(inside?3.511f:6.94f):(inside?4.938f:9.89f));
    float at=b?(inside?-4.338f:-3.655f):(inside?-6.116f:-5.054f);
    float h=axis(at)+wing.y+wing.rise*std::abs(x)/wing.span-.083f;
    pod(x,at,h,b?.724f:.862f,b?5.64f:7.685f);
   }
   if(id==Buff){
    for(float x:{9.034f,15.895f}){
     V root=skin(s*x,.163f);
     V p=root+V{0,-2.424f,-3.635f};
     for(float k:{-.761f,.761f})pod(p.x+k,p.z,p.y,.734f,4.655f,true);
     V d{.187f,0,0},a=p+V{0,.214f,.816f},b=p+V{0,.216f,3.716f},r=root+V{0,-.138f,1.65f},q=root+V{0,-.229f,-.906f};
     for(float k:{-1.f,1.f})quad(a+d*k,b+d*k,r+d*k,q+d*k,accent);
     quad(a+d,q+d,q-d,a-d,steel);quad(b+d,r+d,r-d,b-d,belly);
     box(p+V{0,0,2.18f},.944f,.65f,3.4f,belly);
    }
    V p=skin(24.5f*s,.466f);box(p+V{0,-.367f,0},.176f,.93f,1.75f,accent);
    tank(p+V{0,-1.058f,0},.536f,3.249f);
   }
  }
 }

 // Dished hubs and splayed struts. Bomber wheels use modest radial detail,
 // since the two trucks and four nacelles remain visible on small cards.
 void compactWheel(V p,float r,float w){
  V x{w,0,0};
  rod(p-x*.31f,p+x*.31f,r,rubber,14,-1,false);
  for(float s:{-1.f,1.f}){
   rod(p+x*(s*.31f),p+x*(s*.49f),r,rubber,14,r*.828f);
   rod(p+x*(s*.49f),p+x*(s*.51f),r*.519f,steel,12);
   rod(p+x*(s*.513f),p+x*(s*.549f),r*.318f,0x414747,10);
   rod(p+x*(s*.549f),p+x*(s*.588f),r*.152f,silver,8);
  }
 }
 void leg(V root,float x,float z,float radius,bool paired=false){
  V centre{x,radius,z};
  float w=radius*.582f;
  for(int i=0;i<(paired?2:1);i++){
   V p=centre+V{paired?(i?1:-1)*w*.673f:0,0,0};
   if(heavy()||radius<.207f)compactWheel(p,radius,w);
   else wheel(p,radius,w);
  }
  V toe=centre+V{paired?0:(x<0?w:-w)*.826f,0,0};
  rod(centre,toe+V{paired?.021f:0,0,0},radius*.199f,steel,7);
  rod(root,toe,radius*.154f,silver,8);
  rod(root,blend(root,toe,.594f),radius*.217f,steel,9);
  if(std::abs(x)>.5f){
   V brace=root+V{-.54f*radius*(x<0?-1:1),0,.83f*radius};
   rod(brace,blend(root,toe,.568f),radius*.083f,steel,7);
   if(id!=Sentinel&&id!=Komet&&id!=Buff){
    V fore{0,0,-radius*.339f},back{0,0,radius*.719f},q=blend(root,toe,.748f);
    V d{(x<0?-1:1)*w*.276f,0,0};
    quad(root+d+fore,root+d+back,q+d+back,q+d+fore,light(belly,.89f));
    line(root+d+fore,q+d+fore,.013f,steel);
   }
  }
 }
 void wheels(){
  if(id==Komet){
   box({0,.389f,-.132f},.212f,.139f,2.499f,trim);
   rod({-.621f,.316f,0},{.621f,.316f,0},.081f,steel,8);
   for(float s:{-1.f,1.f})wheel({s*.542f,.316f,0},.316f,.151f);
   leg({0,.74f,2.119f},0,2.258f,.113f);return;
  }
  if(id==Buff){
   for(float s:{-1.f,1.f}){
    for(float z:{-5.775f,4.57f})leg({s*.807f,2.477f,z},s*1.064f,z+.36f,.718f,true);
    V p=skin(21.569f*s,.36f);
    leg(p,p.x,p.z+.469f,.35f);
   }
   return;
  }
  float track=1.657f,wz=prop?-.71f:.62f,r=.352f,tx=1.448f,y=wing.y;
  switch(id){
   case Emil:track=.995f;tx=.552f;wz=-.543f;r=.316f;break;
   case Jug:track=2.21f;tx=2.059f;wz=-.872f;r=.449f;break;
   case Zerstorer:track=tx=2.552f;wz=-1.019f;r=.432f;break;
   case Yak:track=1.481f;tx=1.688f;wz=-.754f;r=.321f;break;
   case Sentinel:track=.978f;tx=.323f;y=-.212f;wz=-.443f;r=.271f;break;
   case Schwalbe:track=1.526f;tx=1.768f;wz=.484f;r=.386f;break;
   case Thud:track=2.456f;tx=2.129f;wz=1.079f;r=.469f;break;
   case Fortress:track=tx=3.51f;wz=-1.935f;r=.671f;break;
   case Superfortress:track=tx=4.944f;wz=1.294f;r=.733f;break;
   default:break;
  }
  for(float s:{-1.f,1.f}){
   float z=wz+(prop?.621f:.29f);
   leg({s*tx,axis(z)+y+wing.rise*tx/wing.span,z},s*track,wz,r,id==Superfortress);
  }
  bool rear=prop&&id!=Superfortress;
  float z=rear?rings.back().z-(id==Fortress?2.77f:.726f):
    id==Superfortress?-8.832f:id==Thud?-5.519f:id==Schwalbe?-3.512f:-2.903f;
  r=id==Superfortress?.51f:id==Fortress?.328f:rear?.14f:id==Thud?.334f:.243f;
  leg({0,axis(z)+at(z).y-at(z).h*.824f,z+(rear?-.293f:.228f)},0,z,r,id==Superfortress||id==Thud);
 }
 void turret(float z,float r,bool top,bool forward){
  auto p=at(z);
  float a=top?1.f:-1.f;V spot{0,axis(z)+p.y+a*(p.h-.103f),z};
  V u{0,a*r,0};
  rod(spot,spot+u*.35f,r,steel,12);
  rod(spot+u*.35f,spot+u*.82f,r,id==Fortress?0x4e6b73:coat,12,r*.719f);
  rod(spot+u*.82f,spot+u*.95f,r*.719f,accent,12,r*.32f);
  for(float s:{-1.f,1.f}){
   V f=spot+u*.515f+V{r*s*.311f,0,0};
   rod(f,f+V{0,.245f*a,forward?-1.677f:1.677f},.036f,trim,7);
  }
 }
 void extras(){
  switch(id){
   case Emil:glazing(-.769f,.977f,.369f,.682f,.437f,true);rudder(0,.808f,4.497f,1.751f,1.664f,.093f,-.293f);break;
   case Zerstorer:glazing(-2.422f,1.674f,.521f,.872f,.574f,true,2);
    for(float s:{-1.f,1.f}){
     rudder(s*2.344f,1.059f,6.423f,1.65f,1.411f,.061f,-.429f);
     for(int j=0;j<2;j++)rod({s*(.106f+.124f*j),axis(-4.39f)+.197f,-4.31f},
        {s*(.106f+.124f*j),axis(-4.77f)+.198f,-4.951f},.03f,trim,7);
    }
    rod({0,axis(1.05f)+1.03f,1.05f},{0,axis(1.05f)+1.485f,2.106f},.034f,trim,7);break;
   case Komet:glazing(-2.187f,-.368f,.517f,.697f,.479f);rudder(0,1.063f,2.904f,1.947f,2.13f,.121f);break;
   case Schwalbe:glazing(-2.487f,-.119f,.471f,.694f,.662f);rudder(0,1.66f,5.051f,2.261f,2.482f,.166f);
    for(float s:{-1.f,1.f})for(int i=0;i<2;i++){
     V p=flank(s,-4.628f+i*.298f,.239f,.018f);
     rod(p,p+V{0,0,-.229f},.049f,trim,8);
    }break;
   case Jug:glazing(-1.131f,1.106f,.524f,.812f,.792f);rudder(0,1.247f,5.35f,2.35f,2.441f,.112f,-.145f);break;
   case Yak:glazing(-.889f,.972f,.404f,.687f,.503f);rudder(0,.963f,4.658f,1.617f,1.615f,.095f,-.19f);break;
   case Sentinel:glazing(-1.217f,1.228f,.395f,.816f,.284f,true,2);rudder(0,.678f,4.476f,1.644f,1.442f,.038f,-.135f);
    for(float s:{-1.f,1.f}){
     V low{s*.323f,1.015f,-.477f};
     for(float q:{.138f,.774f})rod(low,skin(s*2.943f,q)-V{0,.048f,0},.028f,accent,6);
     rod(low,{s*.399f,2.313f,-.727f},.027f,accent,6);
    }break;
   case Fortress:glazing(-5.417f,-2.977f,.922f,.732f,.716f,true);rudder(0,2.066f,12.686f,3.692f,5.94f,.024f);
    turret(-2.531f,.579f,true,true);turret(2.506f,.581f,false,false);
    for(float s:{-1.f,1.f}){
     float z=6.354f;
     auto p=[&](float f,float y){return flank(s,z+f,y,.029f);};
     quad(p(-.478f,-.201f),p(.454f,-.201f),p(.454f,.294f),p(-.478f,.294f),trim);
     rod(p(0,0),p(0,0)+V{.972f*s,.116f,.046f},.03f,trim,7);
    }break;
   case Superfortress:rudder(0,3.967f,17.418f,4.802f,7.113f,.12f);
    for(float z:{-6.881f,6.541f})turret(z,.635f,true,z<0);
    for(float z:{-6.511f,6.894f})turret(z,.602f,false,z<0);break;
   case Fresco:glazing(-3.297f,-.922f,.452f,.644f,.766f);rudder(0,1.586f,5.455f,2.448f,3.598f,.174f);break;
   case Thud:glazing(-6.78f,-4.233f,.491f,.847f,.649f);rudder(0,1.932f,8.031f,3.969f,5.241f,.218f);
    rod({0,2.911f,-4.891f},{0,2.914f,3.857f},.125f,accent,11,.203f);break;
   case Buff:glazing(-20.481f,-15.383f,1.507f,1.396f,1.167f,true);
    rudder(0,5.653f,21.411f,7.238f,10.213f,.252f);break;
  }
  if(id==Fortress||id==Superfortress||id==Buff){
   auto p=rings.back();
   for(float s:{-1.f,1.f}){
    V a{.121f*s,axis(p.z)+p.y,p.z};
    rod(a,a+V{0,.167f,1.285f},.038f,trim,8);
   }
  }
  if(id==Emil||id==Yak||id==Jug||id==Zerstorer){
   float z=id==Zerstorer?.51f:id==Jug?1.179f:.461f;
   V a{0,axis(z)+at(z).h,z},b=a+V{0,id==Jug?.989f:1.178f,.081f};
   rod(a,b,.023f,accent,6,.013f);
   if(id==Emil)for(float s:{-1.f,1.f})line({0,.747f,3.773f},skin(s*1.033f,.377f,true),.027f,steel);
   if(id==Emil||id==Yak)line(b,{0,id==Emil?2.406f:2.428f,id==Emil?4.146f:4.244f},.006f,trim);
   if(id==Zerstorer)for(float s:{-1.f,1.f})line(b,{s*2.344f,2.445f,6.1f},.008f,trim);
  }
 }
 void assemble(){
  plan();hull();
  for(float s:{-1.f,1.f}){foil(s);if(id!=Komet)foil(s,true);}
  extras();engines();wheels();
 }
};
