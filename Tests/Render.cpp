// Offscreen regression harness. Run from the repository root.
#include <EGL/egl.h>
#include "../Broomwind/Engine/Renderer.hpp"
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>
#include <string>
#include <cassert>

int main(int argc,char** argv){
    bool movie=argc>=2 && std::string(argv[1])=="--movie";
    int w=movie?960:1280,h=movie?540:720;
    EGLDisplay display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    assert(eglInitialize(display,nullptr,nullptr));
    EGLint attrs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_DEPTH_SIZE,24,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
    EGLConfig config; EGLint num;
    assert(eglChooseConfig(display,attrs,&config,1,&num)&&num);
    EGLint size[]={EGL_WIDTH,w,EGL_HEIGHT,h,EGL_NONE};
    auto surface=eglCreatePbufferSurface(display,config,size);
    EGLint version[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    auto ctx=eglCreateContext(display,config,EGL_NO_CONTEXT,version);
    assert(eglMakeCurrent(display,surface,surface,ctx));
    wind::Renderer r;
    const char* images[]={"Sky","Materials","Trees","Grass"};
    for(int i=0;i<4;i++){
        int x,y,n;
        auto data=stbi_load((std::string("Broomwind/Scenery/")+images[i]+".png").c_str(),&x,&y,&n,4);
        assert(data);r.image(i,x,y,data);stbi_image_free(data);
    }
    if(movie){
        std::vector<unsigned char> pixels(w*h*4);
        // Deterministic joystick input and fixed updates, no camera override.
        for(int j=0;j<760;j++){
            if(j>=36)r.game.started=true;
            for(int k=0;k<4;k++){
                float z=r.game.z;
                float steer=.275f*sinf(z*.069f)+.13f*sinf(z*.119f);
                float lift=.24f*sinf(z*.043f);
                r.game.advance(1.f/96,steer,lift);
            }
            if(argc>2 && j<atoi(argv[2]))continue;
            r.draw(w,h);
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            assert(glGetError()==GL_NO_ERROR);
            fwrite(pixels.data(),1,pixels.size(),stdout);
            if(j%100==0)fprintf(stderr,"frame %d, %.1f m\n",j,r.game.z);
        }
        assert(r.game.finished);
        return 0;
    }
    stbi_flip_vertically_on_write(1);
    for(int j=1;j<argc;j++){
        float z=atof(argv[j]);
        r.game.started=true;
        while(r.game.z<z&&!r.game.finished)r.game.advance(1.f/60,0,0);
        r.draw(w,h);
        std::vector<unsigned char> pixels(w*h*4);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        assert(glGetError()==GL_NO_ERROR);
        std::string file=std::string("flight-")+argv[j]+".png";
        assert(stbi_write_png(file.c_str(),w,h,4,pixels.data(),w*4));
        printf("%s %.1fs, %.1f m, %.0f points\n",file.c_str(),r.game.t,r.game.z,r.game.points);
        fflush(stdout);
    }
}
