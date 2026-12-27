// A steel guide and pedestal for each of SAM.PNT's cyan launch strokes.
// Included inside world. Its endpoints already have the site's yaw and scale.
// GPL-2.0-or-later.
#pragma once
static void launchRail(Point a,Point b,float ground){
    float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z,l=std::hypot(x,z);
    if(l<.1f||y<=0)return;
    float len=std::hypot(l,y);
    Point side{z/l,0,-x/l},flat{x/l,0,z/l},along{x/len,y/len,z/len};
    Point normal{-flat.x*along.y,l/len,-flat.z*along.y};
    auto box=[&](Point centre,Point up,Point axis,float width,float high,float depth,unsigned colour){
        Point corner[8];
        for(int j=0;j<8;j++){
            float u=j&1?width:-width,v=j&2?high:-high,w=j&4?depth:-depth;
            corner[j]={centre.x+u*side.x+v*up.x+w*axis.x,centre.y+v*up.y+w*axis.y,
                       centre.z+u*side.z+v*up.z+w*axis.z};
        }
        constexpr int indices[][4]={{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
        constexpr float shade[]={.74f,.81f,.51f,1,.88f,.66f};
        for(int n=0;n<6;n++){
            Face f;f.texture=scenery::enabled?scenery::Metal:42;
            auto channel=[&](int shift){return uint32_t(((colour>>shift)&255)*shade[n])<<shift;};
            f.rgb=channel(16)|channel(8)|channel(0);
            for(int j=0;j<4;j++){
                auto p=corner[indices[n][j]];p.u=j==1||j==2?320.f:0.f;p.v=j>=2?200.f:0.f;
                f.points.push_back(p);
            }
            view.faces.push_back(std::move(f));
        }
    };
    Point foot{a.x-x*.26f,ground,a.z-z*.26f};
    float height=std::max(1.f,(a.y-ground)*.66f);
    box({foot.x,ground+.5f,foot.z},{0,1,0},flat,4.8f,.5f,5.2f,0xb7b5a1);
    box({foot.x,ground+.5f+height*.5f,foot.z},{0,1,0},flat,2.1f,height*.5f,2.5f,0x858b76);
    Point centre{(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f};
    box(centre,normal,along,.83f,.47f,len*.5f,0xa4ad9d);
    box({centre.x-normal.x*.88f,centre.y-normal.y*.88f,centre.z-normal.z*.88f},
        normal,along,.38f,.41f,len*.49f,0x626d58);
}
