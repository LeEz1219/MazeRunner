#pragma once
#include "simulation/Maze.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/Shaders.hpp"
#include "graphics/Sprites.hpp"
#include "ui/UiRenderer.hpp"
#include <algorithm>
#include <sstream>
#include <cmath>
#include <iomanip>

#include <fstream>
extern "C" {
void* eglGetPlatformDisplay(unsigned,void*,const std::intptr_t*);
unsigned eglInitialize(void*,int*,int*);unsigned eglBindAPI(unsigned);
unsigned eglChooseConfig(void*,const int*,void**,int,int*);
unsigned eglGetConfigAttrib(void*,void*,int,int*);
void* eglCreatePbufferSurface(void*,void*,const int*);void* eglCreateContext(void*,void*,void*,const int*);
unsigned eglMakeCurrent(void*,void*,void*,void*);unsigned eglDestroyContext(void*,void*);
unsigned eglDestroySurface(void*,void*);unsigned eglTerminate(void*);
}
inline void require(bool value,const char*label){if(!value)throw std::runtime_error(label);}
struct Offscreen {
    void* display=nullptr;void* surface=nullptr;void* context=nullptr;
    Offscreen(int width,int height){
        display=eglGetPlatformDisplay(0x31DD,nullptr,nullptr);int major=0,minor=0;
        require(eglInitialize(display,&major,&minor),"EGL initialization failed");
        require(eglBindAPI(0x30A2),"OpenGL binding failed");
        const int attributes[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3021,8,0x3025,24,0x3038};
        void* config=nullptr;int count=0;
        require(eglChooseConfig(display,attributes,&config,1,&count)&&count==1,"EGL config failed");
        const int size[]={0x3057,width,0x3056,height,0x3038};
        surface=eglCreatePbufferSurface(display,config,size);
        const int settings[]={0x3098,3,0x30FB,3,0x30FD,1,0x3038};
        context=eglCreateContext(display,config,nullptr,settings);
        require(surface&&context&&eglMakeCurrent(display,surface,surface,context),"EGL context failed");
        int bits=0;require(eglGetConfigAttrib(display,config,0x3025,&bits)&&bits>=24,"Need actual depth buffer");
    }
    ~Offscreen(){eglMakeCurrent(display,nullptr,nullptr,nullptr);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);}
};
inline Maze showcase(){
    Maze m(13,19,42,nullptr);m.terrain.grid[m.terrain.entrance]=PATH;m.terrain.grid[m.terrain.exit_cell]=EXIT;
    for(int r:{1,5,9,11})for(int c=1;c<=17;++c)m.terrain.grid[m.terrain.id({r,c})]=PATH;
    for(int c:{1,5,9,13,17})for(int r=1;r<=11;++r)m.terrain.grid[m.terrain.id({r,c})]=PATH;
    for(int c=5;c<=9;++c)m.terrain.grid[m.terrain.id({3,c})]=PATH;
    for(int c=9;c<=17;++c)m.terrain.grid[m.terrain.id({7,c})]=PATH;
    m.rebuild_graph();m.player=m.terrain.id({5,5});
    for(Point p:std::vector<Point>{{5,9},{5,13},{9,13}}){Monster x;x.id=int(m.monsters.size());x.cell=m.terrain.id(p);x.next_move=NEVER;x.state=MonsterState::Hunting;m.monsters.push_back(x);}
    m.set_auto_solve(true);m.now=250;return m;
}
inline Maze monster_gallery(){
    Maze m(9,15,42,nullptr);m.terrain.grid[m.terrain.entrance]=PATH;m.terrain.grid[m.terrain.exit_cell]=EXIT;
    for(int r:{1,3,5,7})for(int c=1;c<=13;++c)m.terrain.grid[m.terrain.id({r,c})]=PATH;
    for(int c:{1,3,5,7,9,11,13})for(int r=1;r<=7;++r)m.terrain.grid[m.terrain.id({r,c})]=PATH;
    m.rebuild_graph();m.player=m.terrain.id({7,7});
    for(int i=0;i<MAX_MONSTERS;++i){
        Monster x;x.id=i;x.cell=m.terrain.id({i<5?3:5,3+2*(i%5)});x.next_move=NEVER;
        x.state=MonsterState::Hunting;m.monsters.push_back(x);
    }
    m.now=250;return m;
}
inline std::vector<unsigned char> capture(int width,int height,const std::string&path){
    std::vector<unsigned char> image(width*height*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glFinish();
    glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,image.data());require(glGetError()==GL_NO_ERROR,"OpenGL readback error");
    if(!path.empty()){std::ofstream file(path,std::ios::binary);file<<"P6\n"<<width<<' '<<height<<"\n255\n";
        for(int y=height-1;y>=0;--y)file.write(reinterpret_cast<const char*>(image.data()+y*width*3),width*3);}
    return image;
}
