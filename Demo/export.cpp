// Bake the iOS engine's 3D meshes into GPU buffers for the browser demo.
#include "../Broomwind/Engine/Landscape.hpp"
#include "../Broomwind/Engine/Rider.hpp"
#include "../Broomwind/Engine/Shaders.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <array>
#include <map>
#include <tuple>
using namespace wind;
using namespace std;

ofstream geometry;
void u32(uint32_t n){geometry.write((char*)&n,4);}
void i16(float n){assert(fabsf(n)<32767.5f); int16_t x=lroundf(n);geometry.write((char*)&x,2);}
void u8(float n){geometry.put((unsigned char)roundf(clamp(n,0.f,255.f)));}

void emit(const Mesh& mesh,float z0){
    u32(mesh.v.size());
    for(auto& a:mesh.v){
        i16(a.p.x*160); i16(a.p.y*480); i16((a.p.z-z0)*224);
        i16(a.u*(a.mat==Ground?160:30000)); i16(a.v*30000);
        for(float c:{a.color.x,a.color.y,a.color.z})u8(c*128);
        u8(a.mat);
    }
}
// The pose cache is in local space. The camera, banking, pitch, yaw and
// position are resolved from live input in the browser.
Mesh pose(float time, bool fast){
    Flight f;
    f.t=time;
    f.velocity=fast?25:0;
    f.z=fast?60:0;
    Mesh m;
    rider(m,f);
    float yaw=.085f*cosf(f.z*.038f)+.014f+.12f*(f.velocity/25)*sinf(f.z*.072f);
    float pitch=clamp((height(f.z-5)-height(f.z+5))*.054f,-.27f,.29f);
    for(auto& v:m.v)v.p=v.p.rotY(-yaw).rotX(-pitch);
    return m;
}
void exportPoses(){
    // Store one index per group of vertices sharing an animation trajectory.
    auto still=pose(0,false),a=pose(.79,true),b=pose(1.84,true);
    std::map<array<int,9>,int> trajectories;
    vector<int> first;
    u32(still.v.size());
    for(int i=0;i<(int)still.v.size();i++){
        array<int,9> key;
        int k=0;
        for(auto p:{still.v[i].p,a.v[i].p,b.v[i].p}){
            for(float e:{p.x,p.y,p.z})key[k++]=lroundf(e*30000);
        }
        auto result=trajectories.emplace(key,first.size());
        if(result.second)first.push_back(i);
        i16(result.first->second);
        for(float v:{still.v[i].color.x,still.v[i].color.y,still.v[i].color.z})u8(v*220);
        u8(0);
    }
    u32(first.size());
    int samples=42;
    u32(samples);
    for(int speed=0;speed<2;speed++)for(int i=0;i<samples;i++){
        auto m=pose(i/15.f,speed);
        for(int j:first){
            auto p=m.v[j].p;
            i16(p.x*15000);i16(p.y*15000);i16(p.z*15000);
        }
    }
    cerr<<still.v.size()<<" vertices with "<<first.size()<<" animated points\n";
}
int main(){
    geometry.open("world.bin",ios::binary);
    Mesh cars,mill;
    train(cars); windmill(mill,0);
    emit(cars,0);emit(mill,0);
    Random rng;
    for(int i=0;i<46;i++){
        Mesh land,detail,shadows;
        int z=i*20-20;
        landscape(land,detail,shadows,rng,z);
        emit(land,z);emit(detail,z);emit(shadows,z);
    }
    exportPoses();
    geometry.close();
    ofstream shaders("shaders.js");
    shaders<<"const skyVertex=\x60"<<skyVertex<<"\x60, skyFragment=\x60"<<skyFragment
           <<"\x60, sceneVertex=\x60"<<sceneVertex<<"\x60, sceneFragment=\x60"<<sceneFragment<<"\x60;\n";
    // Reference inputs for a headless parity check independent of rendering.
    for(int pass=0;pass<3;pass++){
        Flight f; f.started=true;
        for(int i=0;i<2900;i++){
            float x=pass==0?0:pass==1?.22f:-.29f;
            float y=pass==0?0:pass==1?-.13f:.33f;
            f.advance(1.f/96,x,y);
            if(i%100==0||i==2899)
                cout<<setprecision(10)<<pass<<" "<<i<<" "<<f.z<<" "<<f.rider.x<<" "<<f.rider.y<<" "<<f.front.x<<" "<<f.front.y<<" "<<f.fov<<" "<<f.leaves<<" "<<f.points<<"\n";
        }
    }
}
