// Aircraft-scale details on the three physical launcher rails. Included
// inside traffic::samfx. All distances below are visual scene metres.
#pragma once
struct Painter {
    vc::Scene& out;
    const Camera& cam;
    V eye;
    V point(V p,float u=0,float v=0)const{
        V t=minus(p,eye),a=cam.project(t.x,t.y,t.z);
        a.u=u*320.f;a.v=v*200.f;
        return a;
    }
    void blob(V p,float size,unsigned colour,float opacity){
        int alpha=int(254*sat(opacity));
        if(alpha<1||p.y<-.1f)return;
        V toward=unit(minus(p,eye)),x=perpendicular(toward),y=cross(toward,x);
        auto q=[&](float u,float v){return point(add(add(p,x,u*size),y,v*size),u,v);};
        out.faces.push_back({{q(-1,-1),q(1,-1),q(1,1),q(-1,1)},colour,7,alpha});
    }
    void body(V p,V axis,float power,float fade){
        V x=perpendicular(axis),y=cross(axis,x);
        auto place=[&](float z,float a=0,float b=0){return add(add(add(p,axis,z),x,a),y,b);};
        float range=length(minus(eye,p));
        bool close=range<620.f;
        int steps=close?8:4;
        int alpha=255-int(255*sat(fade));
        if(alpha<1)return;
        V radial[8];
        for(int i=0;i<steps;i++){
            float t=6.2831853f*i/steps;
            radial[i]=add(add({},x,std::cos(t)),y,std::sin(t));
        }
        auto section=[&](float back,float front,float r0,float r1,unsigned colour){
            for(int i=0;i<steps;i++){
                V a=radial[i],b=radial[(i+1)%steps];
                float l=.80f+.16f*(a.y+b.y)*.5f+.04f*dot(x,a);
                auto shade=ordnance::detail::lit(colour,l);
                out.faces.push_back({{point(add(place(back),a,r0)),point(add(place(back),b,r0)),
                   point(add(place(front),b,r1)),point(add(place(front),a,r1))},shade,0,alpha});
            }
        };
        section(-9,-4,1.14f,.98f,0xf3eaca);
        section(-4,-3,.98f,.90f,0xbb341e);
        section(-3,6,.90f,.84f,0xfffdf3);
        section(6,10,.84f,.025f,0xf14624);
        if(close){
            section(-9.7f,-9,1.04f,1.14f,0x5f6462);
            vc::Face back;back.rgb=power>.01f?0xffd05d:0x282426;back.alpha=alpha;
            for(int i=0;i<steps;i++)back.points.push_back(point(add(place(-9.7f),radial[i],1.04f)));
            out.faces.push_back(std::move(back));
        }
        for(int i=0;i<steps;i+=steps/4){
            V v=radial[i];
            auto q=[&](float z,float radius){return point(add(place(z),v,radius));};
            out.faces.push_back({{q(-9,.94f),q(-9.8f,3.4f),q(-8.4f,3.4f),q(-4,.91f)},0xd04424,0,alpha});
            if(close)out.faces.push_back({{q(-1,.84f),q(-1,1.97f),q(2.7f,.82f)},0xd7d9cf,0,alpha});
        }
        if(power<=0)return;
        // Bright fuel core with a softer halo to keep it legible head-on.
        float halo=std::clamp(range*.007f,3.1f,33.f);
        // At a few kilometres the airframe can cover less than one pixel.
        // Keep its motor a warm, distinct point against the white trail.
        blob(place(-14),halo*2.0f,0xff7025,.54f*power);
        blob(place(-13),halo*1.08f,0xff9a32,.97f*power);
        blob(place(-12),halo*.62f,0xfff598,power);
        for(int j=0;j<6;j++){
            float t=j/6.f;
            blob(place(-10-15*t),3.35f-t*1.7f,j<2?0xffffdb:0xff9729,power*(1-t*.7f));
        }
    }
    // A glowing, soft-edged streak in the plane perpendicular to the
    // view ray. Reuse the smoke shader's radial alpha instead of a
    // filled triangular shard. Looking along the streak leaves just
    // the rounded ember at the head. Never stretch one across the eye.
    void sparkTrail(V head,V tail,unsigned colour,float glow){
        V centre=mix(head,tail,.5f),ray=minus(centre,eye),path=minus(head,tail);
        float depth=length(ray);
        if(depth<1.f||glow<1.f/242.f)return;
        ray=unit(ray);
        V along=add(path,ray,-dot(path,ray));
        float reach=std::min(.62f*length(along),depth*.19f);
        if(reach<.18f)return;
        float radius=std::min(depth*.032f,.84f+.74f*glow);
        along=unit(along);
        auto across=cross(ray,along);
        auto q=[&](float u,float v){return point(add(add(centre,across,radius*u),along,reach*v),u,v);};
        out.faces.push_back({{q(-1,-1),q(1,-1),q(1,1),q(-1,1)},colour,7,int(242*glow)});
    }
    void airburst(const Round& r,float age){
        if(age<0||age>5.5f)return;
        // Fixed world-space fragments. Sample the same explosion on
        // either eye, during camera cuts and every time the sim pauses.
        unsigned seed=r.tick^(r.site<<8)^r.id;
        auto roll=[&](){seed=seed*1664525u+1013904223u;return (seed>>8)*(1.f/16777216.f);};
        auto direction=[&](){
            float y=roll()*2-1,t=roll()*6.2831853f,xz=std::sqrt(std::max(0.f,1-y*y));
            return V{xz*std::cos(t),y,xz*std::sin(t)};
        };
        V origin=r.at;
        float billow=1-std::exp(-age*5.4f);
        float fade=sat(1-age/5.5f);
        for(int i=0;i<22;i++){
            V axis=direction();
            V p=add(origin,axis,(8.f+roll()*25.f)*billow);
            // Let individual wisps drift apart and thin as the cloud
            // rises. A compact, dark knot otherwise reads like a solid
            // object for seconds after the flash has faded at a distance.
            p.x+=age*age*(.84f+.66f*axis.x);
            p.z+=age*age*(.23f+.79f*axis.z);
            p.y+=age*(3.f+roll()*5.f+axis.y*1.9f);
            float scale=(11.f+roll()*13.f)*(.25f+billow)+age*5.4f;
            float drift=sat(1-age*(.014f+.088f*std::abs(axis.y)));
            blob(p,scale,i%3?0x655e59:0x93867b,.55f*fade*fade*drift*billow);
            float fire=sat(1-age/(.38f+.58f*roll()));
            if(fire>0)blob(p,scale*fire*1.45f,i%3?0xff6222:0xffbd38,fire);
        }
        // Bright fragments splay out from the burst, cool and arc down.
        for(int i=0;i<48;i++){
            V axis=direction();
            float speed=50.f+roll()*135.f,life=.75f+1.30f*roll();
            float glow=sat(1-age/life);
            if(!glow)continue;
            auto spark=[&](float t){
                V p=add(origin,axis,speed*(1-std::exp(-1.8f*t))*.72f);
                p.y-=7.f*t*t;
                return p;
            };
            V head=spark(age),tail=spark(std::max(0.f,age-.16f));
            if(head.y<1.f)continue;
            sparkTrail(head,tail,i%3?0xffb233u:0xfff1aeu,glow);
            blob(head,2.8f+glow*2.4f,i%3?0xff9323:0xffffcb,glow);
            if(i%4==0)blob(tail,4.f+age*3.f,0x776761,.65f*glow);
        }
        float flash=sat(1-age/.49f);
        if(flash>0){
            blob(origin,85+billow*46,0xff6416,.70f*flash);
            blob(origin,44+billow*24,0xffb93a,flash);
            blob(origin,34*flash,0xfff9d1,flash);
        }
    }
    void flight(const Round& r,float age){
        float end=r.burstAt();
        bool flying=age<end&&r.at.y>1.f;
        // Follow game time. Older smoke samples are reconstructed from the
        // same curve, so head motion or a second eye cannot move the wake.
        V axis=r.heading(age);
        unsigned first=unsigned(out.faces.size());
        if(flying){
            body(r.at,axis,1,0);
            out.tracks.push_back({r.id,first,unsigned(out.faces.size()),r.at});
        }
        if(age<3.6f){
            for(int i=0;i<13;i++){
                float t=i*2.4f;
                float a=age-.028f*i;
                if(a<0)break;
                float radius=(5.f+16.f*a)*(1+.28f*std::sin(i*3.5f));
                V q=add(r.start,r.axis,-9.f);
                q=add(q,{std::cos(t),0,std::sin(t)},(1.f+i%4)*a*5.4f);
                q.y=std::max(4.f,q.y-5+a*(2+i%5));
                blob(q,radius,i%3?0xe8ddbf:0xbcae99,.60f*sat(1-a/3.f));
            }
            if(age<.78f)blob(add(r.start,r.axis,-11.f),18+25*age,0xffb343,sat(1-age/.78f));
        }

        // A continuous wind-drifted ribbon with billows. The near end
        // borrows the missile's interpolation vector in both desktop and XR.
        constexpr float dt=1.f/32;
        float stop=std::min(age,end);
        V last{},left{},right{},priorWidth{};
        float priorTime=0;
        bool linked=false;
        int steps=std::min(256,int(std::ceil(stop/dt)));
        for(int j=0;j<=steps;j++){
            float born=j==steps?stop:j*dt;
            float old=age-born;
            if(old>linger)continue;
            V q=add(r.path(born),r.heading(born),-11.f);
            float motion=old*old;
            q.x+=motion*(.68f+.34f*std::sin(born*4.2f));
            q.z+=motion*.27f;
            q.y+=old*(2.5f+1.7f*std::sin(born*7));
            if(q.y<0)break;
            V edge=unit(cross(r.heading(born),unit(minus(eye,q))));
            // Keep the winding continuous when looking down the trail.
            if(dot(edge,edge)<.5f)edge=perpendicular(axis);
            if(dot(edge,priorWidth)<0)edge=add({},edge,-1);
            float size=(4.3f+old*5.4f+std::min(born*5,5.f))*(1+.13f*std::sin(born*22));
            // A jet just outside the nozzle is narrow. Ease into
            // the wider wake over the first few reconstructed samples.
            float growth=sat(old/.095f);
            size*=.14f+.86f*growth*(2.f-growth);
            V lo=point(add(q,edge,-size),-1,born*5),hi=point(add(q,edge,size),1,born*5);
            float density=sat((linger-old)/linger)*sat(.45f+born*3);
            // Dissolve the freshly cut end into the burst cloud. This
            // also hides the final, often sub-frame ribbon section when
            // the pilot is looking straight along the spent trail.
            if(!flying){
                float aft=sat((end-born)/.24f);
                density*=1-sat((age-end)/.32f)*(1-aft*aft*(3-2*aft));
            }
            if(linked&&born-priorTime<dt*1.1f&&length(minus(q,last))>.02f&&density>=1.f/220){
                vc::Face smoke{{lo,hi,right,left},0xfff8e6,37,int(220*density)};
                if(flying&&first<65535){
                    smoke.wakeSource=uint16_t(first+1);
                    smoke.wakeFront=uint8_t(255*sat(1-old/.105f));
                    smoke.wakeBack=uint8_t(255*sat(1-(age-priorTime)/.105f));
                }
                out.faces.push_back(std::move(smoke));
            }
            if(!(j%2)&&old>.12f&&length(minus(q,eye))>size*.7f)
                blob(q,size*1.38f,j%6?0xefece2:0xdeddd5,.43f*density);
            linked=true;priorWidth=edge;left=lo;right=hi;last=q;priorTime=born;
        }
        airburst(r,age-end);
    }
};
