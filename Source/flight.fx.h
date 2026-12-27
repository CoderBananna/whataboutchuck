// Flight Deck scene shaders, GPL-2.0-or-later.
static const char flightShader[]=R"HLSL(
cbuffer Eye:register(b0){
 float4 right,up,look,position;
 float4 lens; // NDC scale XY and offset XY
 float4 floorUp; // world up in aircraft coordinates and observer altitude in m
 float4 east, north; // horizontal axes and ground position
 float4 screen; // 2/w, 2/h, sRGB conversion, layer
 float4 setup; // skin enabled, sight enabled, canvas W/H
 float4 fx;
 float4 aim,ink,sceneLens,limits,effects;
 float4 origins[32],masks[32],solar;
};
struct V {float3 pos:POSITION; float2 uv:TEXCOORD;float4 color:COLOR;float tex:TYPE;float3 delta:DELTA;};
struct P {float4 pos:SV_POSITION; float2 uv:TEXCOORD;float4 color:COLOR;nointerpolation float tex:TYPE;float3 ray:RAY;};
Texture2D instruments:register(t4);
Texture2D footprints:register(t5);
Texture2DArray terrainAtlas:register(t6);
SamplerState wrapGround:register(s1);
Texture2D panel:register(t0);
Texture2D metal:register(t1);
Texture2D paint:register(t2);
Texture2D cabinSurface:register(t3);
SamplerState filtering:register(s0);
float3 outputSpace(float2 pixel,float3 c){
 if(effects.w>0){
  // Use the same disc for the sky, aircraft, cabin and HUD. When
  // the disc goes behind the viewer, only diffuse afterglow remains.
  float2 delta=(pixel-solar.xy)*solar.zw;
  float hot=solar.z>0?exp2(-11.*dot(delta,delta)):0.;
  c=lerp(c,float3(1,.977,.866),effects.w*(.49+.46*hot));
 }
 if(effects.y>0){
  float2 tangent=((pixel*screen.xy-1)*float2(1,-1)-lens.zw)/max(.001,lens.xy);
  float closing=smoothstep(0.,1.,effects.y);
  float aperture=lerp(1.55,.055,closing);
  c*=1-closing*smoothstep(aperture*.55,aperture,length(tangent));
 }
 c=lerp(c,float3(1,.016,.008),effects.x);
 c*=1-saturate(fx.x);
 if(screen.z<.5)return saturate(c);
 c=saturate(c);
 return lerp(c/12.92,pow((c+.055)/1.055,2.4),step(.04045,c));
}
P planeVS(V v) {
 P o;float3 q=v.pos-position.xyz+v.delta*setup.z;
 if(screen.w==1.25){
  // Binocular flight readouts only. Move each cluster to the edge
  // of the shared safe area, preserving letter shapes and eye relief.
  float2 anchor=v.uv*float2(aim.x,v.uv.y>0?aim.y:aim.z);
  q.xy=v.pos.xy*aim.w+anchor*v.pos.z-position.xy;
 }
 if(screen.w<-.5&&screen.w>-1.5){
  float3 delta=v.pos-float3(east.w,floorUp.w,north.w);
  q=delta.x*east.xyz+delta.y*floorUp.xyz+delta.z*north.xyz-position.xyz;
 }
 float3 p=float3(dot(q,right.xyz),dot(q,up.xyz),dot(q,look.xyz));
 // Reversed Z and a floating-point buffer preserve runway markings at altitude.
 o.pos=float4(p.xy*lens.xy+p.z*lens.zw,.032,p.z);
 o.color=v.color; o.uv=v.uv; o.tex=v.tex; o.ray=q;
 // 35, 36 and 38 mark a departing store, motor and wake. The desktop
 // world may be zoomed independently of the cockpit. Use the same
 // airframe lens at the wing and smoothly hand off to the outside view.
 if(v.tex==35||v.tex==36||v.tex==38){
  o.tex=v.tex==35?0:(v.tex==38?37:7);
  if(sceneLens.x>0){
   float4 opt=lerp(sceneLens,lens,smoothstep(7.,57.,length(q)));
   o.pos.xy=p.xy*opt.xy+p.z*opt.zw;
  }
 }
 // 31,32,33 are camera-facing target brackets, edge cue and labels.
 // v.pos is the tracked aircraft origin. Its offset in model space is
 // identical to the aircraft's. Only glyph size is in screen units.
 if(v.tex>=31&&v.tex<=33){
  float2 pos=p.xy*lens.xy/max(.032,abs(p.z))+lens.zw;
  float2 limit=float2(.945,.91);
  bool inside=p.z>.032&&all(abs(pos)<limit);
  if(v.tex==32){
   if(inside)o.color.a=0;
   float2 d=pos-lens.zw;
   if(dot(d,d)<.00000001)d=float2(0,1);
   float2 side=limit-sign(d)*lens.zw;
   float2 times=side/max(float2(.00001,.00001),abs(d));
   pos=clamp(lens.zw+d*min(times.x,times.y),-limit,limit);
  }else if(!inside)o.color.a=0;
  o.pos=float4(pos+v.uv*float2(2,-2),.5,1);
 }
 return o;
}
[maxvertexcount(4)]
void lineGS(line P pts[2],inout TriangleStream<P> stream){
 P a=pts[0],b=pts[1];
 if(a.pos.w<.035 && b.pos.w<.035)return;
 if(a.pos.w<.035){
  float t=(.035-a.pos.w)/(b.pos.w-a.pos.w);
  a.pos=lerp(a.pos,b.pos,t);a.ray=lerp(a.ray,b.ray,t);
 }
 if(b.pos.w<.035){
  float t=(.035-b.pos.w)/(a.pos.w-b.pos.w);
  b.pos=lerp(b.pos,a.pos,t);b.ray=lerp(b.ray,a.ray,t);
 }
 float2 d=(b.pos.xy/b.pos.w-a.pos.xy/a.pos.w)/screen.xy;
 float mag=length(d);
 if(mag<.1)return;
 float2 n=float2(-d.y,d.x)/mag*screen.xy;
 float size=clamp(.48+1300./max(1200.,min(a.pos.w,b.pos.w)),.5,1.60);
 if(screen.w>.5)size=.74;
 a.pos.z*=1.00035;b.pos.z*=1.00035;
 P p=a;p.pos.xy-=n*size*p.pos.w;stream.Append(p);
 p=a;p.pos.xy+=n*size*p.pos.w;stream.Append(p);
 p=b;p.pos.xy-=n*size*p.pos.w;stream.Append(p);
 p=b;p.pos.xy+=n*size*p.pos.w;stream.Append(p);
}
static const float3 horizon=float3(.84,.922,.92);
float fog(float d){return limits.w*saturate(1-exp2(-d*.000030));}
float field(float2 p);
float puff(float2 p){
 float2 f=frac(p),k=floor(p);
 f=f*f*(3-2*f);
 return lerp(lerp(field(k),field(k+float2(1,0)),f.x),
             lerp(field(k+float2(0,1)),field(k+1),f.x),f.y);
}
// Black stipple in the original has 50% coverage. Apply once at the
// receiving point, preserving runway markings and the colour of each roof.
// The same map coordinates work on the implicit grass plane and real meshes.
float shade(float2 where,float h){
 if(limits.x<.5)return 1;
 float pixel=max(length(ddx(where)),length(ddy(where)));
 float opacity=0;
 [loop] for(int i=0;i<(int)limits.x;i++){
  float4 centre=origins[i];
  float2 v=where-centre.xy;
  if(any(abs(v)>centre.ww)||h>centre.z)continue;
  float4 m=masks[i];
  float2 local=float2(dot(v,m.xy),dot(v,float2(-m.y,m.x)));
  if(any(abs(local)>.482))continue;
  float area=pixel*length(m.xy);
  float lod=clamp(log2(max(1.,1024.*limits.y*area)),0.,4.);
  float a=footprints.SampleLevel(filtering,m.zw+limits.y*local,lod).r;
  opacity=max(opacity,a*(1.-smoothstep(.12,.60,area)));
 }
 return 1.-.50*opacity;
}
float4 terrainPS(P p):SV_TARGET {
 float4 c=p.color;
  // One two-sided bridge deck. Its underside was a coincident black polygon.
  if(p.tex>=44)c.rgb*=terrainAtlas.Sample(wrapGround,float3(p.uv,p.tex-44)).rgb;
  if((p.tex==43||p.tex==44)&&dot(p.ray,floorUp.xyz)>0)c.rgb=0;
  if(p.tex>=42&&limits.x>.5){
   float3 pt=p.ray+position.xyz;
   c.rgb*=shade(float2(dot(pt,east.xyz)+east.w,dot(pt,north.xyz)+north.w),dot(pt,floorUp.xyz)+floorUp.w);
  }
 float d=length(p.ray);
 c.rgb=lerp(lerp(c.rgb,horizon,fog(d)),float3(.89,.925,.948),setup.w);
 return float4(outputSpace(p.pos.xy,c.rgb),c.a);
}
float4 material(P p):SV_TARGET {
 float4 c=p.color;
 if(p.tex>=44)c.rgb*=terrainAtlas.Sample(wrapGround,float3(p.uv,p.tex-44)).rgb;
 if(p.tex==34){
  // The actual combiner triangles form the aperture. Reconstruct the
  // collimated ray using the world zoom, while the mounting frame and
  // bevels use the cockpit projection. Translation shifts the glass
  // beneath the reticle just as it does in the two eyes of a reflector.
  if(setup.y>.5){
   float3 q=float3(dot(p.ray,right.xyz),dot(p.ray,up.xyz),dot(p.ray,look.xyz));
   float2 xy=(q.xy/max(.0001,q.z)*lens.xy+lens.zw-sceneLens.zw)/sceneLens.xy;
   float3 ray=look.xyz+xy.x*right.xyz+xy.y*up.xyz;
   float2 axis=ray.xy/max(.0001,ray.z);
   float2 xy0=abs((axis-aim.xy)/aim.zw);
   float2 box=float2(abs(xy0.x-4.5)-2.,xy0.y-.36);
   float d=max(box.x,box.y);
   if(fx.w>.5)d=min(d,abs(length((axis-fx.yz)/aim.zw)-2.16)-.37);
   float aa=clamp(fwidth(d)*.6,.09,1.);
   float sharp=1-smoothstep(-aa,aa,d);
   float outline=1-smoothstep(.30-aa,.30+aa,d);
   if(ray.z>0&&outline>0){
    float3 dark=dot(ink.rgb,float3(.3,.6,.1))<.32?float3(.9,.95,.9):float3(.05,.07,.07);
    float a=outline*.86+.14*sharp;
    float alpha=a+(1-a)*c.a;
    c.rgb=(lerp(dark,ink.rgb,sharp)*a+c.rgb*c.a*(1-a))/max(.0001,alpha);
    c.a=alpha;
   }
  }
  return float4(outputSpace(p.pos.xy,c.rgb),c.a);
 }
 if(p.tex>=31&&p.tex<=33)return float4(outputSpace(p.pos.xy,c.rgb),c.a);
 if(p.tex==30)return float4(outputSpace(p.pos.xy,instruments.Sample(filtering,p.uv).rgb),c.a);
 if(p.tex==1||p.tex==3)c.rgb*=panel.Sample(filtering,p.uv).rgb;
 if(p.tex==2){
  float4 layer=metal.Sample(filtering,p.uv);
  if(screen.w< -1.5)c.rgb*=layer.rgb;
  else{c*=layer;clip(c.a-.06);}
 }
 if(screen.w< -1.5){
  float3 pt=position.xyz+p.ray;
  float3 normal=normalize(cross(ddy(p.ray),ddx(p.ray))+float3(0,1e-8,0));
  float3 sun=float3(.75,.54,.38);
  if(screen.w< -2.5){
   if(p.tex==0)c.rgb*=.74+.35*abs(dot(normal,sun));
   return float4(outputSpace(p.pos.xy,c.rgb),c.a);
  }
  float planeLight=.15+.85*abs(dot(normal,sun));
  float band=smoothstep(.6,.95,sin((pt.x-pt.y*1.36+pt.z*.46)*1.42))*(1-smoothstep(25.,48.,pt.z));
  float dust=saturate(abs(pt.z)*.002);
  if(p.tex==7){
   float2 g=pt.xz*.9;
   float detail=puff(g*5)*.05+puff(g*.43)*.11;
   float s=pow(saturate(dot(reflect(normalize(p.ray),normal),sun)),11.);
   c.rgb=float3(.212,.249,.263)+detail+float3(.42,.286,.14)*(band*.56+s);
  }else if(p.tex==9)c.rgb*=.85+.22*puff(pt.xz*float2(9,122));
  else if(p.tex==0){
   float3 warm=float3(1.,.79,.51)*(.26+.31*band);
   c.rgb*=float3(.61,.69,.82)+planeLight*warm;
   c.rgb=lerp(c.rgb,float3(.95,.73,.45),dust);
  }
  return float4(outputSpace(p.pos.xy,lerp(c.rgb,float3(.018,.028,.044),setup.z)),c.a);
 }
 if(p.tex==4&&setup.x>.5){
  float4 paintColor=paint.Sample(filtering,p.uv);
  c.rgb=lerp(c.rgb,paintColor.rgb,paintColor.a*.84);
 }
 if(p.tex>=10&&p.tex<30&&setup.x>.5){
  float4 layer=paint.Sample(filtering,p.uv);
  float shade=.345+.655*max(c.r,max(c.g,c.b));
  c.rgb=lerp(c.rgb,layer.rgb*shade,layer.a);
 }
 if(p.tex==6){
  float4 mat=cabinSurface.Sample(filtering,p.uv);
  c.rgb*=lerp(float3(1,1,1),mat.rgb,mat.a);
 }
 if(p.tex==39){
  // A tight luminous core, cooler diffusing sheath and fine broken edge.
  // UVs travel with the simulated stream, including during a head turn.
  float n=.65*puff(p.uv*float2(1.7,1.4))+.35*puff(p.uv*float2(5.,4.7));
  float r=abs(p.uv.x+.056*(n-.5));
  float core=exp2(-17.*r*r);
  c.a*=(.42*(1.-smoothstep(.08,1.,r))+.58*core)*(.87+.18*n);
  c.rgb=lerp(c.rgb,float3(1.,1.,.99),core);
 }
 if(p.tex==40){
  // Shallow pressure cloud. The two phase channels are sin/cos of
  // simulation time, so the aft-moving folds wrap cleanly on a pause.
  float2 phase=2.*c.rg-1.;
  float2 uv=p.uv;
  float2 eddy=phase.yx*float2(1.2,.28);
  float n=puff(uv*float2(8.,2.)+eddy);
  float streak=puff(uv*float2(27.,3.7)+eddy.yx);
  float wave=6.2831853*(uv.y+.19*streak+.13*n);
  float flow=.5+.5*dot(float2(cos(wave),sin(wave)),phase);
  float x=abs(uv.x)+.10*(streak-.5);
  c.a*=smoothstep(.0,.17,uv.y)*(1.-smoothstep(.28,.98,uv.y))
       *(1.-smoothstep(.36,1.,x))*(.23+.46*n+.36*streak+.31*flow);
  c.rgb=lerp(float3(.79,.89,.96),float3(.99,1.,1.),n);
 }
 if(p.tex==42){
  // Muzzle jet. Local UVs and a per-barrel phase shared between the eyes.
  float2 st=p.uv;
  float phase=c.r*37.;
  float a=puff(st*float2(4.7,2.6)+phase);
  float b=puff(st*float2(12.,4.3)-phase);
  float heat=.72*a+.28*b;
  float v=st.y;
  float across=abs(st.x+.29*(a-.5)*v);
  float r=across/(.17+.57*sin(3.14159*v)+.34*heat);
  float tongue=1.-smoothstep(.53,.99,v+.39*(.5-heat));
  float bright=exp2(-5.*r*r)*(1.-smoothstep(.25,.91,v));
  c.rgb=lerp(float3(1.,.18,.012),float3(1.,.79,.21),saturate(heat+.56*bright));
  c.rgb=lerp(c.rgb,float3(1.,1.,.9),smoothstep(.13,.9,bright));
  c.a*=tongue*(1.-smoothstep(.27,1.,r));
 }
 if(p.tex==41){
  // A short, diffuse filament of condensation on the wing. Keep its
  // edges less regular than the distinct, tightly rolled tip vortex.
  float n=.7*puff(p.uv*float2(2.3,1.7))+.3*puff(p.uv*float2(5.8,3.1));
  float r=abs(p.uv.x+.13*(n-.5));
  c.a*=(.56*exp2(-8.*r*r)+.44*(1.-smoothstep(.1,1.,r)))*(.73+.41*n);
  c.rgb=lerp(c.rgb,float3(1.,1.,1.),.6*n);
 }
 if(p.tex==37){
  // Soft edges and small eddies in launch-time coordinates. The ribbon
  // fades in geometry time, not in headset presentation time.
  float n=.63*puff(p.uv*float2(2.2,2.6))+.37*puff(p.uv*float2(6.,9.));
  float r=abs(p.uv.x)+.29*(n-.5);
  c.a*=(1-smoothstep(.14,1.,r))*(.75+.25*n);
  c.rgb*=.86+.19*n;
 }
 if(p.tex==5||p.tex==7){
  float2 uv=p.uv;
  float detail=.54*puff(uv*4+float2(11.6,6.7))+.29*puff(uv*9)+.17*puff(uv*20);
  float r=length(uv*float2(1.,1.14))+.34*(detail-.5);
  clip(1-length(uv));
  c.a*=1-smoothstep(.33,.95,r);
  if(p.tex==5)c.rgb=lerp(float3(.77,.84,.87),float3(1,1,1),saturate(.63+.74*uv.y+.43*(.5-detail)));
 }
 if(screen.w<.5){
  float d=length(p.ray);
  c.rgb=lerp(lerp(c.rgb,horizon,fog(d)),float3(.89,.925,.948),setup.w);
 }
 return float4(outputSpace(p.pos.xy,c.rgb),c.a);
}
struct ScreenPoint {float4 pos:SV_POSITION;float3 ray:RAY;float2 uv:TEXCOORD;};
ScreenPoint skyVS(uint id:SV_VertexID){
 ScreenPoint o;
 float2 corner=float2((id<<1)&2,id&2)*2-1;
 o.pos=float4(corner,0,1);o.uv=corner*float2(.5,-.5)+.5;
 float2 xy=(corner-lens.zw)/lens.xy;
 o.ray=look.xyz+xy.x*right.xyz+xy.y*up.xyz;
 return o;
}
float4 blitPS(ScreenPoint p):SV_TARGET{
 float2 uv=p.uv;
 if(setup.w>.5)uv=(floor(uv*setup.xy)+.5)/setup.xy;
 float3 rgb=panel.SampleLevel(filtering,uv,0).rgb;
 if(setup.z>.5){
  float4 h=metal.SampleLevel(filtering,p.uv,0);
  float a=max(max(max(h.r,h.g),h.b),h.a);
  rgb=lerp(rgb,h.rgb*(1-saturate(fx.x)),saturate(a*3.5));
 }
 return float4(rgb,1);
}
float field(float2 p){
 float2 k=floor(p);
 return frac(52.982*frac(dot(k,float2(.06711,.005838))));
}
float4 skyPS(ScreenPoint p):SV_TARGET {
 if(screen.w< -3.5)return float4(0,0,0,1);
 if(screen.w< -2.5)return float4(outputSpace(p.pos.xy,float3(.951,.962,.969)),1);
 float3 ray=normalize(p.ray);
 if(screen.w>1.5){
  // A single plane in front of the seated pilot for maps, menus and VGA.
  float3 hit=position.xyz+ray*((1.55-position.z)/max(.001,ray.z));
  float2 uv=hit.xy*float2(.56,-.7466667)+.5;
  float3 flat=panel.SampleLevel(filtering,saturate(uv),0).rgb;
  if(ray.z<=0||any(uv<0)||any(uv>1))flat=float3(.025,.044,.065);
  return float4(outputSpace(p.pos.xy,flat),1);
 }
 if(screen.w< -1.5){
  float3 sky=lerp(float3(1,.82,.55),float3(.16,.43,.66),smoothstep(-.12,.46,ray.y));
  float2 wind=ray.xz/max(.08,ray.y+.084)*.49+float2(setup.w*.012,0);
  float cloud=smoothstep(.56,.84,.66*puff(wind)+.24*puff(wind*3)+.1*puff(wind*8));
  sky=lerp(sky,float3(1,.907,.774),cloud*.53*smoothstep(.03,.21,ray.y));
  float glow=pow(saturate(dot(ray,normalize(float3(.38,.175,1)))),120.);
  sky+=float3(1,.76,.38)*glow;
  return float4(outputSpace(p.pos.xy,lerp(sky,float3(.018,.028,.044),setup.z)),1);
 }
 float sy=dot(ray,floorUp.xyz);
 float3 sky=lerp(horizon,float3(.006,.559,.883),1-limits.w*exp2(-max(0.,sy)*19.));
 // SUN.PNT is directly overhead. Angular coordinates keep the disc at
 // infinity, independent of eye offset, bank and head translation.
 float sunRadius=length(ray-floorUp.xyz);
 float penumbra=max(.0002,fwidth(sunRadius));
 if(limits.z>.5){
  sky+=float3(.33,.26,.13)*exp2(-sunRadius*19.);
  sky=lerp(saturate(sky),float3(1.,.995,.91),1-smoothstep(.010-penumbra,.010+penumbra,sunRadius));
 }
 float distance=max(1.,floorUp.w+dot(position.xyz,floorUp.xyz))/max(.00001,-sy);
 float2 groundPos=(float2(east.w,north.w)+float2(dot(position.xyz,east.xyz),dot(position.xyz,north.xyz)))+
                   distance*float2(dot(ray,east.xyz),dot(ray,north.xyz));
 // Low contrast, world-anchored colour variation across the otherwise flat base.
 // This creates no objects or physical surfaces. Fade away below pixel scale.
 float2 block=groundPos*float2(.0011,.00155);
 float k=.52*field(block)+.48*field(block*float2(1.28,.65)+float2(48.31,173.1))-.50;
 float fade=1-smoothstep(.08,.55,max(fwidth(block.x),fwidth(block.y)));
 float3 ground=float3(.461,.694,.012)+k*float3(.083,.055,.022)*fade;
 // Short, medium and field-size patterns travel at the true map rate.
 // Limit the subpixel bands using the actual viewport footprint.
 float footprint=max(length(ddx(groundPos)),length(ddy(groundPos)));
 float lanes=field(groundPos*float2(.118,.054))-.5;
 float tufts=field(groundPos*float2(.68,.54))-.5;
 ground+=(lanes*.058*(1-smoothstep(1.7,10.,footprint))+
          tufts*.044*(1-smoothstep(.23,1.75,footprint)))*float3(.83,1.,.4);
 // Tile at a fixed world scale beneath the local scenery. Use the eye's
 // footprint to filter the grass, including near the skyline.
 if(ink.w>0){
  float3 grass=terrainAtlas.Sample(wrapGround,float3(groundPos/36.,ink.w)).rgb;
  ground*=lerp(float3(1,1,1),grass,.72*(1-smoothstep(.8,4.,footprint)));
 }
 // Optional 81 ground reference points. Double spacing at the four
 // original altitude breaks. Keep their centres fixed in the world.
 if(effects.z>.5 && floorUp.w<9144.){
  float interval=312.1152*exp2(dot(step(float4(304.8,609.6,1219.2,2438.4),floorUp.w),float4(1,1,1,1)));
  float2 cell=floor(groundPos/interval+.5);
  float2 span=abs(cell-floor(float2(east.w,north.w)/interval+.5));
  if(max(span.x,span.y)<=4){
   float radius=length(groundPos-cell*interval)/max(.04,footprint);
   ground=lerp(ground,float3(.17,.23,.12),.85*(1-smoothstep(.7,1.65,radius)));
  }
 }
 ground*=shade(groundPos,0.);
 ground=lerp(ground,horizon,fog(distance));
 return float4(outputSpace(p.pos.xy,lerp(sy>=0?sky:ground,float3(.89,.925,.948),setup.w)),1);
}

)HLSL";

