#include "ui/UiRenderer.hpp"
#include "graphics/Shaders.hpp"
#include "graphics/Sprites.hpp"
#include "simulation/Maze.hpp"
#include "ui/Font.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <stdexcept>

/// Add an opaque rectangle in logical UI pixels.
void UiRenderer::rect(UiRect box,RGB color) { append_floor_rect(vertices,box.x,box.y,box.x+box.w,box.y+box.h,0,color); }

/// Add a one- or two-pixel outline without covering its interior.
void UiRenderer::border(UiRect b,RGB color,float thickness) {
    rect({b.x,b.y,b.w,thickness},color);rect({b.x,b.y+b.h-thickness,b.w,thickness},color);
    rect({b.x,b.y,thickness,b.h},color);rect({b.x+b.w-thickness,b.y,thickness,b.h},color);
}

/// Emit the embedded bitmap font, keeping pixel edges aligned within a glyph.
void UiRenderer::text(float x,float y,std::string value,float size,RGB color,bool preserve_case) {
    for(unsigned char c:value) {
        auto glyph=ui_glyph(preserve_case ? static_cast<char>(c) : static_cast<char>(std::toupper(c)));
        for(int r=0;r<7;++r)for(int col=0;col<5;++col)
            if(glyph[r]&(1u<<(4-col)))rect({x+col*size,y+r*size,size,size},color);
        x+=6*size;
    }
}

/// Center a single-line label in its rectangle.
void UiRenderer::centered(UiRect b,const std::string& label,float size,RGB color) {
    float length=label.empty()?0.0f:float(label.size()*6-1)*size;
    text(b.x+(b.w-length)/2,b.y+(b.h-7*size)/2,label,size,color);
}

/// Reuse the actual game sprites as flat menu illustrations.
void UiRenderer::icon(float x,float y,const PixelSprite& sprite,float size,bool hunting) {
    for(int r=0;r<20;++r)for(int c=0;c<20;++c)if(sprite[r][c]!='.')
        rect({x+c*size,y+r*size,size,size},sprite_color(sprite[r][c],hunting));
}

/// Use the same outlines and active edge in setup, the HUD and dialogs.
void UiRenderer::widget(const UiWidget& w,const UiState& ui) {
    const bool primary=w.id==Control::Start||w.id==Control::Resume||w.id==Control::Again;
    const bool arrow=w.id==Control::ThemePrev||w.id==Control::ThemeNext;
    const bool focused=ui.focus==w.id;
    RGB fill=primary?gold:w.selected?shade(panel,1.45f):ink;
    RGB label=primary?ink:w.selected||arrow?gold:white;
    if(!w.enabled) {fill=ink;label=muted;}
    else if(ui.pressed==w.id) fill=shade(fill,0.78f);
    else if(ui.hover==w.id||focused) fill=shade(fill,1.18f);
    const auto b=w.box;
    rect(b,fill);
    border(b,focused?white:w.selected||ui.hover==w.id||primary?gold:edge,focused?2:1);
    if(w.selected||primary)rect({b.x+2,b.y+b.h-5,b.w-4,4},primary?shade(gold,0.62f):gold);
    if(UiState::is_field(w.id)&&focused&&ui.replace_field)
        rect({b.x+9,b.y+6,b.w-18,b.h-12},edge);
    const float font=primary?2.6f:arrow?2.8f:std::min(2.1f,(b.w-10)/(6*w.label.size()));
    centered(b,w.label,font,label);
}

/// Upload the selected landscape once. Its program and buffer also draw flat widgets.
void UiRenderer::draw_landscape(Theme theme,UiTransform t,int height) {
#ifndef __EMSCRIPTEN__
    if(loaded!=theme) {
        const auto& info=theme_info(theme);
        GLuint next=upload_texture(info.width,info.height,theme_menu(theme));
        if(landscape)glDeleteTextures(1,&landscape);
        landscape=next;loaded=theme;
    }
    const auto b=SetupLayout(theme).landscape;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,landscape);
    glUniform1i(glGetUniformLocation(program,"artwork"),0);
    glUniform4f(glGetUniformLocation(program,"artRect"),t.x+b.x*t.scale,
                height-t.y-(b.y+b.h)*t.scale,b.w*t.scale,b.h*t.scale);
    const auto mode=glGetUniformLocation(program,"renderMode");
    glUniform1i(mode,2);
    rect(b,white);
    flush();
    glUniform1i(mode,0);
#else
    (void)theme;(void)t;(void)height;
#endif
}

/// Frame the selected menu art and label the controls from the shared layout.
void UiRenderer::setup(const UiState& ui) {
    const auto theme=ui.form.theme;
    const auto& colors=theme_info(theme);
    const SetupLayout layout(theme);
    const auto b=layout.panel,bar=layout.selector;
    const bool wide=layout.wide, frost=theme==Theme::Frostwatch;
    const float x=layout.x,y=layout.y;
    rect(b,panel);
    if(!wide) {
        border(b,edge,2);
        for(float dx:{0.0f,b.w-8})for(float dy:{0.0f,b.h-8})rect({b.x+dx,b.y+dy,8,8},gold);
    } else rect({0,b.y,b.w,3},gold);
    if(!wide&&!frost) {
        centered({x,43,408,30},"NEW RUN",2.6f,gold);
        rect({x,57,120,2},edge);rect({x+288,57,120,2},edge);
        centered({0,552,510,32},"WASD / ARROWS MOVE    G AUTO-SOLVE",1.9f,white);
        centered({0,584,510,32},"ESC PAUSE   WHEEL ZOOM   HOME FIT",1.8f,muted);
    }
    const float sy=wide?y:y+layout.gap;
    const float custom=wide?491:sy+layout.gap;
    const float count=wide?x+640:x,cy=wide?y:custom+layout.gap;
    text(x,y-25,"DIFFICULTY",1.9f,muted);
    text(wide?x+320:x,sy-25,"MAZE SIZE",1.9f,muted);
    text(x,custom-25,"WIDTH",1.9f,muted);
    text(x+218,custom-25,"HEIGHT",1.9f,muted);
    text(count,cy-25,"MONSTERS",1.9f,muted);
    const std::string difficulty=ui.form.difficulty==Difficulty::Low?"MORE ROUTES":
        ui.form.difficulty==Difficulty::High?"FAST PURSUIT":"BALANCED CHASE";
    if(!wide) text(x+408-9*difficulty.size(),y-24,difficulty,1.5f,gold);
    int n=0;
    if(SetupForm::number(ui.form.count,0,10,n)) {
        const float start=wide?646:count+186;
        const float step=std::min(wide?32.0f:35.0f,(wide?315.0f:222.0f)/std::max(1,n));
        for(int i=0;i<n;++i)icon(start+i*step,cy+(wide?66:5),art.sprite(i),step/20);
        if(!n)text(start,cy+(wide?76:15),"QUIET EXPLORATION",1.8f,muted);
    }
    const auto error=ui.form.error();
    const auto message=error.empty()?ui.message:error;
    if(!message.empty()) {
        const float fs=std::min(1.65f,400.0f/(6*message.size()));
        centered({wide?300:x,wide?545.0f:frost?543.0f:485.0f,408,30},message,fs,alert);
    } else if(!frost)centered({wide?300:x,wide?545.0f:481.0f,408,32},"5-501 CELLS / EVEN SIZES ROUND UP",1.65f,muted);
    if(wide)centered({0,638,1000,30},"WASD OR ARROWS MOVE   /   G AUTO-SOLVE   /   ESC PAUSE",1.7f,muted);
    if(!frost)rect({0,666,1000,94},ink);
    rect(bar,panel);border(bar,edge);
    centered(bar,colors.name,2.45f,gold);
    if(frost)centered({bar.x,648,bar.w,30},"THEME",1.7f,muted);
    else {
        text(197,705,"THEME",2,muted);
        text(755,705,"V" MAZERUNNER_VERSION,1.85f,muted,true);
    }
}

/// Keep controls and status outside the maze's reserved viewport.
void UiRenderer::hud(const Maze& maze,Theme theme) {
    rect({18,16,964,62},panel);border({18,16,964,62},edge,1);
    text(34,27,theme_info(theme).name,1.9f,gold);
    std::ostringstream time;time<<std::fixed<<std::setprecision(1)<<maze.elapsed_ms/1000.0;
    if(!maze.timer_started&&maze.outcome==Outcome::Playing)
        text(34,53,std::string(maze.settings.name)+"  |  MOVE OR PRESS G TO START",1.6f,gold);
    else {
        int hunting=0,searching=0;
        for(const auto& m:maze.monsters) {hunting+=m.state==MonsterState::Hunting;searching+=m.state==MonsterState::Searching;}
        text(186,28,std::string(maze.withdrawing() ? "BACKSTAGE " : maze.director_phase())+" M"+std::to_string(maze.menace())+" | RADIO "+std::to_string(maze.director_reports())+
             " | "+maze.radio_area_label(),1.5f,maze.director_hint_width()>maze.settings.hint_area_size ? gold : muted);
        text(34,53,std::string(maze.settings.name)+"  |  "+time.str()+" S  |  "+
             std::to_string(maze.manual_steps+maze.automatic_steps)+" STEPS",1.6f,white);
        if(searching)text(387,53,std::to_string(searching)+" SEARCH",1.45f,{1,0.79f,0.22f});
        if(hunting)text(478,53,std::to_string(hunting)+" HUNT",1.45f,alert);
    }
    rect({18,711,964,35},panel);
    text(34,723,"WASD / ARROWS MOVE   G AUTO-SOLVE   ESC PAUSE   WHEEL ZOOM   HOME FIT",1.55f,muted);
    const RGB amber{1,0.79f,0.22f};
    rect({730,726,15,3},amber);
    text(753,723,"SEARCH",1.55f,amber);
    for (int i=0;i<5;++i) rect({837.0f+3*i,723.0f+3*std::abs(i-2),3,3},alert);
    text(860,723,"HUNT",1.55f,alert);
}

/// Release partially allocated GPU objects while their context is still current.
void UiRenderer::release() {
    if(landscape)glDeleteTextures(1,&landscape);
    if(buffer)glDeleteBuffers(1,&buffer);
    if(vao)glDeleteVertexArrays(1,&vao);
    if(program)glDeleteProgram(program);
    landscape=buffer=vao=program=0;
}

/// Allocate a reusable overlay batch using the existing OpenGL 3.3 shader.
UiRenderer::UiRenderer(const MonsterArt& artwork) : art(artwork) {
    try {
        program=create_shader_program();projection=glGetUniformLocation(program,"viewProjection");
        glGenVertexArrays(1,&vao);glGenBuffers(1,&buffer);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,r)));glEnableVertexAttribArray(1);
        glBindVertexArray(0);
        if(projection<0||glGetError()!=GL_NO_ERROR)throw std::runtime_error("Unable to initialize menu graphics.");
    } catch(...) {release();throw;}
}

/// Destroy the UI before destroying its window/context.
UiRenderer::~UiRenderer() {release();}

/// Draw a complete setup/loading screen or a gameplay HUD and modal overlay.
void UiRenderer::draw(int width,int height,const UiState& ui,const Maze* maze) {
    if(width<=0||height<=0)return;
    glViewport(0,0,width,height);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    UiTransform t(width,height);
    std::array<float,16> matrix{{2*t.scale/width,0,0,0,0,-2*t.scale/height,0,0,0,0,1,0,
                               -1+2*t.x/width,1-2*t.y/height,0,1}};
    glUseProgram(program);glUniformMatrix4fv(projection,1,GL_FALSE,matrix.data());
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
    const auto& colors=theme_info(ui.form.theme);
    ink=colors.background;panel=colors.panel;white=colors.text;muted=colors.muted;
    gold=colors.action;edge=colors.edge;alert=colors.hunt;
    vertices.clear();
    if(ui.screen==Screen::Setup||ui.screen==Screen::Loading) {
        glClearColor(ink.r,ink.g,ink.b,1);glClear(GL_COLOR_BUFFER_BIT);
        if(ui.screen==Screen::Setup) {draw_landscape(ui.form.theme,t,height);setup(ui);}
        else {
            icon(470,235,art.knight(),3);
            centered({100,345,800,50},"CARVING YOUR MAZE...",3,gold);
            centered({100,408,800,30},"PREPARING PATHS AND MONSTERS",1.8f,muted);
        }
    } else if(maze) {
        hud(*maze,ui.form.theme);
        if(ui.screen==Screen::Paused||ui.screen==Screen::Result) {
            const bool paused=ui.screen==Screen::Paused;
            rect({284,224,440,paused?332.0f:396.0f},ink);border({284,224,440,paused?332.0f:396.0f},gold);
            const bool won=maze->outcome==Outcome::Won;
            centered({300,251,400,42},paused?"PAUSED":won?"YOU ESCAPED!":"CAUGHT!",3,won||paused?gold:RGB{1,0.43f,0.36f});
            if(paused)centered({300,305,400,26},"TAKE A BREATHER.",1.8f,muted);
            else {
                std::ostringstream result;result<<std::fixed<<std::setprecision(1)<<maze->elapsed_ms/1000.0<<" SECONDS";
                centered({300,310,400,24},result.str(),2,white);
                centered({300,346,400,24},std::to_string(maze->manual_steps+maze->automatic_steps)+" STEPS",2,muted);
            }
        }
    }
    for(const auto& w:ui.widgets(maze))widget(w,ui);
    flush();
    glBindVertexArray(0);
}

/// Submit a single batch and reuse its CPU allocation on the next frame.
void UiRenderer::flush() {
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(vertices.size()*sizeof(Vertex)),vertices.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(vertices.size()));
    vertices.clear();
}
