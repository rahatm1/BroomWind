#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <random>
#include <cstdint>

namespace wind {
constexpr float pi = 3.14159265f;
inline float sat(float x) { return std::clamp(x,0.f,1.f); }
inline float smooth(float a,float b,float x) { float q=sat((x-a)/(b-a)); return q*q*(3-2*q); }
inline float mix(float a,float b,float t) { return a+(b-a)*t; }
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float b)const{return {x*b,y*b,z*b};}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    V unit()const{return (*this)*(1/std::sqrt(std::max(1.e-10f,dot(*this))));}
    float length()const{return std::sqrt(dot(*this));}
    V rotZ(float a)const{return {x*cosf(a)-y*sinf(a),x*sinf(a)+y*cosf(a),z};}
    V rotY(float a)const{return {x*cosf(a)+z*sinf(a),y,z*cosf(a)-x*sinf(a)};}
    V rotX(float a)const{return {x,y*cosf(a)-z*sinf(a),y*sinf(a)+z*cosf(a)};}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
inline V rgb(int h){return {((h>>16)&255)/255.f,((h>>8)&255)/255.f,(h&255)/255.f};}
struct Random {
    std::mt19937 gen{67317};
    float operator()(float a=0,float b=1){return mix(a,b,(gen()>>8)/16777216.f);}
};
enum Material { Solid,Wood,Roof,Ground,Tree,Grass,Haze,Smoke,Shadow,Canopy,Ink };
struct Vertex {
    V p, color;
    float u,v,mat;
};
struct Mesh {
    std::vector<Vertex> v;
    void tri(V a,V b,V c,V col) {
        v.push_back({a,col,0,0,0});v.push_back({b,col,0,0,0});v.push_back({c,col,0,0,0});
    }
    void face(V a,V b,V c,V d,V color,int mat=0,float l=0,float t=0,float r=1,float h=1){
        float m=mat;
        Vertex A{a,color,l,t,m}, B{b,color,r,t,m}, C{c,color,r,h,m}, D{d,color,l,h,m};
        v.insert(v.end(),{A,B,C,A,C,D});
    }
    void card(V p,V w,float height,V color,int m,float l=0,float t=0,float r=1,float h=1){
        face(p-w+Y*height,p+w+Y*height,p+w,p-w,color,m,l,t,r,h);
    }
    void block(V p,V x,V y,V z,V color,int m=0){
        x=x*.5f;y=y*.5f;z=z*.5f;
        for(float i:{-1.f,1.f}){
            V a=p+z*i;
            face(a-x+y,a+x+y,a+x-y,a-x-y,color*(i<0?.96f:.72f),m);
            a=p+x*i;
            face(a-z+y,a+z+y,a+z-y,a-z-y,color*(i<0?.69f:1.f),m);
            a=p+y*i;
            face(a-x+z,a+x+z,a+x-z,a-x-z,color*(i>0?1.14f:.54f),m);
        }
    }
    void box(V p,float x,float y,float z,int color,int m=0){block(p,X*x,Y*y,Z*z,rgb(color),m);}
    void bar(V a,V b,float r,int color,int m=0){
        V d=b-a;
        V n=d.cross(fabsf(d.unit().y)>.9f?Z:Y).unit();
        block((a+b)*.5f,d,n*r,d.cross(n).unit()*r,rgb(color),m);
    }
    void tube(V a,V b,float r,float q,int color,int sides=12){
        V d=(b-a).unit(), n=d.cross(fabsf(d.y)>.9f?Z:Y).unit(), s=d.cross(n);
        auto edge=[&](int j){float t=2*pi*j/sides; return n*cosf(t)+s*sinf(t);};
        V c=rgb(color);
        for(int j=0;j<sides;j++){
            V u=edge(j),w=edge(j+1);
            float light=.76f+.28f*u.dot({.65f,.74f,-.13f});
            face(a+u*r,a+w*r,b+w*q,b+u*q,c*light);
            tri(a,a+w*r,a+u*r,c*.82f);tri(b,b+u*q,b+w*q,c);
        }
    }
    void oval(V p,V size,int color,float roll=0,float pitch=0,int n=12,float exponent=1){
        auto power=[&](float x){return exponent==1?x:copysignf(powf(fabsf(x),exponent),x);};
        auto pt=[&](int i,int j){
            float a=i*2*pi/n,b=(float(j)/(n/2)-.5f)*pi;
            float r=power(cosf(b));
            return V{size.x*power(cosf(a))*r,size.y*power(sinf(b)),size.z*power(sinf(a))*r}.rotX(pitch).rotZ(roll);
        };
        for(int i=0;i<n;i++)for(int j=0;j<n/2;j++){
            V a=pt(i,j),b=pt(i+1,j),c=pt(i+1,j+1),d=pt(i,j+1);
            float dot=(d-a).cross(b-a).unit().dot({.61f,.75f,-.24f});
            float k=dot<-.38f?.65f:dot<-.07f?.8f:dot<.64f?.98f:1.09f;
            face(p+a,p+b,p+c,p+d,rgb(color)*k);
        }
    }
    void shadow(V p,float rx,float rz,float strength){
        face(p-X*rx+Z*rz,p+X*rx+Z*rz,p+X*rx-Z*rz,p-X*rx-Z*rz,{strength,0,0},Shadow);
    }
};
}
