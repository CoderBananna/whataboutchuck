// Original procedural paint sample. GPL-2.0-or-later.
using System;
using System.Drawing;
using System.Drawing.Imaging;
public static class MetalSample {
 static int Clamp(int x) { return Math.Min(255,Math.Max(0,x)); }
 static int stripe(double t,int a){
     if(t>222)return 0xac322d;
     if(t>215)return 0xffcd69;
     if(t>175)return 0x153561;
     if(t>163)return 0xf6f0db;
     if(t>151)return 0xab342e;
     if(t>145)return 0xf6f0db;
     return a;
 }
 public static void Make(string filename){
   using(var im=new Bitmap(512,512,PixelFormat.Format32bppArgb)){
    for(int y=0;y<512;++y)for(int x=0;x<512;++x){
      bool side=y>=384; int s=Math.Abs(x-256);
      int u=side?x:s; int v=side?y-384:y;
      int a=172,c=0xd0deeb;
      int tone=((u/33*7+v/22*17)%13)-6;
      int seam=u%33, lap=v%22;
      if(side){
         c=stripe(258-x-(y-460)*0.49,c);
         if(x>450)c=0xb82d25;
         if(x>181&&x<361&&v<62)c=0x8498aa;
      }else {
         c=stripe(s+0.17*(y-163),c);
         if(s<110&&v>270)c=stripe(s+122+0.12*(v-319),c);
         if(s<30&&v<38)c=0xab342e;
         if(s<20&&v>104&&v<205)a=0;
      }
      if(c!=0xd0deeb&&a!=0) a=237;
      if(seam==0||lap==0)tone-=52;
      if(seam==1||lap==1)tone+=18;
      if((seam==3&&v%6==2)||(lap==3&&u%6==2))tone-=44;
      if((seam==4&&v%6==2)||(lap==4&&u%6==2))tone+=22;
      if(!side&&s>57&&s<207&&v>143&&v<188&&Math.Abs(v-175+0.15*(s-75))<0.88)tone-=45;
      im.SetPixel(x,y,Color.FromArgb(a,Clamp((c>>16)+tone),Clamp((c>>8&255)+tone),Clamp((c&255)+tone)));
    }
    im.Save(filename,ImageFormat.Png);
   }
 }
}
