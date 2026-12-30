#pragma once
#include "Flight.hpp"
namespace wind {
inline void rider(Mesh& m,const Flight& f){
    float t=f.t, speed=f.velocity/25, oscillate=sinf(t*4.7f);
    float tuck=smooth(3,19,f.z)*.35f-.23f*smooth(442,517,f.z);
    int blue=0x374b88, dark=0x19213c, hair=0x382324, red=0xd51d29, cat=0x181925;
    Random rng;
    // Broom pole, bound sheaf, and individual tapered reeds.
    m.tube({0,-.15f,-1.12f},{0,.21f,1.19f},.032f,.019f,0xb5824f);
    m.tube({0,-.15f,-1.09f},{0,-.225f,-1.48f},.043f,.119f,0xe5ae65);
    for(int i=0;i<96;i++){
        float a=rng(0,pi*2),r=sqrtf(rng());
        int palette[]={0xb87736,0xffd482,0xe6ac5b,0xd7954c,0xf4bd69};
        V v{cosf(a),sinf(a),0};
        V root=V{0,-.151f,-1.12f}+v*(r*.043f);
        V middle=V{0,-.233f,-1.51f}+v*(r*.109f);
        V tip=V{.023f*sinf(6*t+2*a),-.362f+.04f*speed+.02f*sinf(t*9+a),rng(-1.95f,-1.69f)}+v*(r*.145f);
        m.tube(root,middle,.008f,.018f,palette[i%5],4);
        m.tube(middle,tip,.018f,.001f,palette[i%5],4);
    }
    m.tube({0,-.145f,-1.08f},{0,-.17f,-1.18f},.052f,.063f,0x66402a);
    for(float d:{-1.f,1.f}){
        V ankle{.098f*d,-.29f,-.064f+.03f*d*oscillate};
        m.tube({.143f*d,-.09f,.028f},ankle,.052f,.046f,0xffc89b);
        m.oval(ankle-Y*.055f,{.069f,.117f,.089f},0x7d2428,.1f*d,-.38f,10);
        m.oval(ankle-Y*.066f-Z*.026f,{.058f,.106f,.066f},0x3b2026,.1f*d,-.38f,10);
    }
    // Radial cloth rings, with travelling folds at the free edge.
    auto skirt=[&](int i,int j){
        float a=i*2*pi/36,u=j/6.f;
        float wave=.027f*sinf(6*a+t*4)+.018f*sinf(9*a-8*t);
        float r=.148f+.112f*u+wave*u;
        float flutter=u*u*(.055f*sinf(a*3+4*t)+.019f*cosf(a*8-6*t));
        return V{r*cosf(a)-f.lean*u*.155f+.044f*u*u*speed*sinf(t*5.4f),.19f-.54f*u+flutter+.06f*u*speed,
           r*sinf(a)-u*u*(.055f+.159f*speed)+.06f};
    };
    for(int j=0;j<6;j++)for(int i=0;i<36;i++){
        V a=skirt(i,j),b=skirt(i+1,j),c=skirt(i+1,j+1),d=skirt(i,j+1);
        V n=(b-a).cross(d-a).unit();
        m.face(a,b,c,d,rgb(blue)*(.88f+.31f*n.dot({.76f,.43f,-.49f})));
        if(j==5)m.face(c,d,d-Y*.012f,c-Y*.012f,rgb(dark));
    }
    m.oval({0,.338f,.054f},{.186f,.30f,.132f},blue,0,tuck);
    V head{0,.758f,.054f+tuck*.59f};
    m.tube({0,.47f,.094f},head,.083f,.067f,0xfbc692);
    for(float d:{-1.f,1.f}){
        V shoulder{d*.146f,.502f,.062f+tuck*.19f};
        V elbow{d*.236f,.29f+.016f*oscillate,.17f};
        V hand{d*.048f,.102f,.542f+.09f*d};
        m.tube(shoulder,elbow,.082f,.095f,blue);
        m.oval(shoulder,{.084f,.093f,.084f},blue);
        m.oval(elbow,{.099f,.103f,.1f},blue);
        m.tube(elbow,hand,.094f,.066f,blue);
        m.oval(hand,{.048f,.052f,.067f},0xf7b47a);
    }
    // Leather pack with rolled seams, flap, straps, brass clasp and outer pocket.
    V bag=V{0,.34f,-.159f+tuck*.3f};
    auto pack=[&](V p){return bag+p.rotX(tuck);};
    int leather=0xb46732,seam=0x6b3527;
    for(float d:{-1.f,1.f}){
        m.tube(pack({d*.141f,.125f,0}),pack({d*.12f,.241f,.18f}),.03,.024,0xcc8244);
        m.oval(pack({d*.12f,.23f,.185f}),{.035f,.033f,.088f},0xd59051,0,tuck);
    }
    m.oval(bag,{.212f,.203f,.114f},leather,0,tuck,20,.52f);
    m.oval(pack({0,.066f,-.044f}),{.204f,.133f,.099f},0xd4945f,0,tuck,16,.47f);
    m.oval(pack({0,-.117f,-.078f}),{.202f,.071f,.079f},0xcb8042,0,tuck,16,.41f);
    auto stitch=[&](V a,V b,float w,int c){m.bar(pack(a),pack(b),w,c);};
    stitch({-.17f,-.051f,-.146f},{.17f,-.051f,-.146f},.007f,seam);
    stitch({-.15f,.162f,-.122f},{.15f,.162f,-.122f},.006f,seam);
    stitch({0,.018f,-.149f},{0,-.08f,-.149f},.033f,0x92512c);
    stitch({-.023f,-.04f,-.172f},{.023f,-.04f,-.172f},.014f,0xffcf74);
    for(float side:{-1.f,1.f}){
        stitch({side*.177f,.118f,-.128f},{side*.171f,-.022f,-.139f},.006f,seam);
        stitch({side*.165f,-.081f,-.152f},{side*.161f,-.162f,-.144f},.005f,seam);
        stitch({side*.126f,.081f,-.146f},{side*.06f,.093f,-.146f},.004f,leather);
    }
    // Head, layered bob haircut and silk bow.
    m.oval(head,{.176f,.191f,.174f},0xfcc898,0,tuck,16);
    m.oval(head+Y*.048f-Z*.036f,{.211f,.19f,.205f},hair,0,tuck,20,.82f);
    for(int i=0;i<23;i++){
        float a=(i-11)*.183f;
        V d{sinf(a),0,-cosf(a)};
        V root=head+d*.155f+Y*.091f-Z*.022f;
        V middle=head+d*.194f-Y*.012f-Z*.016f;
        V tip=head+d*(.19f+.028f*speed+.017f*sinf(i+6*t))-Y*rng(.062f,.139f)-Z*(.048f*speed+.03f);
        int h=i%3==1?0x40272a:hair;
        m.tube(root,middle,.047,.044,h,7);
        m.tube(middle,tip,.044,.001,h,7);
    }
    V knot=head+V{0,.245f,-.058f};
    for(float d:{-1.f,1.f}){
        V a=knot+V{d*.154f,.091f+.017f*oscillate*d,-.023f};
        m.tube(knot,a,.029f,.086f,red,10);
        m.oval(a,{.049f,.114f,.048f},0xf12528,-d*.54f,-.11f,12,.71f);
        m.tube(knot,a-Y*.041f-Z*.041f,.008f,.004f,0x991522,5);
    }
    m.oval(knot,{.043f,.044f,.056f},0xe01824);
    // Passenger crouches at the handle binding.
    V seat{-.041f,-.068f,-.637f};
    m.oval(seat+Y*.123f,{.083f,.17f,.092f},cat,0,.22f,12);
    V face=seat+V{-.009f,.3f,.045f};
    m.oval(face,{.111f,.099f,.096f},cat);
    for(float d:{-1.f,1.f}){
        m.tube(face+V{d*.064f,.041f,0},face+V{d*.123f,.195f+.016f*oscillate,0},.053,.005,cat,8);
        m.oval(seat+X*(d*.049f),{.037f,.044f,.053f},cat);
    }
    V last=seat;
    for(int i=1;i<=14;i++){
        float s=i/14.f;
        V next=seat+V{-.31f*s,.082f*sinf(s*6+t*3)*s+.07f*s,-s*.113f};
        m.tube(last,next,.018,.017,cat,6);last=next;
    }
    float yaw=.085f*cosf(f.z*.038f)+.014f+.060f*f.vx+.12f*speed*sinf(f.z*.072f);
    float pitch=std::clamp((height(f.z-5)-height(f.z+5))*.054f-.03f*f.vy,-.27f,.29f);
    for(auto& vert:m.v){
        V p=vert.p;
        // Drop shoulders into the wind as speed builds, keeping the hips seated.
        if(p.y>0 && p.z>-.42f)p=p.rotX(.36f*tuck);
        vert.p=f.rider+p.rotZ(f.lean).rotX(pitch).rotY(yaw);
    }
}
}
