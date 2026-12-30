#pragma once
#include "Flight.hpp"
namespace wind {
inline void tree(Mesh& m,V base,float h,int type,float shade,bool flip){
    // Alternate two intersecting crown planes with a solid tapered trunk.
    float left[]={.001f,.457f,.671f,.802f},right[]={.455f,.67f,.817f,.998f};
    float l=left[type],r=right[type];
    float w=h*(r-l)*.75f;
    if(flip)std::swap(l,r);
    V tint=V{1,.994f,.95f}*shade;
    m.card(base,X*w,h,tint,Tree,l,.001f,r,.978f);
    if(type!=0)m.card(base,(X*.32f+Z*.86f)*w,h,tint*.9f,Tree,r,.001f,l,.978f);
    if(h>9)m.tube(base,base+Y*(h*(type==0?.32f:.49f)),h*.014f,h*.004f,0x544331,6);
}

inline void villa(Mesh& m){
    V o{-7.45f,0,27};
    m.box(o+Y*1.65f,6.5f,3.3f,5,0xf9e3b7);
    for(float d:{-1.f,1.f}){
        V a=o+Y*5.62f,b=o+Y*3.05f+Z*(3*d);
        m.face(a-X*3.75f,a+X*3.75f,b+X*3.75f,b-X*3.75f,rgb(0xffeedb),Roof);
        m.bar(b-X*3.79f,b+X*3.79f,.15f,0x643734);
        m.tri(b+X*3.25f,a+X*3.25f,o+Y*3.05f+X*3.25f,rgb(0xceb885));
        m.bar(a+X*(d*3.73f),b+X*(d*3.73f),.17f,0xb95334);
        V win=o+X*(2*d)+Y*1.63f-Z*2.53f;
        m.box(win,1.18,1.57,.13,0x455459);
        for(float i:{-1.f,1.f}){
            m.box(win+X*(i*.86f),.51f,1.64f,.14f,0x458374);
            m.box(win+Y*(i*.79f),1.35f,.12f,.26f,0x795541);
        }
        m.box(win-Z*.09f,.07,1.46,.04,0xffce80);
        m.box(win-Z*.09f,1.1,.07,.05,0xffce80);
    }
    m.box(o+V{0,1.2f,-2.57f},1.22,2.4,.2,0x406e57,Wood);
    m.box(o+V{0,3.01f,-2.56f},6.98,.21,.2,0x97774e,Wood);
    m.box(o+V{0,.13f,-2.7f},1.59,.26,.61,0x735339,Wood);
    for(float d:{-1.f,1.f}){
        m.box(o+V{d*.71f,1.31f,-2.65f},.14,2.62,.17,0x624537,Wood);
        m.box(o+V{d*3.23f,1.52f,-2.5f},.16,3.04,.16,0x6e5142,Wood);
    }
    m.box(o+V{0,2.59f,-2.69f},1.65,.17,.24,0x624537,Wood);
    m.box(o+V{.39f,1.23f,-2.7f},.07,.12,.08,0xe3bd7d);
    for(int row=0;row<6;row++)for(int j=0;j<13;j++){
        V a=o+V{j*.5f-3.17f,.35f+row*.43f,-2.51f};
        m.box(a,.36f,.03f,.02f,0xd3b689);
    }
    m.box(o+V{.93,5.25,0},.74,2.33,.65,0x895742,Wood);
    m.box(o+V{.93,6.44,0},.93,.27,.88,0x714832);
    m.tube({8,0,40},{8,9,40},2.65,1.52,0xf1ddad,16);
    m.tube({8,9,40},{8,11,40},2,.06,0x714638,16);
    for(int i=1;i<4;i++)m.box({8,1.9f*i,37.5f+.23f*i},.8f,1.3f,.4f,0x493931);
    for(float x:{4.3f,10.1f}) m.box({x,1.13f,12},.093f,2.25f,.1f,0x6a4a39,Wood);
    m.bar({4.3f,2.15f,12},{10.1f,2.15f,12},.032f,0x3a3629);
    for(int i=0;i<5;i++){
        V a{4.45f+1.08f*i,2.14f,12};
        V w=X*(i==4?1.f:.79f),b=a+Z*.14f-Y*(i%2?.89f:1.42f);
        int colors[]={0xfffce4,0xb93c32,0x406cb1,0xefc64a,0xf1e8cd};
        m.face(a,a+w,b+w,b,rgb(colors[i]));
    }
    for(V p:std::vector<V>{{-4,0,12},{-4,0,14},{7,0,9},{10,0,16},{-6,0,32},{13,0,42}}){
        m.tube(p+Y*.62f,p+Y*.62f+X*1.5f,.62f,.62f,0xedd085,16);
        for(float t:{.19f,1.26f})m.tube(p+Y*.62f+X*t,p+Y*.62f+X*(t+.05f),.63,.63,0x9c7f4b);
    }
}
inline void windmill(Mesh& m,float t){
    V o{8,7.65f,37.3f};
    for(int i=0;i<4;i++){
        float a=.64f+t*.45f+i*pi*.5f;
        V d=Y.rotZ(a),s=X.rotZ(a);
        m.bar(o,o+d*5.66f,.16f,0x6b4931);
        m.face(o+d*1.42f,o+d*5.6f,o+d*5.6f+s,o+d*1.42f+s*.6f,rgb(0xfff4d2));
        m.bar(o+d*1.42f+s*.6f,o+d*5.65f+s,.08f,0x946442);
    }
    m.tube(o,o-Z*.55f,.32f,.25f,0x6d4330);
}

inline void landscape(Mesh& land,Mesh& near,Mesh& shades,Random& rng,int start){
    if(start==0){
        villa(land);
        shades.shadow({-8,.02,23},9.5,7.2,.9);
        shades.shadow({8,.023,40},6,5,.72);
        shades.shadow({-5,.025,9},10,8,.59);
        shades.shadow({6.4,.023,12},5,1.2,.4);
    }
    if(start==-20){
        tree(land,{-6,-.1f,6},11,0,.82f,false);
        tree(land,{12,-.1f,19},11,0,.91f,true);
    }
    for(int i=start;i<start+20;i++){
        float z=i,h=ground(z),h1=ground(z+1),c=pathX(z),c1=pathX(z+1);
        land.face({c1-160,h1,z+1},{c1+160,h1,z+1},{c+160,h,z},{c-160,h,z},rgb(0xffffff),Ground,-160,0,160,1);
        bool woods=z>403, gorge=z>176 && !woods;
        for(float side:{-1.f,1.f}){
            if(i%3==0 && z<139){
                V p{2.25f*side,-.035f,z};
                near.box(p+Y*.59f,.135f,1.2f,.14f,0x888883,Wood);
                for(float y:{.37f,.91f})
                    near.box(p+Y*y+Z*1.5f-X*(.06f*side),.07f,.093f,3.03f,0x91979a,Wood);
                shades.shadow(p+V{-.55f,.05f,.23f},1.25f,.26f,.36f);
            }
            if(!gorge && z<172){
                if(i%6==0){
                    float x=side*(i%12==0?6:11);
                    shades.shadow({x,.018f,z},6.5f,4.8f,.43f);
                }
                for(int j=0;j<15;j++){
                    float x=side*(j<11?rng(2.14f,5.75f):rng(4.6f,16));
                    float zz=z+rng(),height=rng(.52f,.92f);
                    bool flowers=j%5==1 || (z<24 && j%2==1);
                    float light=rng(.86f,1.17f)*(x<0 && z<23?.87f:1);
                    float l=0,r=1;
                    if(j%2==0)std::swap(l,r);
                    V w{height*1.46f,0,rng(-.31f,.31f)};
                    near.card({x,-.093f,zz},w,height,V{.89f,1.f,1.03f}*light,Grass,l,flowers?.50f:.002f,r,flowers?.951f:.476f);
                }
                // Individual blades break up the junction with the wheel ruts.
                for(int j=0;j<(z<70 ? 400:120);j++){
                    float x=side*(j%7==0?rng(0,.254f):rng(1.21f,3.52f));
                    float length=rng(.08,.51)*smooth(1.12,1.72,fabsf(x));
                    if(fabsf(x)<.26f)length=rng(.034,.147)*smooth(.26f,.06f,fabsf(x));
                    float zz=z+rng();
                    V a{x,-.014f,zz};
                    V tint=V{rng(.24,.49),rng(.37,.61),rng(.16,.37)}*(.81f+sin(zz)*.12f);
                    near.tri(a-X*.016f,a+X*.016f,a+V{rng(-.087f,.094f),length,.013f},tint);
                }
                if(z<60){
                    // Raised poppies above the meadow layers.
                    for(int j=0;j<4;j++){
                        V p{side*rng(1.46f,3.65f),rng(.33f,.66f),z+rng()};
                        near.tube(p,p+Y*.035f,.042f,.081f,0xff2516,6);
                        near.tube(p+Y*.035f,p+Y*.039f,.018f,.02f,0x501921,5);
                        near.face(p-X*.004f,p+X*.004f,p+X*.03f-Y*p.y,p+X*.023f-Y*p.y,rgb(0x467230));
                    }
                }
            }
            if(z>26 && z<146 && i%7==0){
                float x=side*rng(8,33);
                land.tube({x,.83f,z},{x+1.5f,.83f,z},.82f,.82f,0xdab46d,12);
            }
            if(z<171 && i%5==0){
                float x=rng(8,36);
                if((z<=40 && x>15) || (z>40 && i%25==0))tree(land,{side*x,h-.1f,z},rng(5,14),0,rng(.76f,1.09f),i%3);
                if(side<0 && (i==10 || i==35 || i==70))tree(land,{-rng(5,10),-.1f,z},rng(7,15),0,.94f,true);
            }
            if(i%9==0 && z<180)tree(land,{side*rng(40,96),h-.5f,z},rng(8,26),1,.89f,false);
            if(woods || gorge || z>=164){
                for(int j=0;j<5;j++){
                    float x=(woods?c:railX)+side*(j==0?rng(5.4f,16):rng(12,89));
                    if(!woods && h>-12 && fabsf(x-railX)<13)continue;
                    float size=woods?rng(14,31):rng(14,33);
                    if(z<225 || (z>393 && z<460))size=std::min(size,std::max(6.f,-h-3.f)+fabsf(x-railX)*.41f);
                    tree(land,{x,h-.72f,z+rng()},size,1+int(rng(0,2.99f)),rng(.64f,1.1f),i%3);
                }
            }
        }
        if(z>=112 && z<505){
            V p{railX,0,z};
            if(i%4==0){
                land.box(p+Z*2,4,.42f,4,0x684833,Wood);
                for(float d:{-1.f,1.f})land.box(p+X*(.89f*d)+Z*2+Y*.39f,.115f,.18f,4.01f,0xafaaa4);
            }
            if(i%9==0 && z>171 && z<504){
                for(float d:{-1.f,1.f}){
                    V a=p+X*(1.54f*d);
                    land.bar(a,a-Y*44,.33f,0x314051);
                    land.bar(a,a+Z*9-Y*13,.25f,0x253440);
                    land.bar(a+Z*9,a-Y*13,.25f,0x253440);
                    land.bar(a-Y*13,a+Z*9-Y*13,.39f,0x202b3b);
                    land.bar(a,a+Z*9,.5f,0x2d3440);
                }
            }
            near.box(p+Y*.25f,3.15f,.17f,.33f,0x805c47,Wood);
            near.box(p+Y*.25f+Z*.5f,3.15f,.17f,.33f,0x6e4935,Wood);
        }
    }
}

inline void train(Mesh& m){
    int iron=0x303440;
    for(int j=0;j<5;j++){
        V o{0,.56f,-16.f-j*10.7f};
        m.box(o+Y*1.84f,2.95f,2.54f,10.45f,j%2?0x663733:0x46303a);
        m.box(o+Y*.65f,3.09f,.36f,10.55f,iron);
        m.box(o+Y*3.27f,3.19f,.32f,10.68f,0x42404b);
        for(int i=0;i<6;i++)m.box(o+Y*3.44f+Z*(i*1.82f-4.62f),3.11f,.033f,.026f,0x282731);
        for(float u:{-3.f,3.f})m.box(o+Y*3.51f+Z*u,.48f,.21f,.54f,0x383442);
        for(float d:{1.f,-1.f}){
            m.box(o+V{d*.74f,2.08f,-5.245f},.65f,.73f,.045f,0xffd488);
            m.box(o+V{d*.74f,1.07f,-5.28f},.2f,.2f,.1f,0xf13123);
            m.box(o+V{d*1.493f,1.39f,0},.03f,.048f,10.43f,0xe0ac61);
            for(int i=0;i<9;i++){
                V w=o+V{1.49f*d,2.25f,i*1.1f-4.4f};
                m.box(w,.056f,1.09f,.94f,0x211e27);
                m.box(w+X*(.029f*d),.057f,.88f,.74f,i%4?0xc9ab7b:0x526578);
            }
            for(float z:{-4.f,-2.8f,2.8f,4.f}){
                V v=o+V{1.18f*d,.47f,z};
                m.tube(v,v+X*(d*.25f),.52,.52,0x272631);
                m.tube(v+X*(d*.25f),v+X*(d*.27f),.31,.31,0x4c4751);
            }
        }
        m.box(o+Y*1.76f-Z*5.29f,.71f,1.91f,.12f,0x281f2a);
        m.box(o+Y*2.1f-Z*5.375f,.46f,.66f,.03f,0xffd184);
    }
    m.box({0,1.43,-5.1f},2.91,.46,10.64,iron);
    m.box({0,2.68,-9},2.98,2.83,3,0x282435);
    m.box({0,4.22,-9},3.34,.24,3.46,0x43414a);
    m.tube({0,2.56,-8},{0,2.56,0},1.14,1.14,0x464552,24);
    for(float z=-7;z<0;z+=1.42f)m.tube({0,2.56f,z},{0,2.56f,z+.086f},1.19,1.19,0x282734,24);
    m.tube({0,3.3f,-1.2f},{0,4.66f,-1.2f},.33,.54,iron);
    m.tube({0,3.3f,-4.7f},{0,4.07f,-4.7f},.49,.43,iron);
    for(float d:{-1.f,1.f}){
        m.box({d*1.51f,3.17f,-8.97f},.05,1.2,1.81,0xffd794);
        m.box({d*.8f,3.17f,-10.52f},.8,1.2,.05,0xffdf97);
        m.bar({d*1.23f,2.67f,-8},{d*1.23f,2.67f,0},.092f,0xa29786);
        for(int j=0;j<5;j++){
            V p{d*1.16f,1.23f,-1.24f-j*1.55f};
            m.tube(p,p+X*(d*.2f),.79,.79,0x221d26,16);
            m.tube(p+X*(d*.2f),p+X*(d*.25f),.54,.54,0x703637,16);
        }
        m.bar({d*1.45f,1.2f,-1.25f},{d*1.45f,1.2f,-7.46f},.16f,0xb5a690);
    }
}
}
