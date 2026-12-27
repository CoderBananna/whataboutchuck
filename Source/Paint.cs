// Optional period-inspired markings, GPL-2.0-or-later. Compile with csc /r:System.Drawing.dll.
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;
using System.IO;
class Paint {
 static int Byte(int x){return Math.Min(255,Math.Max(0,x));}
 static int Mark(int c,int x,int y,double radius,bool star){
    double angle=Math.Atan2(x,-y),d=Math.Sqrt(x*x+y*y)/radius;
    double r=1-Math.Abs(Math.IEEERemainder(angle,Math.PI*.4))*.96;
    if(star){if(d<r)return d<r*.91?0xc3221a:0xf8df99;}
    else{
     if(Math.Abs(x)<radius*1.79 && Math.Abs(y)<radius*.38)c=Math.Abs(y)<radius*.25?0xf7f3e8:0x102444;
     if(d<1)c=0x102444;
     if(d<r*.85)c=0xfcf7ec;
    }
    return c;
 }

 // Projected aircraft sheets. Each layout is fitted to an airframe, including
 // its propeller arc and wheel extents. All coordinates are in atlas pixels.
 // The side strip starts at y=384. Factors below keep roundels circular once
 // the non-square projection on each model is taken into account.
 enum Nation { US, Germany, Korea, Vietnam }
 sealed class Scheme {
  public readonly string id;
  readonly Nation country;
  readonly int top,shade,belly,accent;
  readonly float ratio,profile,centre;
  readonly bool alloy,jet;
  // Wing stations (distance from centre, leading and trailing edge).
  readonly int[] chord;
  Graphics g;
  const int cream=0xfff8e5,navy=0x172c46,black=0x141c23,red=0xc43327;
  public Scheme(string name,Nation flag,int coat,int dark,int lower,int trim,
                float planAspect,float sideAspect,int axis,params int[] wing) {
   id=name;country=flag;top=coat;shade=dark;belly=lower;accent=trim;
   ratio=planAspect;profile=sideAspect;centre=axis;chord=wing;
   alloy=name=="p47"||name=="b29";
   jet=name=="f105"||name=="b52"||name=="mig17"||name=="me262";
  }
  static Color Colour(int c,int a){return Color.FromArgb(a,c>>16,c>>8&255,c&255);}
  void Box(int c,float x,float y,float w,float h,int a=255){
   using(var brush=new SolidBrush(Colour(c,a)))g.FillRectangle(brush,x,y,w,h);
  }
  void Disc(int c,float x,float y,float r,float k=1,int a=255){
   using(var brush=new SolidBrush(Colour(c,a)))g.FillEllipse(brush,x-r,y-r*k,2*r,2*r*k);
  }
  void PenLine(int c,float x,float y,float u,float v,float width=1,int a=255){
   using(var pen=new Pen(Colour(c,a),width))g.DrawLine(pen,x,y,u,v);
  }
  void Seam(float x,float y,float u,float v,bool join=false){
   float dx=Math.Abs(u-x)<Math.Abs(v-y)?1:0,dy=1-dx;
   PenLine(cream,x+dx,y+dy,u+dx,v+dy,.8f,48);
   PenLine(black,x,y,u,v,join?1.5f:.85f,join?172:95);
   int n=(int)(Math.Sqrt((u-x)*(u-x)+(v-y)*(v-y))/5);
   for(int i=1;i<n;i++){
    float t=(float)i/n;
    Disc(black,x+2*dx+t*(u-x),y+2*dy+t*(v-y),.61f,1,103);
   }
  }
  void Label(string text,float x,float y,float w,float h,int c){
   using(var path=new GraphicsPath()){
    // Limit the text to its painted bounds, independent of font metrics.
    path.AddString(text,FontFamily.GenericSansSerif,(int)FontStyle.Bold,32,PointF.Empty,StringFormat.GenericTypographic);
    RectangleF b=path.GetBounds();
    using(var fit=new Matrix(w/b.Width,0,0,h/b.Height,x-w/2-b.X*w/b.Width,y-h/2-b.Y*h/b.Height)){
     path.Transform(fit);
    }
    using(var brush=new SolidBrush(Colour(c,249)))g.FillPath(brush,path);
   }
  }
  void Star(float x,float y,float r,float k,int c){
   PointF[] p=new PointF[10];
   for(int i=0;i<10;i++){
    double t=i*Math.PI/5;float d=(i%2==0)?r:r*.382f;
    p[i]=new PointF(x+d*(float)Math.Sin(t),y-k*d*(float)Math.Cos(t));
   }
   using(var brush=new SolidBrush(Colour(c,255)))g.FillPolygon(brush,p);
  }
  void Badge(float x,float y,float r,float k){
   float h=r*k;
   switch(country){
    case Nation.Germany:
     // Straight cross with a keyline. The tapered wings use the same
     // centres as the old polygon roundels on the three larger fighters.
     Box(cream,x-r,y-.38f*h,r*2,h*.76f);Box(cream,x-.38f*r,y-h,r*.76f,h*2);
     Box(black,x-r,y-.23f*h,r*2,h*.46f);Box(black,x-.23f*r,y-h,r*.46f,h*2);
     break;
    case Nation.Korea:
     Disc(navy,x,y,r,k);Disc(cream,x,y,r*.92f,k);
     Disc(red,x,y,.8f*r,k);Disc(cream,x,y,.73f*r,k);Star(x,y,.71f*r,k,red);
     break;
    case Nation.Vietnam:
     Box(red,x-1.72f*r,y-.39f*h,3.44f*r,.78f*h);
     Box(0xffcc3c,x-1.63f*r,y-.27f*h,3.26f*r,.54f*h);
     Disc(red,x,y,r,k);Star(x,y,r*.88f,k,0xffd241);
     break;
    default:
     if(id!="b17"){
      Box(navy,x-1.88f*r,y-.4f*h,r*3.76f,h*.8f);
      Box(cream,x-1.76f*r,y-.29f*h,r*3.52f,h*.58f);
      if(jet||id=="b29")Box(red,x-1.76f*r,y-.1f*h,r*3.52f,h*.20f);
     }
     Disc(navy,x,y,r,k);Star(x,y,.91f*r,k,cream);break;
   }
  }
  void Flank(string number,float x,float y,float r,float numberX,float w,int ink){
   Badge(x,y,r,profile);
   Label(number,numberX,y,w,Math.Min(17,r*profile*1.26f),ink);
  }
  void WingBadge(float s,float v,float r){
   if(id=="b52"||id=="f105"){
    // Keep the bars on the swept outer wing. Scale *after* rotating in
    // aircraft coordinates so the star is still round in plan view.
    GraphicsState local=g.Save();
    g.TranslateTransform(256-s,v);
    g.ScaleTransform(1,ratio);
    g.RotateTransform(id=="b52"?-30:-40);
    Badge(0,0,r,1);
    g.Restore(local);
    return;
   }
   Badge(256-s,v,r,ratio);
   if(country!=Nation.US)Badge(256+s,v,r,ratio);
  }
  void Fin(string code,float x,float y,float w,int ink){
   Label(code,x,y,w,w*.32f,ink);
   PenLine(ink,x-w*.5f,y+w*.245f,x+w*.5f,y+w*.245f,1,185);
  }
  static int Mix(int a,int b,double f){
   f=Math.Min(1,Math.Max(0,f));double e=1-f;
   return ((int)((a>>16)*e+(b>>16)*f)<<16)|((int)((a>>8&255)*e+(b>>8&255)*f)<<8)|(int)((a&255)*e+(b&255)*f);
  }
  int Coat(bool side,int x,int y){
   int d=Math.Abs(x-256);
   double z=side?(504-x)*(368.0/496)+8:y;
   double t=side?y-centre:x-256;
   // Match dorsal paint, theatre bands and anti-glare panels at the
   // projection boundary. Softer disruptive paint on the Vietnam machines.
   int c=top;
   if(country==Nation.Germany){
    if(side){
     double demarcation=centre-8+2*Math.Sin(x*.066)+2*Math.Sin(x*.19);
     double mottles=Math.Sin(x*.284+y*.13)+Math.Cos(x*.091-y*.34)+.63*Math.Cos(x*.4+y*.33);
     c=Mix(shade,top,.47+Math.Sin(z*.065));
     c=Mix(c,belly,(y-demarcation+2)*.13+Math.Min(0,mottles*.31));
    }else{
     double a=(x+64-y*.49)/110,b=(y+31+x*.47)/109;
     c=((int)Math.Floor(a)+(int)Math.Floor(b))%2==0?top:shade;
    }
   }else if(id=="mig17"||id=="yak9"||id=="b52"||id=="f105"){
    double blotch=Math.Sin(z*.04+.75*Math.Sin(t*.07))+Math.Cos(t*.049+z*.027)
      +.6*Math.Cos(t*.075-z*.028)+.13*Math.Sin(.11*t+.31*z);
    c=Mix(shade,top,blotch*4+.8);
    if(id=="b52"||id=="f105")c=Mix(c,accent,(blotch-1.1)*4);
    if(side)c=Mix(c,belly,(y-centre-1)*.5+Math.Sin(x*.087));
   }else if(side){
    c=Mix(top,belly,(y-centre-3)*.28);
   }
   switch(id){
    case "b17":if((side&&x<119&&y<24)||(!side&&d>231))c=accent;break;
    case "b29":if(side&&x<107&&y<24)c=accent;break;
    case "b52":if(z<26||side&&y<71&&x<116)c=0x232a2c;break;
    case "f105":if(z<47)c=0x2d3034;if(z>344&&(side?y>80:d<20))c=0x656766;break;
    case "l5":
     if(!side&&d>=76&&d<121)c=(d>=91&&d<106)?black:cream;
     if(side&&x<92&&y<18)c=accent;break;
    case "me109":if(z<63||(!side&&d>218)||side&&x<68&&y<48)c=accent;break;
    case "me110":if(z>277&&z<298&&(side||d<=20))c=cream;break;
    case "me163":if(z<53||side&&y<19)c=accent;break;
    case "me262":if(z>279&&z<302&&(side||d<=21))c=accent;break;
    case "mig17":if(z<17)c=0x9eaab0;if(!side&&z>30&&z<94&&d<14&&d<.47*(z-27)&&d<.43*(96-z))c=0x476274;if(z>283&&(side?y>79:d<16))c=0x5c6268;break;
    case "p47":
     if(z<53&&(side||d<31)){
      int row=side?y/11:(x+8)/12;
      c=((int)Math.Floor(z/13)+row)%2==0?accent:cream;
     }else if(z<99&&(side?y<61:d<18))c=shade;
     if(z>=232&&z<271&&(side||d<23))c=(z<245||z>=258)?cream:black;
     if(side&&y<20&&x<96||!side&&d>231)c=accent;
     if(!side&&d>=56&&d<131&&y<225)c=((d-56)/15)%2==0?cream:black;
     break;
    case "yak9":if(z<50||(!side&&d>228)||(side&&y<17&&x<98))c=accent;break;
   }
   return c;
  }


  // Leading edge, hinge, access covers and countersunk fasteners. Split
  // swept wings at the crank so the hinge follows the full trailing edge.
  void Panels(){
   int pitch=jet?26:23;
   
   for(int i=3;i<chord.Length;i+=3){
    float a=chord[i-3],b=chord[i];
    float lead=chord[i-2],end=chord[i-1],lead2=chord[i+1],end2=chord[i+2];
    float l1=lead+(end-lead)*.17f,l2=lead2+(end2-lead2)*.17f;
    float h1=end-(end-lead)*.22f,h2=end2-(end2-lead2)*.22f;
    Seam(a,l1,b,l2);
    Seam(a,h1,b,h2,true);
    PenLine(cream,a,lead+2,b,lead2+2,1.3f,98);
    PenLine(black,a,end-1,b,end2-1,1.4f,103);
    for(int sx=pitch;sx<b;sx+=pitch)if(sx>=a){
     float t=(sx-a)/(b-a);
     float y1=lead+(lead2-lead)*t,y2=end+(end2-end)*t;
     float h=h1+(h2-h1)*t;
     bool gap=sx/pitch==6;
     Seam(sx,y1,sx,gap?h:y2);
     if(gap)Seam(sx,h,sx,y2,true);
     Box(black,sx-1.4f,h-1,4,2.6f,150);
     if(sx/pitch==4||sx/pitch==9){
      float size=3+(jet?0:.7f),y=(y1+y2)*.5f;
      Disc(cream,sx-9,y+.5f,size,ratio,92);
      Disc(black,sx-9,y,size,ratio,209);
      Disc(sx/pitch==4?red:shade,sx-9,y,size-.95f,ratio);
     }
    }
   }
   // Fuel access, a short row of stencil marks and a landing light.
   float near=chord[0]+.12f*(chord[3]-chord[0]);
   float yRoot=chord[1]+.12f*(chord[4]-chord[1]);
   for(int i=0;i<3;i++)PenLine(cream,near,yRoot+14+i*2,near+10-i*3,yRoot+14+i*2,.95f,158);
   PenLine(black,near+19,yRoot+4,near+28,yRoot+6,3.2f,183);
   PenLine(cream,near+20,yRoot+4,near+26,yRoot+5,1.3f,218);
   if(id=="mig17")foreach(int s in new[]{87,144,193}){
    float y=s<118?63+(s-38)*1.1f:152+(s-118)*.70f;
    float v=s<118?192:192+(s-118)*.86f;
    PenLine(black,s,y,s,v,3,177);PenLine(cream,s-1,y,s-1,v,1,193);
   }
   if(id=="b52"||id=="b29"||id=="b17"||id=="me110"||id=="me262"){
    if(id=="b52"){Pod(92,101,146,10);Pod(161,144,187,10);}
    if(id=="b29"){Pod(48,85,162,8);Pod(112,99,161,9);}
    if(id=="b17"){Pod(49,56,118,12);Pod(100,61,128,11);}
    if(id=="me110")Pod(71,51,154,10);
    if(id=="me262")Pod(84,89,216,14);
   }
  }
  void Pod(float x,float y,float last,float w){
   float h=last-y;
   Box(black,x-w,y,2*w,h,42);
   Box(cream,x-w*.54f,y,w*.8f,h*.9f,47);
   Box(black,x-w,y,2*w,4,175);Box(cream,x-w,y+4,2*w,1,111);
   Box(black,x-w,last-h*.16f,2*w,h*.16f,113);
   for(int i=1;i<=3;i++)Seam(x-w,y+h*.22f*i,x+w,y+h*.22f*i);
   for(int i=0;i<4;i++)Box(black,x-3,y+h*.28f+i*2,6,1,155);
  }
  void Detail(){
   for(int sign=-1;sign<=1;sign+=2){
    GraphicsState backup=g.Save();
    g.TranslateTransform(256,0);g.ScaleTransform(sign,1);
    Panels();
    float lamp=chord[chord.Length-2]*.68f+chord[chord.Length-1]*.32f;
    Disc(black,244,lamp,3,ratio);
    Disc(sign<0?red:0x23bd7c,244,lamp,2,ratio);
    g.Restore(backup);
   }
   for(int z=21;z<373;z+=jet?31:23){
    float w=z<200?chord[0]:Math.Max(6,chord[0]*(374-z)/174f);
    Seam(256-w,z,256+w,z);
   }
   GraphicsState snap=g.Save();
   g.TranslateTransform(0,384);
   g.SetClip(new Rectangle(0,0,512,128));
   for(int x=31;x<510;x+=jet?35:29)Seam(x,5,x,124);
   foreach(int i in new[]{-33,-11,11,33})Seam(4,centre+i,508,centre+i);
   for(int i=0;i<3;i++){
    int u=308+46*i;
    Seam(u,centre+2,u+13,centre+2);
    Seam(u+13,centre+2,u+13,centre+10);
    Seam(u,centre+2,u,centre+10);
    Seam(u,centre+10,u+13,centre+10);
    PenLine(cream,u+2,centre+5,u+10,centre+5,1,131);
   }
   if(id=="yak9"||id=="me109"||id=="p47"||id=="me110"){
    for(int i=0;i<6;i++){
     PenLine(black,404+6*i,centre,407+6*i,centre-4,3,208);
     PenLine(cream,405+6*i,centre+1,408+6*i,centre-3,.8f,152);
    }
   }
   // Keep the flank insignia on broad unbroken stretches of fuselage.
   // The dorsal gun and waist windows on the Fortress interrupt that run.
   switch(id){
    case "b17":
     Flank("DS",165,85,10,232,24,cream);
     Fin("42",71,35,27,cream);break;
    case "b29":
     Flank("66",175,94,7,213,19,navy);
     Fin("441",62,37,29,navy);break;
    case "b52":
     Flank("52",197,95,8,434,18,cream);
     Fin("615",65,47,29,cream);break;
    case "f105":
     Flank("105",369,96,10,427,31,cream);
     Fin("632",51,37,31,cream);break;
    case "l5":
     Flank("L5",180,60,14,229,25,cream);
     Fin("236",46,35,36,black);break;
    case "me109":
     Flank("4",190,57,13,230,13,black);
     Fin("791",45,29,27,black);break;
    case "me110":
     Flank("3U",184,54,10,230,20,black);
     Fin("58",49,33,22,cream);break;
    case "me163":
     Flank("14",181,91,25,250,42,black);
     Fin("18",69,41,38,cream);break;
    case "me262":
     Flank("11",185,83,15,222,19,black);
     Fin("32",49,32,26,cream);break;
    case "mig17":
     Flank("302",217,101,8,402,39,red);
     Badge(89,49,14,profile);break;
    case "p47":
     Flank("MX",228,67,21,312,29,navy);
     Fin("423",51,35,29,navy);break;
    case "yak9":
     Flank("27",161,61,17,222,23,cream);
     Badge(55,28,16,profile);break;
   }
   g.Restore(snap);
   switch(id){
    case "b17":WingBadge(180,131,19);break;
    case "b29":WingBadge(179,155,16);break;
    case "b52":WingBadge(178,218,15);break;
    case "f105":WingBadge(148,232,20);break;
    case "l5":WingBadge(179,144,18);break;
    case "me109":WingBadge(153,135,31);break;
    case "me110":WingBadge(176,125,18);break;
    case "me163":WingBadge(164,222,27);break;
    case "me262":WingBadge(155,174,19);break;
    case "mig17":WingBadge(151,209,15);break;
    case "p47":WingBadge(180,124,21);break;
    case "yak9":WingBadge(166,140,24);break;
   }
   if(id=="b52"||id=="f105"){
    GraphicsState selection=g.Save();
    g.TranslateTransform(id=="b52"?434:404,id=="b52"?215:228);
    g.RotateTransform(id=="b52"?29:18);
    Label("USAF",0,0,61,id=="b52"?15:12,id=="b52"?black:cream);
    g.Restore(selection);
   }
  }
  public void Save(string dir){
   using(var sheet=new Bitmap(512,512,PixelFormat.Format32bppArgb)){
    for(int y=0;y<512;y++)for(int x=0;x<512;x++){
     bool side=y>=384;
     int v=side?y-384:y;
     int c=Coat(side,x,v);
     // Light, alternating panels in the aluminium, restrained variation
     // under paint. The renderer supplies the face lighting at runtime.
     int u=side?x:Math.Abs(x-256);
     int a=side?(u+4)/(jet?35:29):u/(jet?26:23);
     int b=side?(v+143-(int)centre)/22:(v+2)/(jet?31:23);
     double grain=Math.Sin(a*13.2+b*53.1)*(alloy?6:3.5);
     double highlight=side?Math.Cos((centre-7-v)*.086):Math.Cos(.057*u+.034*v);
     if(alloy)grain+=Math.Sin(v*2.1+Math.Sin(u*.097))*1.7;
     int z=(int)Math.Round(grain+highlight*(alloy?12:5));
     sheet.SetPixel(x,y,Color.FromArgb(Byte((c>>16)+z),Byte((c>>8&255)+z),Byte((c&255)+z)));
    }
    using(g=Graphics.FromImage(sheet)){
     g.SmoothingMode=SmoothingMode.AntiAlias;
     Detail();
    }
    // Store straight alpha. The sampler premultiplies before filtering.
    for(int y=0;y<512;y++)for(int x=0;x<512;x++)sheet.SetPixel(x,y,Color.FromArgb(236,sheet.GetPixel(x,y)));
    sheet.Save(Path.Combine(dir,id+".png"),ImageFormat.Png);
   }
  }
 }
 // Fin codes and schemes echo the original Flight Deck gallery in heritage.h.
 static readonly Scheme[] Others={
  new Scheme("b17",Nation.US,0x73744d,0x565c42,0xa2a89e,0xdaaa38,1.057f,.749f,84, 16,82,182,229,116,157,246,131,143),
  new Scheme("b29",Nation.US,0xc9cfd3,0x86929b,0x949faa,0xbb3428,1.027f,.863f,91, 15,112,178,239,144,176,248,158,165),
  new Scheme("b52",Nation.US,0x696c50,0x3d5343,0x303636,0xa38b63,.835f,1.004f,88, 12,93,160,245,241,269),
  new Scheme("f105",Nation.US,0x737d57,0x414e40,0xaebcb9,0x9b8058,.391f,.91f,98, 30,128,243,85,179,252,229,245,286,245,250,268),
  new Scheme("l5",Nation.US,0x686b48,0x464935,0x989f91,0xc4c5b8,1.25f,.613f,62, 28,110,187,248,115,173),
  new Scheme("me109",Nation.Germany,0x667766,0x37443d,0xb1c6c6,0xf0bc39,.812f,.677f,59, 19,99,187,216,106,156,240,112,146),
  new Scheme("me110",Nation.Germany,0x505e53,0x304337,0x96abb5,0x738073,.966f,.971f,56, 11,85,181,244,104,143),
  new Scheme("me163",Nation.Germany,0x727c6c,0x3c4b43,0xbac3be,0xb63428,1.113f,.531f,91, 30,109,247,236,215,279,244,224,270),
  new Scheme("me262",Nation.Germany,0x7a8676,0x445249,0xb6c9c7,0xa53525,.848f,.771f,83, 28,116,205,99,134,188,236,177,203),
  new Scheme("mig17",Nation.Vietnam,0x778364,0x394e3d,0x97a9b0,0x99502b,.767f,.725f,97, 38,64,193,118,152,193,226,226,288,244,246,270),
  new Scheme("p47",Nation.US,0xb6bfc3,0x575443,0x89979e,0xc33624,.872f,.633f,66, 24,83,180,142,90,173,198,92,157,239,93,142),
  new Scheme("yak9",Nation.Korea,0x748496,0x484f56,0x98c1ce,0xbc2f27,.87f,.618f,62, 16,86,213,228,114,157,248,125,146)
 };



 static void Main(string[] args){
  if(args.Length<1||args.Length>2||(args.Length==2&&args[1]!="--ai-only")){
   Console.Error.WriteLine("Usage  Paint.exe OUTPUT_FOLDER [--ai-only]");
   Environment.ExitCode=2;return;
  }
  Directory.CreateDirectory(args[0]);
  foreach(Scheme scheme in Others)scheme.Save(args[0]);
  if(args.Length==2)return;

  foreach(var id in new[]{"fw190","f86","mig15","f4","mig21"}){
   using(var im=new Bitmap(512,512,PixelFormat.Format32bppArgb)){
    for(int y=0;y<512;y++)for(int x=0;x<512;x++){
     bool side=y>=384;
     int s=Math.Abs(x-256),u=side?x:s,v=side?y-384:y;
     int c=0xd5dce5;
     double clouds=Math.Sin(u*.047)+Math.Sin(v*.093+.68*Math.Sin(u*.044))+Math.Cos(u*.069+v*.035);
     switch(id){
      case "f86":
       int band=side?x+(v-64)/2:s+(v-206)/5;
       if(Math.Abs(band-146)<26)c=Math.Abs(band-146)<21?0xf9b626:0x211e1b;
       if(!side)c=Mark(c,s-195,y-229,18,false);
       if(side&&x<80)c=v<30?0xf9b626:0x1f2e42;
       if(side)c=Mark(c,x-230,v-68,19,false);
       break;
      case "f4":
       c=clouds<-.4?0x4e6244:clouds<1?0x927c53:0x2c463b;
       if(side&&v>86)c=0xb6b6b2;
       if(side&&x>412||!side&&v<62)c=0x252b33;
       if(side&&x<84&&v<37)c=v<27?0xba3f32:0xefdbad;
       c=side?Mark(c,x-174,v-71,15,false):Mark(c,s-139,y-213,19,false);
       break;
      case "fw190":
       c=clouds<0?0x475248:0x727967;
       if(side&&v>60)c=0x95a8b3;
       if((side&&(x<51||x>436))||(!side&&(s>222||y<50)))c=0xf5b633;
       if(!side&&(Math.Abs(s-155)<16||Math.Abs(y-144)<16)&&Math.Max(Math.Abs(s-155),Math.Abs(y-144))<22)
        c=Math.Min(Math.Abs(s-155),Math.Abs(y-144))<9?0x1c2024:0xdad8c8;
       break;
      case "mig15":case "mig21":
       bool delta=id=="mig21";
       if(delta)c=clouds>.3?0x647147:0xb2a076;
       if((side&&(x>455||x<70&&v<24))||(!side&&(y<57||s>222)))c=delta?0x235847:0xce4234;
       if(side)c=Mark(c,x-75,v-38,22,true);
       else c=Mark(c,s-155,y-(delta?189:183),24,true);
       break;
     }
     int opacity=232,grad=((u/31*11+v/24*7)%13)-6;
     if(u%31==0||v%24==0)grad-=34;
     if(u%31==1||v%24==1)grad+=18;
     if(u%31==3&&v%6==2||v%24==3&&u%6==2)grad-=40;
     if(!side&&s<23&&y>75&&y<144)c=0x33465c;
     im.SetPixel(x,y,Color.FromArgb(opacity,Byte((c>>16)+grad),Byte((c>>8&255)+grad),Byte((c&255)+grad)));
    }
    im.Save(Path.Combine(args[0],id+".png"),ImageFormat.Png);
   }
  }
 }
}
