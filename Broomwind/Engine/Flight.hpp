#pragma once
#include "Geometry.hpp"
namespace wind {
// Metres, with +Z along the track and +Y up.
constexpr float endZ=685, railX=6;
inline float ground(float z){
    return -42*smooth(173,223,z)+23*smooth(404,490,z)+18*smooth(585,695,z);
}
inline float pathX(float z){
    return 14*smooth(335,478,z)+4*sinf((z-478)*.045f)*smooth(470,510,z);
}
inline float route(float z){
    return pathX(z)+2.8f*smooth(108,185,z)+6.8f*smooth(244,331,z)-9.6f*smooth(342,454,z);
}
inline float height(float z){
    return 1.28f+2.35f*smooth(0,14,z)-2.1f*smooth(18,64,z)
        +1.6f*smooth(133,195,z)+4.5f*smooth(214,282,z)-3.5f*smooth(302,354,z)
        +3.7f*smooth(354,392,z)-23.6f*smooth(400,522,z)+18*smooth(585,695,z);
}
struct Flight {
    float t=0,z=0,dx=0,dy=0,vx=0,vy=0,lean=0,points=0,velocity=0;
    bool started=false,finished=false;
    int leaves=0, nextLeaf=0;
    static constexpr int count=15;
    static V leaf(int i){
        // Keep all pickups inside the flight corridor. The first teaches the line.
        constexpr float side[]={0,-1.29f,1.25f,-1.55f,.47f,-1.6f,-.58f,1.6f,1.25f,-1.35f,1.37f,-1.7f,.7f,-1.28f,1.42f};
        float distance=35+i*43.f;
        return {route(distance)+side[i],height(distance)+.34f+.92f*sinf(i*1.43f),distance};
    }
    V rider,eye,front,right,up;
    float fov=0;
    float train()const{return 135+z*.54f;}
    void advance(float dt,float steer,float lift){
        if(finished)return;
        t+=dt;
        if(started){
            // Spring-damped stick, neutral is a safe, banked line through the valley.
            vx+=(steer*46-8*dx-5*vx)*dt; vy+=(lift*35-8*dy-4.8f*vy)*dt;
            dx=std::clamp(dx+dt*vx,-4.6f,4.6f);dy=std::clamp(dy+dt*vy,-3.6f,4.f);
            float speed=23+3*sinf(z*.022f)+4*smooth(380,440,z)-4*smooth(504,551,z);
            velocity+=dt*(speed-velocity)*1.4f;
            z=std::min(endZ,z+dt*velocity);
            if(nextLeaf<count){
                V target=leaf(nextLeaf);
                V delta=target-rider-Y*.34f;
                if(fabsf(delta.z)<.65f && delta.x*delta.x+delta.y*delta.y<.95f){
                    points+=100;
                    ++leaves; ++nextLeaf;
                } else if(z>target.z+1) ++nextLeaf;
            }
            // Fly close to the road, or draft alongside the train.
            float skim=sat((3.f-(rider.y-ground(z)))*.55f);
            float draft=sat(1.f-fabsf(z-train()+26)/36)*sat(1.f-fabsf(fabsf(rider.x-railX)-2.7f)/2.5f);
            points+=dt*(12*skim+42*draft);
            finished=z>=endZ;
        }
        camera(dt);
    }
    void camera(float dt){
        float low=smooth(0,22,z), over=smooth(160,238,z)*(1-smooth(354,450,z));
        float x=route(z)+dx;
        float y=std::max(height(z)+dy,ground(z)+1.12f);
        float onTrain=smooth(3.7f,1.95f,fabsf(x-railX))*smooth(61,41,fabsf(z-train()+28));
        if(onTrain>0) y=std::max(y,5.6f*onTrain);
        if(z<175 || z>490) y=std::max(y,ground(z)+1.12f+smooth(1.37f,2.25f,fabsf(dx))*2.3f);
        float bound=2.63f+1.92f*smooth(40,104,z)-1.85f*smooth(397,468,z);
        x=std::clamp(x,route(z)-bound,route(z)+bound);
        rider={x,y+.065f*sinf(t*3.75f),z};
        float turn=(route(z+9)-route(z-9))/18;
        lean+=dt*6*(std::clamp(-.127f*vx-.8f*turn,-.62f,.62f)-lean);
        float side=.37f*cosf(z*.039f)+low*.55f*sinf(z*.079f)-.17f*vx-4*turn;
        float dist=4.68f+.48f*low-1.15f*over-.46f*smooth(470,535,z);
        float dip=(height(z+7)-height(z-7))/14;
        float rise=1.05f+.22f*low+.67f*over-dip*4.2f-.11f*vy;
        eye=rider+V{side,rise,-dist};
        eye.y=std::max(eye.y,ground(eye.z)+1.25f);
        if(z>125 && z<325 && eye.y<5.35f){
            if(x<railX)eye.x=std::min(eye.x,railX-2.06f);
            else eye.x=std::max(eye.x,railX+2.06f);
        }
        V target=rider+V{0,.53f-.17f*low,-.025f}+X*(lean*.24f);
        front=(target-eye).unit();
        float bank=.045f*sinf(z*.058f)+lean*.25f-.12f*over;
        V horiz=Y.cross(front).unit();
        right=horiz*cosf(bank)+front.cross(horiz)*sinf(bank);
        up=front.cross(right);
        fov=.433f+low*.061f+.028f*over;
    }
};
}
