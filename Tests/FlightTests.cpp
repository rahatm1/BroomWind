#include "../Broomwind/Engine/Flight.hpp"
#include <cassert>
#include <cstdio>
using namespace wind;

int main(){
    for(int mode=0;mode<6;mode++){
        Flight f;
        f.advance(.01f,1,1);
        assert(f.z==0 && f.points==0 && !f.finished);
        f.started=true;
        for(int tick=0;tick<5000 && !f.finished;tick++){
            float s=0,l=0;
            if(mode==1)s=l=1;
            if(mode==2)s=l=-1;
            if(mode==3){s=sinf(f.t*4);l=cosf(f.t*5);}
            if(mode==4)l=-1;
            if(mode==5 && f.nextLeaf<Flight::count){
                V p=Flight::leaf(f.nextLeaf);
                s=(p.x-route(p.z))*.19f;
                l=(p.y-height(p.z)-.34f)*.245f;
            }
            int old=f.leaves;
            f.advance(1.f/120,s,l);
            assert(f.leaves>=old && f.leaves<=f.nextLeaf && f.nextLeaf<=Flight::count);
            assert(f.rider.y > ground(f.z)+.9f);
            assert(f.eye.y >= ground(f.eye.z)+1.2f);
            assert(fabs(f.right.dot(f.up))<.0001f);
            assert(fabs(f.front.length()-1)<.0001f);
            assert(std::isfinite(f.points));
        }
        printf("input %d: %d leaves, %.1f points, %.2f s\n",mode,f.leaves,f.points,f.t);
        if(mode==5)assert(f.leaves>=12);
        assert(f.finished && f.z==endZ && f.t<31);
        auto old=f.points;
        f.advance(.1f,1,1);
        assert(old==f.points);
        f=Flight();
        assert(!f.started && !f.finished && f.points==0 && f.leaves==0);
    }
}
