#pragma once
#ifdef __APPLE__
#define GLES_SILENCE_DEPRECATION
#include <OpenGLES/ES3/gl.h>
#else
#include <GLES3/gl3.h>
#endif
#include "Shaders.hpp"
#include "Landscape.hpp"
#include "Rider.hpp"
#include <cstdio>
#include <stdexcept>

namespace wind {
struct Buffer {
    GLuint name=0;
    int count=0;
    void upload(const Mesh& mesh,GLenum usage=GL_STATIC_DRAW){
        if(!name)glGenBuffers(1,&name);
        count=(int)mesh.v.size();
        glBindBuffer(GL_ARRAY_BUFFER,name);
        glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*count,mesh.v.data(),usage);
    }
    void draw()const{
        if(!count)return;
        glBindBuffer(GL_ARRAY_BUFFER,name);
        for(int i=0;i<4;i++){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,i==3?1:i==2?2:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
                (const void*)(sizeof(float)*(i==3?8:i*3)));
        }
        glDrawArrays(GL_TRIANGLES,0,count);
    }
    ~Buffer(){if(name)glDeleteBuffers(1,&name);}
};
struct Chunk {Buffer land,detail,shadows;};
struct Renderer {
    Flight game;
    GLuint vao=0, sky=0,scene=0,tex[4]={};
    Chunk chunks[46];
    Buffer trainCars,stream;
    Mesh moving;
    GLuint program(const char* a,const char* b){
        auto compile=[](GLenum type,const char* source){
            GLuint shader=glCreateShader(type);glShaderSource(shader,1,&source,nullptr);glCompileShader(shader);
            GLint ok;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
            if(!ok){char log[4096];glGetShaderInfoLog(shader,sizeof(log),nullptr,log);throw std::runtime_error(log);}
            return shader;
        };
        GLuint p=glCreateProgram(),v=compile(GL_VERTEX_SHADER,a),f=compile(GL_FRAGMENT_SHADER,b);
        glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);glDeleteShader(v);glDeleteShader(f);
        GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);
        if(!ok){char log[4096];glGetProgramInfoLog(p,sizeof(log),nullptr,log);throw std::runtime_error(log);}
        return p;
    }
    Renderer(){
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        sky=program(skyVertex,skyFragment);scene=program(sceneVertex,sceneFragment);
        glGenTextures(4,tex);
        Mesh cars;train(cars); trainCars.upload(cars);
        Random rng;
        for(int i=0;i<46;i++){
            Mesh land,detail,shadows;
            landscape(land,detail,shadows,rng,i*20-20);
            chunks[i].land.upload(land);
            chunks[i].detail.upload(detail);
            chunks[i].shadows.upload(shadows);
        }
        game.camera(0);
    }
    void image(int i,int w,int h,const void* rgba){
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    void draw(int width,int height){
        if(width<=0||height<=0)return;
        Flight& f=game;
        glViewport(0,0,width,height);
        glBindVertexArray(vao);
        glDepthMask(GL_TRUE);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
        glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
        for(int i=0;i<4;i++){glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,tex[i]);}
        auto set=[](GLuint p,const char* key,V v){glUniform3f(glGetUniformLocation(p,key),v.x,v.y,v.z);};
        auto camera=[&](GLuint p){
            glUseProgram(p);
            set(p,"rightAxis",f.right);set(p,"forwardAxis",f.front);set(p,"upAxis",f.up);
            float aspect=float(width)/height;
            float tanY=f.fov*std::max(1.f,1.48f/aspect);
            glUniform2f(glGetUniformLocation(p,"lens"),tanY*aspect,tanY);
        };
        camera(sky);
        glDisable(GL_DEPTH_TEST);
        glUniform1i(glGetUniformLocation(sky,"sky"),0);glDrawArrays(GL_TRIANGLES,0,3);
        glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
        camera(scene);
        set(scene,"eye",f.eye);set(scene,"offset",{});
        glUniform1f(glGetUniformLocation(scene,"time"),f.t);
        glUniform1i(glGetUniformLocation(scene,"surfaces"),1);
        glUniform1i(glGetUniformLocation(scene,"trees"),2);
        glUniform1i(glGetUniformLocation(scene,"grass"),3);
        int first=std::max(0,int(f.z/20)),end=std::min(46,first+12);
        for(int i=first;i<end;i++){
            chunks[i].land.draw();
            if(i<first+5)chunks[i].detail.draw();
        }
        set(scene,"offset",{railX,0,f.train()});
        if(f.z>=0 && f.z<327) trainCars.draw();
        set(scene,"offset",{});
        moving.v.clear();rider(moving,f);
        if(f.z<46)windmill(moving,f.t);
        if(f.started) for(int i=f.nextLeaf;i<Flight::count;i++){
            V p=f.leaf(i);
            if(p.z-f.z>95)break;
            V wing=V{.23f,0,.053f}.rotZ(sinf(f.t*4+i)*.69f);
            V tip=V{-.061f,.32f,.07f};
            moving.tri(p-tip,p-wing,p+tip,rgb(0xffb726));
            moving.tri(p-tip,p+wing,p+tip,rgb(0xffeb7b));
            moving.bar(p-tip*1.25f,p+tip*.88f,.028f,0xfff7b8);
        }
        stream.upload(moving,GL_STREAM_DRAW);stream.draw();
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for(int i=first;i<std::min(first+5,end);i++)chunks[i].shadows.draw();
        moving.v.clear();
        if(f.z<171 || f.z>490)
            moving.shadow({f.rider.x,ground(f.z)+.047f,f.z},.83,1.35,.86f/(.5f+f.rider.y-ground(f.z)));
        auto plume=[&](V base,float length,float drift){
            for(int j=0;j<60;j++){
                float s=fmodf(j/60.f+f.t*.24f,1.f);
                V pos=base+V{.33f*sinf(6*s+f.t)+drift*s,6*s,-length*s};
                float size=(.47f+s*1.87f)*(length<3?.77f:1.f);
                moving.card(pos-Y*size,f.right*size,size*2,{.99f,.99f,.59f*(1-s)},Smoke);
            }
        };
        if(f.z<31)plume({-6.52f,6.66f,27},2,-1.13f);
        if(f.z>19 && f.z<329)plume({railX,4.96f,f.train()-1.2f},36,-2);
        Random rng;
        for(int j=0;j<130;j++){
            V p{rng(-65,72)+sinf(f.t*.18f+j)*3,rng(-36,-16),rng(188,440)};
            if(p.z>f.z && p.z<f.z+140)moving.card(p,X*22,13,{.92f,.95f,.72f},Haze);
        }
        if(f.started && f.nextLeaf<Flight::count){
            V p=f.leaf(f.nextLeaf);
            moving.card(p-Y*.66f,f.right*.66f,1.32f,{1,.89f,.24f},Haze);
        }
        if(f.z>412)for(int i=0;i<9;i++)
            moving.card({14,ground(f.z+22+i*9)-5,f.z+22+i*9},X*24,22,{.88f,.97f,.14f},Haze);
        stream.upload(moving,GL_STREAM_DRAW);stream.draw();
        glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    }
    ~Renderer(){
        glDeleteTextures(4,tex);glDeleteProgram(sky);glDeleteProgram(scene);glDeleteVertexArrays(1,&vao);
    }
};
}
